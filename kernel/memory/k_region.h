#pragma once
#include <cstdint>
#include <utility>


namespace Auranx::Kernel::Memory {
enum class RegionType {
    Code, Stack, Heap
};
enum class MemoryType : uint32_t {
    Free=0x00000000,
    Code=0x00DC7E03
};

union MemoryState {
    union {
        struct {
            uint32_t type:8;
            uint32_t unused:20;
        } description;
        uint32_t value;
    }details;
    MemoryState()=default;
    // ReSharper disable once CppNonExplicitConvertingConstructor
    MemoryState(const MemoryType val) : value(std::to_underlying(val)) {}
    auto operator !=(const MemoryType val) const {
        return this->details.value != std::to_underlying(val);
    }
    uint32_t value;
};
static_assert(sizeof(MemoryState) ==sizeof(uint32_t));

struct KMemoryBlockInfo {
    uint64_t base;
    uint64_t size;
    MemoryState state;
};

class KRegion {
public:
    void *start;
    void *end;
};

}
