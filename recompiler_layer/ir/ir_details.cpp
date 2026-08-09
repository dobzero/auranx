#include "ir_types.h"

namespace Auranx::RecompilerLayer::Ir {
bool Ir::IsBranch() const {
    switch (type.value_or(IrType::Nop)) {
        case IrType::BranchPcRelative:
            return true;
        default: {}
    }
    return false;
}
}
