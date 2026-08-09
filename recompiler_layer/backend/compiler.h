#pragma once

#include <variant>
#include "recompiler_layer/ir/ir_types.h"
#include "registers.h"

namespace Auranx::RecompilerLayer::Backend {

class Compiler {
public:
    explicit Compiler(Ir::IrListBuffer &ir_list, UserCallbacks &callbacks);


    void Assemble();
    bool AsmWrite(BlockOfCode &out_code) const;
    uint64_t AsmCodeSize() const;


    void Prologue();
    void Epilogue();
    void Push(X86Registers reg);
    void Pop(X86Registers reg);
    void Nop();
    void Ret();
    enum BranchType {
        Branch_Jump,
        Branch_Eq,
    };
    void Branch(BranchType type, uint64_t target_pc, uint64_t current_pc);

    enum Method1Type {
        Svc_Method, UpdatePc_Method
    };
    void CallMethod1(Method1Type type, uint64_t value);
    void Call(X86Registers target);


    enum MovType {
        Register_Type,
        Value_Type
    };
    using LongValue=std::variant<uint64_t, X86Registers, const void*>;
    void Mov(MovType type, X86Registers dest, LongValue src);
    void Sub(X86Registers dest, int32_t imm);

    struct InstructionSize {
        uint64_t start_at{}, end_at{};
    };
    std::unordered_map<uint64_t, InstructionSize> pc_x_x86_jump_map;
private:
    RegistersAllocator reg_allocator;
    AsmBuffer asm_buffer;
    Ir::IrListBuffer &ir_list_buffer;
    UserCallbacks &user_callbacks;

};
}
