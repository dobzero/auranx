#include "file_descriptor_handler.h"

#include <ranges>
namespace Auranx::Kernel::Process {
int32_t FileDescriptorHandler::AllocateFd(const Fs::Path &path) {
    if (next_fd) {
        path_map.emplace(next_fd, path);
        return std::exchange(next_fd, 0);
    }
    int32_t fd=0;
    for (auto * fd_bits = bitmask.data();
        fd_bits != bitmask.end(); ++fd_bits) {
        for (uint8_t bit=0; bit<64; bit++, fd++) {
            if (*fd_bits & 1 << bit)
                continue;
            *fd_bits |= 1 << bit;
            break;
        }
    }
    if (static_cast<uint64_t>(fd)==bitmask.size()*sizeof(uint64_t)*8)
        return -1;
    path_map.emplace(fd, path);
    return fd;
}

void FileDescriptorHandler::DeallocateFd(const int32_t fd) {
    if (!path_map.contains(fd)) {
        return;
    }
    if (next_fd) {
        auto *fds_bits = bitmask.data();
        int32_t cp_fd=fd;
        for (uint64_t bit=fd; bit > 64; bit-=64, cp_fd-=64)
            fds_bits++;
        *fds_bits ^= 1 << cp_fd;
    } else {
        next_fd = fd;
    }
    path_map.erase(fd);
}
}
