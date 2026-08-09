#include <sys/mman.h>
#include <sys/prctl.h>

#include "block_builder.h"
namespace Auranx::RecompilerLayer {
constexpr auto BlockSize{256 * 1024 * 1024};
constexpr auto BlockCfgSize{1024 * 512};

void BlockOfCode::SyncBlock() const {
    __builtin___clear_cache(static_cast<char *>(allocated), static_cast<char *>(allocated) + size);
    mprotect(allocated, size, PROT_READ | PROT_EXEC);
}

void BlockOfCode::EnableWrite() const {
    mprotect(allocated, size, PROT_READ | PROT_WRITE);
}

BlockBuilder::BlockBuilder() : size(BlockSize) {
    allocated=mmap(nullptr, size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    prctl(PR_SET_VMA, PR_SET_VMA_ANON_NAME, reinterpret_cast<uintptr_t>(allocated), size, "codecache");
    if (allocated)
        next_block=allocated;
}
BlockBuilder::~BlockBuilder() {
    munmap(allocated, size);
}

BlockOfCode & BlockBuilder::CreateBlock(uint64_t block_size) {
    if (!block_size)
        block_size=BlockCfgSize;
    if (block_size%4096) {
    }

    if (!free_blocks.empty()) {
        code_blocks.splice(code_blocks.end(), free_blocks, free_blocks.begin());
        return code_blocks.back();
    }
    if (static_cast<char*>(next_block) == static_cast<char*>(allocated) + size)
        throw std::bad_alloc();

    BlockOfCode block_of_code{next_block, block_size};
    next_block = static_cast<char*>(next_block) + block_of_code.Pair().second;
    return code_blocks.emplace_back(block_of_code);
}

void BlockBuilder::ReleaseBlock(const BlockOfCode &block) {
    const auto &release_this_block = std::ranges::find(code_blocks, block);
    if (release_this_block == code_blocks.end())
        return;
    free_blocks.splice(free_blocks.end(), code_blocks, release_this_block);
}
}
