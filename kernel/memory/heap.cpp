#include "heap.h"

Auranx::Kernel::Memory::Heap::Heap(uint64_t total) :
    min_max(std::make_pair(0, total)){

    available.emplace_back(min_max.first, min_max.second);
}

uint64_t Auranx::Kernel::Memory::Heap::GetNextOffset(const uint64_t size) {
    auto &total=available.back();
    const auto result=total.first;
    total.first+=size;
    if (total.first > min_max.second)
        return 0;
    return result;
}
