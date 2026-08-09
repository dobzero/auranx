#pragma once
#include <cstdint>
#include <array>
#include "block_builder.h"

namespace Auranx::RecompilerLayer {
struct StateMachine {
    uint64_t pc;
    std::array<uint64_t, 31> gpr_registers;
};

struct ControlFlowGraph {
    uint64_t count{};

    BlockOfCode block{};
    uint64_t heat{};
    uint64_t link_count{};
};
enum class X86Registers : uint8_t{
    Rax, Rcx, Rdx, Rbx, Rsp, Rbp, Rsi, Rdi, R8, R9, R10, R11, R12, R13, R14, R15,
};
enum class Arm64Registers {
    R8, Counter
};
class Recompiler;
class UserCallbacks {
public:
    virtual ~UserCallbacks() = default;
    virtual void SvcHandler(uint32_t svc_number)=0;
    virtual uint32_t ReadInt(uint64_t vaddr)=0;

    void UpdatePc(uint64_t counter) const;
    void SetRegister(Arm64Registers reg, uint64_t value) const;
    [[nodiscard]] uint64_t GetRegister(Arm64Registers reg) const;

    bool DeduceTicks(int64_t update);

    Recompiler *jit_super{nullptr};
private:
    uint64_t ticks={};
};

}
