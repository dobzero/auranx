#pragma once
#include <atomic>
#include <cstdint>
#include <list>
#include <mutex>

namespace Auranx {
class VirtualCore;
}

namespace Auranx::Kernel {
enum class AutoType {
    KProcess,
    KThread,
    KPort
};

class Kernel;
struct KAutoObject {
    explicit KAutoObject(const AutoType auto_type, Kernel * auto_kernel) : type(auto_type), kernel(auto_kernel) {}
    AutoType type;
    Kernel *kernel{nullptr};
    std::atomic<uint32_t> refcount;
};

namespace Process {
    class KThread;
}

class KScheduler {
public:
    explicit KScheduler(Kernel *sched_kernel) : kernel(sched_kernel){}

    void Preempt(Process::KThread *thread);

    void Reschedule(VirtualCore & schedulable);

    uint64_t preempt_n{};
private:
    std::mutex preempt_mutex;
    [[maybe_unused]] Kernel * kernel;
    std::list<Process::KThread *> ready_list;
    std::list<Process::KThread *> waiting_list;
    std::list<Process::KThread *> running_list;
};

}
