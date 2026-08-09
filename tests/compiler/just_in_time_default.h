#pragma once
#include <print>
#include <vector>

#include <recompiler_layer/recompiler.h>
#include <recompiler_layer/frontend/translator.h>
#include "arm64.h"

namespace Auranx::RecompilerLayer {
class Jit final:public Recompiler, Arm64Compiler {
public:
    void AddLabel(const std::string &label);

    template <typename T> requires std::is_arithmetic_v<T>
    auto Goto(const std::string &label) {
        if (memory_label.contains(label))
            return static_cast<T>(memory_label[label]-memory.size()*4);
        fix_branch.emplace(label, memory.size()*4);
        return 0;
    }

    Jit();
    ~Jit();
    uint32_t ReadInt(uint64_t vaddr) override;

    void SvcHandler(uint32_t svc_number) override;

    std::unordered_map<std::string, uint64_t> memory_label;
    std::unordered_map<std::string, uint64_t> fix_branch;
    std::vector<uint32_t> memory;
};
}