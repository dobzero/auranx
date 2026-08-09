#include "kernel/types.h"
#include "arbitrary_core.h"
#include "logger.h"

namespace Auranx {
void VirtualCore::RunThreadList() {
    std::scoped_lock lock(mutex);
    for (auto thread_it = threads.begin(); thread_it != threads.end(); ++thread_it) { // NOLINT(*-loop-convert)
        (*thread_it)->Run();
        PlaceThread(*thread_it);
    }
    run_thread_list_finished++;
}

void VirtualCore::PlaceThread(Kernel::Process::KThread *thread) {
    bool inserted=false;
    for (auto thread_it=threads.begin(); !inserted && thread_it!=threads.end(); ) {
        if ((*thread_it)->affinity.actual_priority > thread->affinity.actual_priority) {
            inserted =threads.insert(thread_it, thread) != threads.end();
        } else {
            ++thread_it;
        }
    }
    if (std::ranges::find(threads, thread) == threads.end() && !inserted) {
        threads.push_back(thread);
    }
}

ConcurrencyPoint::ConcurrencyPoint(const uint64_t cpuid) : core(cpuid), parallel_state(ParallelState::Running) {
}
ConcurrencyPoint::ConcurrencyPoint(ThreadEntryFunc && entry_func, const uint64_t cpuid) :
    thread([&](const std::stop_token &stop_token) { entry_func(stop_token, *this); }), core(cpuid) {

}

ArbitraryCore::ArbitraryCore(Kernel::Kernel *kernel_ptr, const bool parallel) : enable_parallel_mode(parallel), kernel(kernel_ptr) {
    for (uint64_t cpu_n=0; cpu_n<4; cpu_n++) {
        if (parallel) {
            tegra_thread_points.emplace_back(std::bind_front(&ArbitraryCore::ThreadEntry, this), cpu_n);
        } else {
            tegra_thread_points.emplace_back(cpu_n);
        }
    }
}

ArbitraryCore::~ArbitraryCore() {
    std::scoped_lock lock(main_mutex);
    Info()("stopping all possible threads");
    if (non_parallel_thread) {
        non_parallel_thread->request_stop();
        non_parallel_thread->join();
    }
    for (auto &thread_point : tegra_thread_points) {
        auto &alive_thread=thread_point.thread;
        if (!alive_thread)
            continue;
        alive_thread->request_stop();
        alive_thread->join();
    }
}

void ArbitraryCore::Run() {
    std::scoped_lock lock(main_mutex);

    if (!enable_parallel_mode) {
        non_parallel_thread.emplace([&](const std::stop_token &stop_token) {
            while (!stop_token.stop_requested()) {
                for (auto &point_thread : tegra_thread_points) {
                    std::scoped_lock thread_lock(point_thread.lock);
                    if (point_thread.parallel_state!=ParallelState::Running) {
                        continue;
                    }
                    point_thread.reschedule++;
                    kernel->scheduler->Reschedule(point_thread.core);
                    point_thread.core.RunThreadList();
                }
            }
        });
        return;
    }

    for (auto &thread : tegra_thread_points) {
        thread.parallel_state=ParallelState::Running;
        std::scoped_lock thread_lock(thread.lock);
        thread.cond.notify_one();
    }
}

void ArbitraryCore::Stop() {
    std::scoped_lock lock(main_mutex);
    for (auto &thread : tegra_thread_points) {
        std::scoped_lock thread_lock(thread.lock);
        thread.parallel_state=ParallelState::Stopped;
    }
}

void ArbitraryCore::ThreadEntry(const std::stop_token &stop_token, ConcurrencyPoint &thread_context) const {
    while (!stop_token.stop_requested()) {
        std::unique_lock lock(thread_context.lock);
        if (thread_context.parallel_state==ParallelState::Stopped)
            thread_context.cond.wait(lock);

        kernel->scheduler->Reschedule(thread_context.core);
        thread_context.core.RunThreadList();

    }

}
}
