#include <sys/sendfile.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <unistd.h>
#include <fcntl.h>

#include "os_file.h"
#include "logger.h"
#include "types.h"

uint64_t Auranx::Fs::Osfs::FileDescriptor::GetSize() const {
    struct stat file_stat={};
    fstat(file_fd, &file_stat);
    return file_stat.st_size;
}
void * Auranx::Fs::Osfs::FileDescriptor::MapFile() const {
    const auto size=GetSize();
    return mmap(nullptr, size, PROT_READ, MAP_PRIVATE, file_fd, 0);
}

void Auranx::Fs::Osfs::FileDescriptor::UnmapFile(void *addr) const {
    const auto size=GetSize();
    munmap(addr, size);
}

Auranx::Fs::Osfs::OsFile::OsFile(const Path &path, const FileOpenMode open_mode) : File(path) {
    const auto &file_path=path.string();
    Info()("osfile: opening file {}", file_path);
    const auto open_flags = [open_mode] {
        int32_t flags=O_RDONLY;
        if (open_mode==FileOpenMode::ReadWrite)
            flags=O_RDWR;
        else if (open_mode==FileOpenMode::Create)
            flags=O_RDWR|O_CREAT;
        return flags;
    }();
    if (open_mode!=FileOpenMode::ReadOnly) {
        file_fd = open(file_path.c_str(), open_flags, 0644);
        if (!file_fd)
            throw except{"can't open/create the file {}", file_path};
        flock lock={};
        if (fcntl(file_fd, F_GETLK, &lock)) {
            lock.l_type=F_WRLCK;
            if (fcntl(file_fd, F_SETLK, &lock))
                throw except{"can't fcntl the file {}", file_path};
        }
    } else {
        file_fd = open(file_path.c_str(), open_flags);
    }

}

Auranx::Fs::Osfs::OsFile::OsFile(const int32_t fd, const bool enable_stream_mode) : File(GetFdPath(fd)), FileDescriptor(fd), streamed(enable_stream_mode) {
}

Auranx::Fs::Osfs::OsFile::~OsFile() {
    if (file_fd!=-1)
        close(file_fd);
}


void Auranx::Fs::Osfs::OsFile::SendFile(const std::shared_ptr<OsFile> &to) const {
    const auto in_fd=file_fd;
    const auto out_fd=to->file_fd;

    const auto size=static_cast<off_t>(GetSize());
    // https://man7.org/linux/man-pages/man2/sendfile.2.html
    if (size>0x7ffff000) {}
    const auto total=ftruncate(out_fd, size);
    for (off_t offset={}; offset<total; ) {
        off_t offset_result{offset};
        if (sendfile(out_fd, in_fd, &offset_result, std::min(size, size-offset)))
            throw std::runtime_error("sendfile failed");
        offset=offset_result;
    }
}

Auranx::Fs::Osfs::OsFile::operator bool() const {
    return file_fd!=-1;
}

std::string Auranx::Fs::Osfs::OsFile::ReadLine() const {
    std::string line;
    line.resize(1024);
    if (Read(line.data(), 1024, 0))
        line.resize(std::ranges::find(line, '\n') - line.begin());
    return line;
}

ssize_t Auranx::Fs::Osfs::OsFile::Read(void *buffer, const size_t size, const off_t offset) const {
    if (streamed)
        return read(file_fd, buffer, size);
    return pread(file_fd, buffer, size, offset);
}

ssize_t Auranx::Fs::Osfs::OsFile::Write(const void *buffer, const size_t size, const off_t offset) const {
    if (streamed)
        return write(file_fd, buffer, size);
    return pwrite(file_fd, buffer, size, offset);
}
