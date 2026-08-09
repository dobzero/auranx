#pragma once
#include <cstdint>
#include <vector>

namespace Auranx::RecompilerLayer {
class Arm64Compiler {
public:
    explicit Arm64Compiler(std::vector<uint32_t> &instr_memory) : memory_out(instr_memory) {
        memory_out.resize(1024);
    }
    void Nop() const {
        memory_out.emplace_back(0xD503201F);
    }
    void Svc(const uint16_t imm) const {
        memory_out.emplace_back(0xD4000001 | (imm << 5));
    }
    void B(const int32_t offset) const {
        memory_out.emplace_back(B_(offset));
    }
    static uint32_t B_(const int32_t offset) {
        const int32_t imm26=offset>>2;
        return (0x14000000|(imm26 & 0x03FFFFFF));
    }

    std::vector<uint32_t> &memory_out;
};
}
