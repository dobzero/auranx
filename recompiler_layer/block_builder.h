#pragma once
#include <cstdint>
#include <list>

namespace Auranx::RecompilerLayer {
class BlockOfCode {
public:
    BlockOfCode()=default;
    BlockOfCode(void * base, const uint64_t size_) : allocated(base), size(size_) {}
    auto Pair() {
        return std::make_pair(allocated, size);
    }
    void SyncBlock() const;
    void EnableWrite() const;

    bool operator==(const BlockOfCode &boc) const {
        return allocated == boc.allocated && size == boc.size;
    }

private:
    void *allocated{};
    uint64_t size{};
};

class BlockBuilder {
    public:
    BlockBuilder();
    ~BlockBuilder();

    BlockOfCode & CreateBlock(uint64_t block_size);
    void ReleaseBlock(const BlockOfCode & block);

    std::list<BlockOfCode> free_blocks;
    std::list<BlockOfCode> code_blocks;

private:
    void *allocated{};
    uint64_t size{};
    void *next_block{};
};

}
