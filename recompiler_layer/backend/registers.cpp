#include "registers.h"

#include <algorithm>
#include <ranges>
template<typename T>
constexpr auto EnumValues(const T &value, const T &value_end) {
    const auto x_a=std::to_underlying(value);
    const auto x_b=std::to_underlying(value_end);

    return std::views::iota(x_a, x_b) | std::views::transform([](const auto value_) {
        return static_cast<T>(value_);
    });
}
namespace Auranx::RecompilerLayer::Backend {
X86Registers RegistersAllocator::Map(const Arm64Registers reg, bool &backup) {
    for (auto &[reg_x86, info_reg_x86]:x86_regs_mapper) {
        if (info_reg_x86.allocated)
            continue;
        info_reg_x86.allocated=true;
        info_reg_x86.target_arm64_reg=reg;

        return reg_x86;
    }
    for (const auto type:EnumValues(X86Registers::Rcx, X86Registers::R15)) {
        if (x86_regs_mapper[type].allocated) {
            if (backup)
                return type;
        }
        backup=false;
        x86_regs_mapper[type].allocated=true;
        return type;
    }
    std::unreachable();
}

X86Registers RegistersAllocator::GetX86(const Arm64Registers reg) {
    for (const auto &[reg_x86, info_reg_x86]:x86_regs_mapper)
        if (info_reg_x86.allocated&&info_reg_x86.target_arm64_reg==reg)
            return reg_x86;
    bool wtf=false;
    return Map(reg, wtf);
}
}
