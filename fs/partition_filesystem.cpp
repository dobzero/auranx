#include <algorithm>
#include <types.h>
#include "partition_filesystem.h"
#include "logger.h"

namespace Auranx::Fs {
#pragma pack(push, 1)
struct SuperBlock {
    uint32_t magic;
    uint32_t files_count;
    uint32_t string_table_size;
    [[maybe_unused]] uint32_t pad;
};

struct AnyFileEntry {
    uint64_t offset, size;
    uint32_t path_offset;
    [[maybe_unused]] uint32_t hashed_size; // for NCAs this is usually 0x200
};
struct Pfs0FileEntry : AnyFileEntry {};
struct Hfs0FileEntry : AnyFileEntry {
    [[maybe_unused]] uint64_t pad;
    std::array<uint8_t, 0x20> hash_data;
};
#pragma pack(pop)

// https://switchbrew.org/wiki/NCA#PFS0
// https://switchbrew.org/wiki/XCI#PartitionFs
PartitionFilesystem::PartitionFilesystem(const std::shared_ptr<File> &pfs) : Directory(pfs->path), pfs_base_file(pfs) {
    const auto pfs0 = pfs->ReadType<SuperBlock>();
    const auto ishfs = pfs0.magic == ConstValue<uint32_t>("HFS0");
    Success()("new PFS0 at {}, {} files to process", pfs->path.string(), pfs0.files_count);

    files.reserve(pfs0.files_count);
    off_t offset = sizeof(SuperBlock);

    const auto string_table_offset = static_cast<off_t>(offset + pfs0.files_count * (ishfs ? sizeof(Hfs0FileEntry) : sizeof(Pfs0FileEntry)));
    string_table=pfs->ReadVector<char>(pfs0.string_table_size, string_table_offset);
    filedata = string_table_offset + pfs0.string_table_size;
    if (ishfs && filedata % 0x200)
        return;

    std::vector<uint8_t> hash_block_buffer;
    for (uint32_t i = 0; i < pfs0.files_count; i++) {
        const auto entry=pfs->ReadType<Pfs0FileEntry>(offset);
        files.emplace(&string_table[entry.path_offset], FileEntry{filedata + entry.offset, entry.size});

        if (entry.hashed_size > hash_block_buffer.size())
            hash_block_buffer.resize(entry.hashed_size);

        if (ishfs) {
            auto entry_hfs=pfs->ReadType<Hfs0FileEntry>(offset);
            [[maybe_unused]] const auto &hash_info = entry_hfs.hash_data;
            pfs->ReadInplace(std::span(hash_block_buffer), static_cast<off_t>(files[&string_table[entry.path_offset]].offset));

            offset += sizeof(Hfs0FileEntry);
        } else {
            offset += sizeof(Pfs0FileEntry);
        }

    }
    uint64_t total=0;
    std::ranges::for_each(files, [&total](const auto &file) {
        total+=file.second.size;
    });
    auto Percentage= [](const auto part, const auto total_value) {
        return static_cast<double>(part)/total_value*100;
    };
    if (Percentage(total, pfs->GetSize()) > 80.)
        is_valid_pfs=true;
}

std::vector<Path> PartitionFilesystem::ListFiles([[maybe_unused]] int depth, [[maybe_unused]] bool folders) const {
    std::vector<Path> result;
    for (const auto &file_path : files|std::views::keys) {
        result.emplace_back(file_path);
    }
    return result;
}

class PfsOffsetFile final : public File {
public:
    PfsOffsetFile(const std::shared_ptr<File> &pfs_file, const Path & path, const uint64_t start, const uint64_t size) : File(path), start(start), size_(size), base_file(pfs_file) {
        Info()("pfs subfile: try open {}", path.string());
    }
    [[nodiscard]] uint64_t GetSize() const override {
        return size_;
    }
private:
    ssize_t Read(void *buffer, size_t size, const off_t offset) const override {
        return base_file->ReadInplace<uint8_t>({static_cast<uint8_t*>(buffer), size}, static_cast<off_t>(start+offset));
    }
    ssize_t Write(const void *buffer, size_t size, off_t offset) const override {
        std::terminate();
    }
    uint64_t start=0, size_=0;
    std::shared_ptr<File> base_file;
};

std::shared_ptr<File> PartitionFilesystem::OpenFile(const Path &path, const FileOpenMode open_mode) {
    if (open_mode!=FileOpenMode::ReadOnly)
        return nullptr;
    const auto file_it = files.find(path.string());
    if (file_it == files.end())
        return nullptr;
    const auto size=file_it->second.size;
    const auto offset=file_it->second.offset;
    return std::make_shared<PfsOffsetFile>(pfs_base_file, path, offset, size);

}

void PartitionFilesystem::Duplicate(const std::shared_ptr<File> &file) {}
}
