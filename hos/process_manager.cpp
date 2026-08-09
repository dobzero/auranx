#include <algorithm>
#include "process_manager.h"

namespace Auranx::Hos {
    using P_State = Kernel::Process::ProcessState;
bool ProcessManager::HasARunningProcess() const {
    const auto &process_list=kernel->process_list;
    return std::ranges::any_of(process_list | std::views::values, [](const auto * k_process) {
        return k_process->this_p_state == P_State::ProcessEvent_Running;
    });
}

uint64_t ProcessManager::CountOfRunningProcesses(const uint32_t only_system) const {
    uint64_t result=0;
    for (const auto &process_list : kernel->process_list|std::views::values) {
        if (only_system && !process_list->is_system)
            continue;
        if (process_list->this_p_state == P_State::ProcessEvent_Running)
            result++;
    }
    return result;
}

void ProcessManager::KillAll() {
    for (auto * process_list : kernel->process_list|std::views::values) {
        process_list->Kill();
        pm_process.push_back(process_list);
    }
}

void ProcessManager::ResumePids(const std::initializer_list<uint32_t> &pids) const {
    for (auto *process : pm_process) {
        for (const auto pid_value:pids)
            if (process->pid == pid_value)
                process->Start();
    }
}

Kernel::Process::KProcess * ProcessManager::CreateProcess() const {
    return kernel->CreateProcess(nullptr);
}
}
