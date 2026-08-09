#include <unordered_map>
#include <algorithm>
#include <ranges>

#include "translator.h"
extern std::unordered_map<Auranx::RecompilerLayer::Ir::IrType, uint32_t> static_opcodes;
namespace Auranx::RecompilerLayer::Frontend {
bool IsBranchInstruction(const uint32_t instruction) {
    for (constexpr std::array<uint64_t, 12> test_with_mask = {
        0x7C000000, 0x14000000, 0x7C000000, 0x94000000, 0xFF000010, 0x54000000, 0x7E000000, 0x34000000, 0x7E000000, 0x36000000, 0xFFFFFC1F, 0xD61F0000
    }; const auto [inst_mask, result] : test_with_mask|std::ranges::views::pairwise) {
        if ((instruction & inst_mask) == result)
            return true;
    }
    switch (instruction & 0xFFFFFC1F) {
        case 0xD61F0000: // BR
        case 0xD63F0000: // BLR
        case 0xD65F0000: // RET
            return true;
            default: {}
    }
    return false;
}

bool IsConstantInstruction(const uint32_t instruction) {
    return std::ranges::any_of(static_opcodes|std::views::values,
        [instruction](const uint32_t opcode) {
        return opcode == instruction;
    });
}
}