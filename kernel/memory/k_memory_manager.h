#pragma once
#include <inplace_vector>
#include <unordered_map>
#include <list>
#include <map>

#include "k_region.h"
#include "heap.h"
namespace Auranx::Kernel::Memory {
enum class MemoryRegionType {
    AddressSpace,
    Alias,
    Heap,
    Code,
    TlsIo,
    Stack,
};
struct MemoryRegion {
    uint8_t *base;
    size_t size;
};
class KMemoryManager {
public:
    explicit KMemoryManager(bool is64bits=true);
    ~KMemoryManager();

    void MapMemory(const KMemoryBlockInfo &block);
    void UnmapMemory(const KMemoryBlockInfo &block);

    std::inplace_vector<std::pair<RegionType, KRegion>, 3> packed_regions;
    std::unordered_map<RegionType, std::list<KMemoryBlockInfo>> allocations_by_region;

    void InitializeAddressSpace(uint64_t width, bool enable_aslr);
    std::unordered_map<MemoryRegionType, MemoryRegion> regions;
    std::pair<void*, uint64_t> vma_region, base;
private:
    struct MemoryChunk {
        KMemoryBlockInfo block;
        bool mapped;
    };
    std::map<uint64_t, MemoryChunk> heap_blocks;
    auto GetBlockStride(const KMemoryBlockInfo &block) {
        const auto first_it=heap_blocks.lower_bound(block.base);
        const auto last_it=heap_blocks.lower_bound(block.base + block.size);
        return std::make_pair(first_it, last_it);
    }

    Heap heap_tracker{4ULL * 1024 * 1024 * 1024};

    int32_t ramfd=0;
};
}
