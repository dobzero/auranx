#pragma once
#include <cstring>
#include <unordered_map>

#include <vector>
#include "recompiler_layer/types.h"
namespace Auranx::RecompilerLayer::Backend {
class RegistersAllocator {
public:
    struct RegisterAllocationInfo {
        bool allocated;
        bool can_ben_override;
        Arm64Registers target_arm64_reg;
    };
    X86Registers GetX86(Arm64Registers reg);
    X86Registers Map(Arm64Registers reg, bool &backup);
private:
    std::unordered_map<X86Registers, RegisterAllocationInfo> x86_regs_mapper;
};

class AsmBuffer {
public:
    AsmBuffer() {
        buffer.reserve(1024);
    }
    void Emplace(const std::initializer_list<uint8_t> &bytes) {
        for (const auto &byte : bytes)
            buffer.emplace_back(byte);
    }
    template<typename T>
    void Emplace(const T type_bytes) {
        std::array<uint8_t, sizeof(T)> bytes{};
        std::memcpy(bytes.data(), &type_bytes, sizeof(type_bytes));
        for (const auto &byte : bytes)
            buffer.emplace_back(byte);
    }
    std::vector<uint8_t> buffer;
};

}