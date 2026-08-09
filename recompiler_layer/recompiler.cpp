
// ReSharper disable CppUseStructuredBinding
#include <algorithm>
#include <ranges>
#include <utility>

#include "frontend/translator.h"
#include "backend/compiler.h"
#include "ir/ir_types.h"
#include "recompiler.h"

namespace Auranx::RecompilerLayer {
bool Recompiler::IsCompiled(const uint64_t search_pc) {
    if (!cfg_table_map.contains(search_pc)) {
        return false;
    }
    auto &compiled_block=cfg_table_map[search_pc];
    const auto compiled_code=compiled_block.block.Pair();

    return std::ranges::none_of(pc_to_patch|std::views::values, [&](const auto &pc_info_patch) {
        return pc_info_patch.jumpptr >= compiled_code.first && static_cast<char *>(pc_info_patch.jumpptr)+8 < static_cast<char *>(compiled_code.first)+compiled_code.second;
    });
}

void Recompiler::GetJumpPlaceholders(BlockOfCode list_asm, const Backend::Compiler &compiler) {
    const auto asm_pair=list_asm.Pair();
    for (auto &patch_info: pc_to_patch | std::views::values) {
        for (const auto &pc_x86:compiler.pc_x_x86_jump_map) {
            if (patch_info.current_pc!=pc_x86.first) {
                continue;
            }
            patch_info.sync_super_block=list_asm;
            patch_info.jumpptr=static_cast<char*>(asm_pair.first)+pc_x86.second.end_at;
        }
    }
}

void Recompiler::FixupJumpTable() {
    for (auto it_pc_patch=pc_to_patch.begin(); it_pc_patch!=pc_to_patch.end(); ) {
        if ([&] {
            if (!cfg_table_map.contains(it_pc_patch->first))
                return true;
            if (!it_pc_patch->second.jumpptr)
                return true;
            return false;
        }()) {
            ++it_pc_patch;
            continue;
        }

        auto *jumpaddr=reinterpret_cast<uint64_t*>(static_cast<char*>(it_pc_patch->second.jumpptr)-sizeof(void*)-sizeof(uint16_t));
        auto &target_block=cfg_table_map[it_pc_patch->first];
        it_pc_patch->second.sync_super_block.EnableWrite();

        if (!*jumpaddr) {
            *jumpaddr=reinterpret_cast<uint64_t>(target_block.block.Pair().first);
            target_block.link_count++;
        }
        it_pc_patch->second.sync_super_block.SyncBlock();
        it_pc_patch = pc_to_patch.erase(it_pc_patch);
    }
}

CompilationResult Recompiler::Compile(const uint64_t pc) {
    Ir::IrListBuffer ir_list_buffer;

    Frontend::Translator(ir_list_buffer, *this);
    if (ir_list_buffer.ir_list.empty())
        return CompilationResult::NoMoreInstructions;
    Backend::Compiler compiler(ir_list_buffer, *this);
    compiler.Assemble();

    auto list_asm=block_builder.CreateBlock(compiler.AsmCodeSize());
    list_asm.EnableWrite();
    if (!compiler.AsmWrite(list_asm))
        return CompilationResult::Failed;

    list_asm.SyncBlock();
    GetJumpPlaceholders(list_asm, compiler);
    cfg_table_map.insert_or_assign(pc, ControlFlowGraph{.count = ir_list_buffer.ir_list.size(), .block = list_asm});

    FixupJumpTable();
    return CompilationResult::Success;

}

void Recompiler::Execute(const uint64_t pc) {
    using CompiledBlock=void(*)();

    UpdatePc(pc);
    auto &compiled_block = cfg_table_map[pc];
    compiled_block.heat++;

    const auto function=compiled_block.block.Pair().first;
    reinterpret_cast<CompiledBlock>(function)();
    executions++;
}
}



void Auranx::RecompilerLayer::Recompiler::Run() {
    bool finished=false;
    while (!finished && DeduceTicks(0)) {
        auto current_pc = GetRegister(Arm64Registers::Counter);
        const auto first_pc=current_pc;
        std::vector<uint64_t> last_pc_compiled_blocks;
        while (!finished && !IsCompiled(current_pc)) {
            if (const auto status = Compile(current_pc); status != CompilationResult::Success) {
                finished=status==CompilationResult::NoMoreInstructions;
            }
            last_pc_compiled_blocks.push_back(current_pc);
            current_pc=GetRegister(Arm64Registers::Counter);
        }
        Execute(last_pc_compiled_blocks.front());
        const auto actual_pc=GetRegister(Arm64Registers::Counter);
        DeduceTicks(-static_cast<int64_t>(actual_pc - first_pc)/4);
    }
}

void Auranx::RecompilerLayer::UserCallbacks::UpdatePc(const uint64_t counter) const {
    auto &update_list=jit_super->last_pc_update;
    const auto last_pc=jit_super->GetRegister(Arm64Registers::Counter);
    if (update_list.size()==10)
        update_list.pop_front();
    update_list.push_back(last_pc);
    jit_super->SetRegister(Arm64Registers::Counter, counter);
}

void Auranx::RecompilerLayer::UserCallbacks::SetRegister(const Arm64Registers reg, const uint64_t value) const {
    if (reg==Arm64Registers::Counter) {
        jit_super->state_machine.pc=value;
        return;
    }
    jit_super->state_machine.gpr_registers[std::to_underlying(reg)]=value;
}

uint64_t Auranx::RecompilerLayer::UserCallbacks::GetRegister(const Arm64Registers reg) const {
    if (reg==Arm64Registers::Counter)
        return jit_super->state_machine.pc;
    return jit_super->state_machine.gpr_registers[std::to_underlying(reg)];
}

bool Auranx::RecompilerLayer::UserCallbacks::DeduceTicks(const int64_t update) {
    ticks+=update;
    return ticks >0;
}
