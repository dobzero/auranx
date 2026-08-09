// ReSharper disable CppUseStructuredBinding
#include <sys/mman.h>
#include <unistd.h>
#include <random>

#include "k_memory_manager.h"
#include "logger.h"
#include "types.h"
namespace Auranx::Kernel::Memory {
struct AddressSpace {
    [[maybe_unused]] uint64_t total_memory, code_size, tls_size, alias_size, heap_size, stack_size;
} address_space_32 = {
    .total_memory = 2 * 1024 * 1024
}, address_space_39 = {
    .total_memory = 512ULL * 1024 * 1024 * 1024,
    .code_size = 128ULL * 1024 * 1024 * 1024,
    .tls_size = 128ULL * 1024 * 1024 * 1024,
    .alias_size = 64ULL * 1024 * 1024 * 1024,
    .heap_size = 128ULL * 1024 * 1024 * 1024,
    .stack_size = 64ULL * 1024 * 1024 * 1024,
};

KMemoryManager::KMemoryManager(const bool is64bits) {
    ramfd=memfd_create("ramfd", 0);
    const auto size=4ULL * 1024 * 1024 * 1024;
    if (ftruncate(ramfd, size))
        throw except("can't resize memfd");

    const auto total_memory=(is64bits?address_space_39:address_space_32).total_memory;

    base=std::make_pair(mmap(nullptr, size, PROT_READ|PROT_WRITE, MAP_SHARED, ramfd, 0), size);
    vma_region=std::make_pair(mmap(reinterpret_cast<void*>(total_memory), total_memory, PROT_NONE, MAP_FIXED|MAP_SHARED, ramfd, 0), total_memory);
    this->heap_blocks.insert_or_assign(total_memory,
        MemoryChunk{KMemoryBlockInfo{
            .size=total_memory, .state=MemoryType::Free
        }}
    );
}

KMemoryManager::~KMemoryManager() {
    if (const auto [addr, size]=base; addr)
        munmap(addr, size);
    if (const auto [addr, size]=vma_region; addr)
        munmap(addr, size);
    close(ramfd);

}

void KMemoryManager::MapMemory(const KMemoryBlockInfo &block) {
    auto [last_it, first_it]=GetBlockStride(block);

    // best case, region not mapped yet
    auto &[current_block, mapped]=first_it->second;
    const bool split=[&]{
        return current_block.size > block.size;
    }();
    if (last_it == first_it && split) {
        current_block.size -= block.size;
    } else if (last_it->second.block.base - first_it->second.block.base >= block.size) {
        heap_blocks.erase(last_it);
    }

    if (!first_it->second.mapped) {
        if (mmap(reinterpret_cast<void *>(block.base), block.size,
            PROT_READ|PROT_WRITE, MAP_FIXED|MAP_SHARED, ramfd, static_cast<off_t>(heap_tracker.GetNextOffset(block.size))) == MAP_FAILED)
            return;
        heap_blocks.insert_or_assign(block.base, MemoryChunk{block, true});
    }

    current_block.base+=block.size;
    heap_blocks.insert_or_assign(block.base+block.size, first_it->second);
}

void KMemoryManager::UnmapMemory(const KMemoryBlockInfo &block) {
    auto [last_it, first_it]=GetBlockStride(block);
    if (last_it == first_it)
        return;
    for (auto first_marked_it=first_it;
            first_marked_it != last_it; ++first_marked_it) {
        first_marked_it=heap_blocks.erase(first_marked_it);
    }
    auto big_block=block;
    big_block.state=MemoryType::Free;
    munmap(reinterpret_cast<void *>(block.base), block.size);

    heap_blocks.insert_or_assign(block.base, MemoryChunk{big_block});
}


void KMemoryManager::InitializeAddressSpace(const uint64_t width, const bool enable_aslr) {
    const auto &address_space_info = [&] {
        switch (width) {
            default:
            case 39:
                return address_space_39;
            case 32:
                return address_space_32;
        }
    }();

    auto GetRandomOffset = [] {
        auto GetRandomBytes = [](const uint64_t min, const uint64_t max) {
            std::random_device rd_gen;
            std::mt19937 rng{rd_gen()};
            std::uniform_int_distribution dist(min, max);
            return dist(rng);
        };
        return GetRandomBytes(0, 0x6400) << 21;
    };

    uint64_t addr=0x80000000;
    regions.emplace(MemoryRegionType::AddressSpace, MemoryRegion{
        .base=reinterpret_cast<uint8_t *>(addr), .size=address_space_info.total_memory,
    });
    regions.emplace(MemoryRegionType::Alias, MemoryRegion{
        .base=reinterpret_cast<uint8_t *>(addr), .size = address_space_info.alias_size
    });
    addr += regions[MemoryRegionType::Alias].size;
    regions.emplace(MemoryRegionType::Heap, MemoryRegion{
        .base=reinterpret_cast<uint8_t *>(addr), .size = address_space_info.heap_size
    });
    addr += regions[MemoryRegionType::Heap].size;

    const auto aslr_region_begin = addr;
    const auto code_size=address_space_info.code_size;
    const auto tls_size=address_space_info.tls_size;
    const auto aslr_region_end = addr + code_size + tls_size;

    for (uint64_t aslr = aslr_region_begin; aslr < aslr_region_end; ) {
        const auto type = aslr == aslr_region_begin ? MemoryRegionType::Code : MemoryRegionType::TlsIo;
        const auto salt_offset=enable_aslr?GetRandomOffset():0;
        auto *region_begin = reinterpret_cast<uint8_t *>(aslr) + salt_offset;
        auto *region_end = region_begin + (type == MemoryRegionType::Code ? code_size : tls_size) - salt_offset;

        bool overlap=false;
        for (const auto &[sorted_begin, sorted_size] : regions|std::views::values) {
            if (sorted_size == regions[MemoryRegionType::AddressSpace].size)
                continue;
            if (sorted_begin + sorted_size > region_begin || region_end < sorted_begin) {
                overlap=true;
            }
        }
        if (overlap)
            continue;
        regions.emplace(type, MemoryRegion{.base=region_begin, .size=static_cast<uint64_t>(region_end-region_begin)});
        aslr = reinterpret_cast<uint64_t>(region_end);
        if (type == MemoryRegionType::TlsIo)
            addr = aslr;
    }

    regions.emplace(MemoryRegionType::Stack, MemoryRegion{
        .base=reinterpret_cast<uint8_t *>(addr), .size = address_space_info.stack_size
    });
    addr += regions[MemoryRegionType::Stack].size;

    Info()("* current kernel memory layout:");
    Info()("region type\tbase address\tsize");
    for (const auto &[region_type, region] : regions) {
        auto region_type_name = [region_type, width] -> std::string {
            switch (region_type) {
                case MemoryRegionType::AddressSpace:
                    return std::format("address space {}", width);
                case MemoryRegionType::Alias:
                    return "alias";
                case MemoryRegionType::Heap:
                    return "heap";
                case MemoryRegionType::Code:
                    return "code";
                case MemoryRegionType::TlsIo:
                    return "tls_io";
                case MemoryRegionType::Stack:
                    return "stack";
                default:
                    std::unreachable();
            }
        }();
        Info()("{}\t{}\t{:X}", region_type_name, Format::Pointer(region.base), region.size);
    }

    if (addr > address_space_info.total_memory) {}
}
}
