
#include <format>
#include "compiler.h"
#include "types.h"
#include "recompiler_layer/recompiler.h"

namespace Auranx::RecompilerLayer::Backend {
Compiler::Compiler(Ir::IrListBuffer &ir_list, UserCallbacks &callbacks) : ir_list_buffer(ir_list), user_callbacks(callbacks) {}

void Compiler::Assemble() {
    Prologue();
    CallMethod1(UpdatePc_Method, ir_list_buffer.ir_list.front().pc);

    pc_x_x86_jump_map.reserve(ir_list_buffer.ir_list.size());

    for (const auto &ir_expr : ir_list_buffer.ir_list) {
        pc_x_x86_jump_map.emplace(ir_expr.pc, asm_buffer.buffer.size());

        switch (*ir_expr.type) {
            case Ir::IrType::Nop:
                Nop();
                break;
            case Ir::IrType::Mov: {

            }
            case Ir::IrType::SupervisorCall:
                CallMethod1(Svc_Method, ir_expr.ir_values_ist.front().second.integer);
                break;
            case Ir::IrType::BranchPcRelative:
                const auto ir_pc=ir_expr.ir_values_ist.front().second.integer;
                const auto target_pc=ir_expr.pc + (static_cast<int16_t>(ir_pc)<<2);
                Branch(Branch_Jump, target_pc, ir_expr.pc);
                break;
        }
        pc_x_x86_jump_map[ir_expr.pc].end_at=asm_buffer.buffer.size();

    }
    Epilogue();
}

bool Compiler::AsmWrite(BlockOfCode &out_code) const {
    const auto [asm_to, asm_size]=out_code.Pair();
    if (!asm_to)
        return false;

    const auto &asm_vector=asm_buffer.buffer;
    if (asm_vector.size() > asm_size) {
        return false;
    }
    std::memcpy(asm_to, asm_vector.data(), asm_vector.size());
    return true;
}

uint64_t Compiler::AsmCodeSize() const {
    const auto size=asm_buffer.buffer.size();
    return (size + 4095) & ~4095;
}

void Compiler::Prologue() {
    Push(X86Registers::Rbp);
    Mov(Register_Type, X86Registers::Rbp, X86Registers::Rsp);
    Sub(X86Registers::Rsp, 0x10);
}
void Compiler::Epilogue() {
    Mov(Register_Type, X86Registers::Rsp, X86Registers::Rbp);
    Pop(X86Registers::Rbp);
    Ret();
}

void Compiler::Nop() {
    asm_buffer.Emplace({0x90});
}

void Compiler::Ret() {
    asm_buffer.Emplace({0xC3});
}

void Compiler::Branch(const BranchType type, const uint64_t target_pc, const uint64_t current_pc) {
    CallMethod1(UpdatePc_Method, target_pc);
    if (target_pc > current_pc) {
        Mov(Value_Type, X86Registers::Rax, nullptr); // just a placeholder
        user_callbacks.jit_super->pc_to_patch.emplace(target_pc, Recompiler::PatchInfo{nullptr, current_pc});
        Call(X86Registers::Rax);
    } else if (pc_x_x86_jump_map.contains(target_pc)) {
        switch (type) {
            case Branch_Jump: {
                if (const auto offset=static_cast<int32_t>(pc_x_x86_jump_map[target_pc].start_at-asm_buffer.buffer.size()); offset <= 0xFF) {
                    asm_buffer.Emplace({0xEB, static_cast<uint8_t>(offset-1)});
                } else {
                    asm_buffer.Emplace({0xE9});
                    asm_buffer.Emplace<int32_t>(offset-static_cast<int32_t>(sizeof(uint32_t)));
                }
                break;
            }
            default: {}
        }
    }
}

void Compiler::CallMethod1(const Method1Type type, const uint64_t value) {
    void ** vtable=*reinterpret_cast<void***>(&user_callbacks);
    // (gdb) info vtbl user_callbacks
    Mov(Value_Type, X86Registers::Rax, &user_callbacks);
    Mov(Register_Type, X86Registers::Rdi, X86Registers::Rax); // this
    switch (type) {
        case Svc_Method:
            Mov(Value_Type, X86Registers::Rax, vtable[2]); // Svc(uint32_t)
            break;
        case UpdatePc_Method: {
            const void *result=Format::Pointer(&UserCallbacks::UpdatePc);
            Mov(Value_Type, X86Registers::Rax, result);
            break;
        }
    }

    Mov(Value_Type, X86Registers::Rsi, value);

    Call(X86Registers::Rax);
}

int operator&(const X86Registers lhs, const int rhs) {
    return std::to_underlying(lhs) & rhs;
}
auto GetRex(const X86Registers reg) -> uint8_t {
    auto result=0x48;
    if (reg>=X86Registers::R8)
        result|=0x1;
    return result;
}
auto GetRex(X86Registers dest, const X86Registers src) -> uint8_t {
    return [dest, src] {
        auto result=0x48;
        if (dest >= X86Registers::R8)
            result |= 0x04;
        if (src >= X86Registers::R8)
            result |= 0x1;
        return result;
    }();
}

void Compiler::Push(const X86Registers reg) {
    if (reg>=X86Registers::R8)
        asm_buffer.Emplace<uint8_t>(0x41);
    asm_buffer.Emplace(static_cast<uint8_t>(0x50 + (reg & 7)));
}
void Compiler::Pop(const X86Registers reg) {
    if (reg>=X86Registers::R8)
        asm_buffer.Emplace<uint8_t>(0x41);
    asm_buffer.Emplace(static_cast<uint8_t>(0x58 + (reg & 7)));
}


void Compiler::Mov(const MovType type, const X86Registers dest, LongValue src) {
    uint64_t value=[&src] {
        if (std::holds_alternative<X86Registers>(src))
            return static_cast<uint64_t>(std::get<X86Registers>(src));
        if (const auto *integer=std::get_if<uint64_t>(&src))
            return *integer;
        if (const auto *cptr=std::get_if<const void*>(&src))
            return reinterpret_cast<uint64_t>(*cptr);

        std::unreachable();
    }();

    if (type==Register_Type) {
        asm_buffer.Emplace({GetRex(dest, static_cast<X86Registers>(value)), 0x89, static_cast<uint8_t>(0xC0 | (value & 7) << 3 | (dest & 7))});
        return;
    }
    asm_buffer.Emplace({GetRex(dest), static_cast<uint8_t>(0xB8 + (dest & 7))});
    asm_buffer.Emplace(value);
}

void Compiler::Sub(const X86Registers dest, const int32_t imm) {
    asm_buffer.Emplace({GetRex(dest), 0x81, static_cast<uint8_t>(0xE8 + (dest & 7))});
    asm_buffer.Emplace(imm);
}

void Compiler::Call(const X86Registers target) {
    asm_buffer.Emplace({0xFF, static_cast<uint8_t>(0xD0 | (target & 7))});
}

}
