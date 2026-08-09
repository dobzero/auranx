#include "process/kprocess.h"
#include "arbitrary_core.h"
#include "logger.h"
#include "kauto.h"

namespace Auranx::Kernel {
void KScheduler::Preempt(Process::KThread *thread) {
    std::scoped_lock lock(preempt_mutex);
    Warning()("new KThread ({}) added to the scheduler", thread->thid);
    ready_list.emplace_back([&](auto *back_thread) {
        back_thread->preempt_n_ready_time= preempt_n++;
        return back_thread;
    }(thread));
}

void KScheduler::Reschedule(VirtualCore &schedulable) {
    std::scoped_lock lock(preempt_mutex);

    [[maybe_unused]] const auto task_id = schedulable.core_n_cpuid;
    const auto NullFunc=[](Process::KThread*) {};
    auto MoveThreads=[](auto &list_from, auto &list_to, auto &&callback, auto &&callback_else) {
        for (auto threads_it=list_from.begin(); threads_it != list_from.end(); ) {
            if (callback(*threads_it)) {
                list_to.splice(list_to.end(), list_from, threads_it++);
            } else {
                callback_else(*threads_it);
                ++threads_it;
            }

        }
    };
    MoveThreads(waiting_list, ready_list, [](auto *migrating_thread) {
        return migrating_thread!=nullptr;
    }, NullFunc);
    MoveThreads(running_list, ready_list, [](auto *migrating_thread) {
        return migrating_thread!=nullptr;
    }, NullFunc);

    for (auto ready_it=ready_list.begin(); ready_it != ready_list.end();) {
        if ((*ready_it)->affinity.Eligible(task_id)) {
            schedulable.PlaceThread(*ready_it);
            ready_it = ready_list.erase(ready_it);
        } else {
            ++ready_it;
        }
    }
}
}
