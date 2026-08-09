#pragma once
#include <array>
#include <cstdint>
#include <unordered_map>

#include "fs/types.h"
namespace Auranx::Kernel::Process {
class FileDescriptorHandler {
    public:

    int32_t AllocateFd(const Fs::Path &path);
    void DeallocateFd(int32_t fd);

private:
    std::unordered_map<uint32_t, Fs::Path> path_map;
    int32_t next_fd={};
    std::array<uint64_t, 3> bitmask{};
};
}
