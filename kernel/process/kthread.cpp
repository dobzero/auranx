
#include <thread>
#include "kprocess.h"
#include "kthread.h"
#include "logger.h"

Auranx::Kernel::Process::KThread::KThread(Kernel *kernel, KProcess *k_pp) : KAutoObject(AutoType::KThread, kernel), parent(k_pp) {
    process_category=k_pp->service_loop!=nullptr;
    affinity=Affinity{
        .cpu_mask = 7,
        .cpu_target = 0,
        .actual_priority = 0x3F,
    };
}

void Auranx::Kernel::Process::KThread::Run() {
    // Info()("kthread number {} is set to run", thid);
    using namespace std::chrono;
    const auto clock = system_clock::now();

    if (process_category)
        parent->service_loop();

    const auto final_clock = system_clock::now();
    total_time_running += std::chrono::duration_cast<milliseconds>(final_clock - clock).count();
}

void Auranx::Kernel::Process::KThread::Stop() {
    Info()("KThread: thread number {} stopped", thid);
    total_time_running=0;
}
