#pragma once
#include "kernel/kauto.h"

namespace Auranx::Kernel::Process {
class KProcess;
class KThread : public KAutoObject {
public:
    explicit KThread(Kernel * kernel, KProcess * k_pp);


    void Run();
    void Stop();
    struct Affinity {
        uint64_t cpu_mask:4;
        uint64_t cpu_mask_override:4;
        uint64_t cpu_target:4;
        uint64_t cpu_has_mask_override:1;
        uint64_t wanted_priority:6;
        uint64_t actual_priority:6;

        [[nodiscard]] auto Eligible(const uint64_t cpu_n_id) const {
            if (const auto mask=cpu_has_mask_override?cpu_mask_override:cpu_mask; mask & 1 << cpu_n_id)
                return true;
            return false;
        }
    } affinity{};

    uint64_t
        core_mask{},
        core_mask_override{},
        thid{},
        total_time_running{};

    uint32_t process_category{};
    KProcess *parent{};
    uint64_t preempt_n_ready_time{};
private:
    void *stack{};
    void *tls{};
};
}
