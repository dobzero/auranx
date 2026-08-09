#pragma once
#include "../types.h"
namespace Auranx::Fs::Osfs {
class OsDirectory final : public Directory {
public:
    explicit OsDirectory(const Path &path) : Directory(path) {
    }
    [[nodiscard]] std::shared_ptr<File> OpenFile(const Path &path, FileOpenMode open_mode) override;
    [[nodiscard]] std::vector<Path> ListFiles(int depth, bool folders) const override;

    void Duplicate(const std::shared_ptr<File> &file) override;

};
}
