#pragma once
#include <cstdint>
#include <inplace_vector>
#include <list>

#include "recompiler_layer/types.h"
namespace Auranx::RecompilerLayer::Ir {
enum class IrType {
    Nop,
    Mov,
    SupervisorCall,
    BranchPcRelative,
};
enum class IrValueType {
    Integer,
    Register,
};
union IrValue {
    IrValue(const uint64_t value) : integer(value) {}
    uint64_t integer;
    Arm64Registers regls;
};

class Ir {
public:
    std::optional<IrType> type;

    std::inplace_vector<std::pair<IrValueType, IrValue>, 3> ir_values_ist;
    uint64_t pc;
    [[nodiscard]] bool IsBranch() const;
};

class IrListBuffer {
public:
    std::list<Ir> ir_list;
};
}
