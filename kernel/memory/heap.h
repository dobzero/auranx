#pragma once
#include <cstdint>
#include <vector>

namespace Auranx::Kernel::Memory {
class Heap {
public:
    explicit Heap(uint64_t total);
    uint64_t GetNextOffset(uint64_t size);

    std::pair<uint64_t, uint64_t> min_max;
    std::vector<uint64_t> requests;
    std::vector<std::pair<uint64_t, uint64_t >> available;
};
}
