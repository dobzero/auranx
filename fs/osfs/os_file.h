#pragma once
#include "../types.h"
namespace Auranx::Fs::Osfs {
class FileDescriptor {
public:
    FileDescriptor()=default;

    explicit FileDescriptor(const int32_t fd) : file_fd(fd) {}
    virtual ~FileDescriptor() = default;

    [[nodiscard]] void *MapFile() const;
    void UnmapFile(void * addr) const;
    [[nodiscard]] virtual uint64_t GetSize() const;
protected:
    int32_t file_fd=-1;
};
class OsFile final : public File, public FileDescriptor {
public:
    explicit OsFile(const Path &path, FileOpenMode open_mode=FileOpenMode::ReadOnly);
    explicit OsFile(int32_t fd, bool enable_stream_mode=false);
    ~OsFile() override;

    [[nodiscard]] uint64_t GetSize() const override {
        return FileDescriptor::GetSize();
    }
    void SendFile(const std::shared_ptr<OsFile> &to) const;
    explicit operator bool() const override;
    [[nodiscard]] std::string ReadLine() const;

    bool streamed=false;
private:
    ssize_t Read(void *buffer, size_t size, off_t offset) const override;
    ssize_t Write(const void *buffer, size_t size, off_t offset) const override;
};
}
