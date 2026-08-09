#pragma once
#include <condition_variable>
#include <inplace_vector>
#include <functional>
#include <thread>
#include <mutex>
#include <list>

namespace Auranx {
namespace Kernel {
    namespace Process {
        class KProcess;
        class KThread;
    }
    class Kernel;
}

class VirtualCore {
    public:
    VirtualCore()=default;

    explicit VirtualCore(const uint64_t cpuid) : core_n_cpuid(cpuid) {}
    void RunThreadList();

    void PlaceThread(Kernel::Process::KThread * thread);

    uint64_t core_n_cpuid=0;
    uint64_t run_thread_list_finished=0;
    std::mutex mutex;
    std::list<Kernel::Process::KThread *> threads;
};
class ConcurrencyPoint;
using ThreadEntryFunc=std::function<void(const std::stop_token&, ConcurrencyPoint &)>;

enum class ParallelState {
    Ready, Running, Stopped
};

class ConcurrencyPoint {
public:
    explicit ConcurrencyPoint(ThreadEntryFunc && entry_func, uint64_t cpuid);
    explicit ConcurrencyPoint(uint64_t cpuid);

    std::mutex lock;
    std::condition_variable cond;
    std::optional<std::jthread> thread;

    VirtualCore core;
    uint64_t reschedule=0;
    ParallelState parallel_state=ParallelState::Ready;
};
class ArbitraryCore {
    public:
    explicit ArbitraryCore(Kernel::Kernel * kernel_ptr, bool parallel = false);
    ~ArbitraryCore();

    void Run();
    void Stop();

    void ThreadEntry(const std::stop_token&, ConcurrencyPoint & thread_context) const;

    bool enable_parallel_mode=false;
    Kernel::Kernel *kernel;
    std::optional<std::jthread> non_parallel_thread;
private:
    std::inplace_vector<ConcurrencyPoint, 4> tegra_thread_points;
    std::mutex main_mutex;
};
}