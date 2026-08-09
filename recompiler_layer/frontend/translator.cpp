// ReSharper disable CppUseStructuredBinding
#include <vector>
#include "recompiler_layer/recompiler.h"
#include "translator.h"

using IrType=Auranx::RecompilerLayer::Ir::IrType;
std::unordered_map<IrType, uint32_t> static_opcodes = {
    {IrType::Nop, 0xD503201F}
};

Auranx::RecompilerLayer::Frontend::Translator::Translator(Ir::IrListBuffer &irlist, Recompiler &recompiler) : ir_out_buffer(irlist) {
    auto &it_state=recompiler.state_machine;
    static std::vector<uint32_t> origin_instructions;
    origin_instructions.clear();
    do {
        const auto instruction=recompiler.ReadInt(it_state.pc);
        if (!instruction)
            break; // TODO
        origin_instructions.push_back(instruction);

        Ir::Ir irInstruction{};
        if (IsBranchInstruction(instruction)) {
            irInstruction.type.reset();
        } else if (IsConstantInstruction(instruction)) {
            for (const auto [type, inst]:static_opcodes) {
                if (inst!=instruction)
                    continue;
                irInstruction.type=type;
            }

        }
        if (!irInstruction.type.has_value()) {
            FetchIr(irInstruction, instruction);
        }

        irInstruction.pc=it_state.pc;
        irlist.ir_list.push_back(irInstruction);

        it_state.pc += 4;
    } while (!irlist.ir_list.back().IsBranch());

    const Crc32 crc_result(reinterpret_cast<const uint8_t *>(origin_instructions.data()), origin_instructions.size());
    translator_crc=crc_result.crc;
}

