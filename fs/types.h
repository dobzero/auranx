#pragma once
#include <unordered_map>
#include <filesystem>
#include <utility>
#include <vector>
#include <list>

namespace Auranx::Fs {
using Path=std::filesystem::path;
struct FsBase {
    virtual ~FsBase() = default;

    explicit FsBase(Path path_fs) : path(std::move(path_fs)) {}
    bool operator==(const FsBase &right) const {
        return path == right.path;
    }
    Path path;
    bool writable=false;

    virtual explicit operator bool() const { return false; };
};

enum class FileOpenMode {
    ReadOnly,
    ReadWrite,
    Create
};

class File : public FsBase {
    public:
    explicit File(const Path & path) : FsBase(path) {}
    [[nodiscard]] virtual uint64_t GetSize() const = 0;
    [[nodiscard]] std::string GetAllLines() const;

    template<typename T> requires std::is_trivial_v<T>
    T ReadType(const off_t offset=0) const {
        T value={};
        Read(reinterpret_cast<void *>(&value), sizeof(T), offset);
        return value;
    }
    template<typename T> requires std::is_trivial_v<T>
    auto ReadInplace(const std::span<T> &content, const off_t offset=0) const {
        if (content.empty())
            return ssize_t{};
        return Read(reinterpret_cast<void *>(content.data()), content.size() * sizeof(T), offset);
    }
    template<typename T> requires std::is_trivial_v<T>
    std::vector<T> ReadVector(const uint64_t size, const off_t offset=0) const {
        std::vector<T> result(size);
        Read(reinterpret_cast<void *>(result.data()), size * sizeof(T), offset);
        return result;
    }
    template<typename T> requires std::is_trivial_v<T>
    auto WriteVector(const std::vector<T> &content, const off_t offset=0) const {
        return Write(content.data(), content.size() * sizeof(T), offset);
    }

    private:
    virtual ssize_t Read(void *buffer, size_t size, off_t offset) const=0;
    virtual ssize_t Write(const void *buffer, size_t size, off_t offset) const=0;
};
class Directory : public FsBase {
    public:
    explicit Directory(const Path& path) : FsBase(path) {}
    [[nodiscard]] virtual std::vector<Path> ListFiles(int depth,bool folders) const =0;
    [[nodiscard]] std::vector<Path> ListAll() const {
        return ListFiles(120, true);
    }
    [[nodiscard]] virtual std::shared_ptr<File> OpenFile(const Path& path, FileOpenMode open_mode)=0;

    virtual void Duplicate(const std::shared_ptr<File> &file)=0;
protected:
    std::list<std::shared_ptr<File>> cached_files;
    uint64_t cached_hits=0;

};

struct PathList {
    std::vector<Path> paths;
    bool real=true;
    void AddToList(const std::vector<Path> & paths_);
};
class Sdmc final {
    public:
    explicit Sdmc(const Directory &games_dir);

    std::vector<Path> GetAllHomebrewPaths() const;
private:
    std::unordered_map<std::string, Path> homebrews;
};

enum class FileCategory {
    Other,
    Exefs,
    Homebrew
};
enum class FileType {
    Other,
    Npdm,
    Nro,
    Nsp,
    Elf
};
std::pair<FileCategory, FileType> GetFileType(const Path &path);
Path GetFdPath(int32_t fd);

}
