#pragma once
#include "types.h"

namespace Auranx::Fs {
struct FileEntry {
    uint64_t offset, size;
};

class PartitionFilesystem final : public Directory {
public:
    explicit PartitionFilesystem(const std::shared_ptr<File> &pfs);
    [[nodiscard]] std::vector<Path> ListFiles(int depth, bool folders) const override;

    [[nodiscard]] std::shared_ptr<File> OpenFile(const Path &path, FileOpenMode open_mode) override;
    void Duplicate(const std::shared_ptr<File> &file) override;
    bool is_valid_pfs=false;
private:
    std::unordered_map<std::string_view, FileEntry> files;
    std::shared_ptr<File> pfs_base_file=nullptr;
    off_t filedata=0;

    std::vector<char> string_table;
};
}
