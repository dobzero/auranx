#include <algorithm>
#include <ranges>

#include "types.h"
namespace Auranx::Kernel {

Kernel::Kernel() : test(100), scheduler(std::make_unique<KScheduler>(this)) {
    memory_manager.InitializeAddressSpace(39, true);
}

Kernel::~Kernel() {
    ports.clear();
    for (const auto &port: port_list.list | std::views::values) {
        object_allocator.Deallocate(port);
    }
    port_list.list.clear();
    for (auto *alive_process:process_list| std::views::values) {
        object_allocator.Deallocate(alive_process);
    }
    process_list.clear();

}

Process::KProcess * Kernel::GetCurrentProcess() const {
    return [&] -> Process::KProcess * {
        for (auto * process : process_list | std::views::values) {
            if (!process->is_system)
                return process;
        }
        return nullptr;
    }();
}

Process::KProcess * Kernel::CreateProcess(const Service &service) {
    Process::KProcess *k_process = [&] {
        if (service)
            return object_allocator.Allocate<Process::KProcess>(this, service);
        return object_allocator.Allocate<Process::KProcess>(this);
    }();
    k_process->pid = [&]{
        unsigned this_pid{};
        while (process_list.contains(this_pid))
            this_pid = pid++;
        return this_pid;
    }();
    process_list.emplace(k_process->pid, k_process);
    return k_process;
}

Process::KThread * Kernel::CreateThread(Process::KProcess *parent) {
    auto *thread = object_allocator.Allocate<Process::KThread>(this, parent);
    thread->thid = this->tid++;
    return thread;
}

std::weak_ptr<Kernel> main_kernel;
std::shared_ptr<Kernel> GetKernel() {
    return main_kernel.lock();
}
void SetKernel(const std::shared_ptr<Kernel> &kernel) {
    if (!main_kernel.expired()) {

    }
    main_kernel = kernel;
}
}
