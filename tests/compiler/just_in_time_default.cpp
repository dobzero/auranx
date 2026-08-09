#include "just_in_time_default.h"

#include "types.h"

namespace Auranx::RecompilerLayer {


Jit::~Jit() {
}

void Jit::AddLabel(const std::string &label) {
    if (!memory_label.contains(label)) {
        memory_label.emplace(label, memory.size()*4);
        if (!fix_branch.contains(label))
            return;
    }
    for (auto fix_it=fix_branch.begin(); fix_it!=fix_branch.end(); ) {
        if (fix_it->first!=label) {
            ++fix_it;
            continue;
        }
        if (!Frontend::IsBranchInstruction(memory[fix_it->second/4]))
            throw except{"invalid instruction at offset: {}", fix_it->second};
        memory[fix_it->second/4]=B_(static_cast<int32_t>(memory_label[label]-fix_it->second));
        fix_it = fix_branch.erase(fix_it);
    }

}
void Jit::SvcHandler(uint32_t svc_number) {
    std::println("SVC: {}", svc_number);
}

uint32_t Jit::ReadInt(const uint64_t vaddr) {
    if (!(vaddr%4) && vaddr < memory.size()*4)
        return memory[vaddr?vaddr/4:0];
    return {};
}
}
