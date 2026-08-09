#pragma once
#include <cstdint>

#include "kernel/types.h"
namespace Auranx::Hos {
class ProcessManager {
public:
    [[nodiscard]] bool HasARunningProcess() const;
    [[nodiscard]] uint64_t CountOfRunningProcesses(uint32_t only_system) const;

    void KillAll();
    void ResumePids(const std::initializer_list<uint32_t> &pids) const;
    [[nodiscard]] Kernel::Process::KProcess * CreateProcess() const;
    std::shared_ptr<Kernel::Kernel> kernel;
private:

    std::list<Kernel::Process::KProcess *> pm_process;
};
}
