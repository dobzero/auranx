#include "os_directory.h"
#include "os_file.h"
namespace Auranx::Fs::Osfs {
std::shared_ptr<File> OsDirectory::OpenFile(const Path &path, const FileOpenMode open_mode) {
    for (const auto &file : cached_files) {
        if (file->path != path)
            continue;
        this->cached_hits++;
        return file;
    }
    const auto result=std::make_shared<OsFile>(this->path / path, open_mode);
    if (*result)
        cached_files.push_back(result);
    return result;
}

std::vector<Path> OsDirectory::ListFiles(const int depth, const bool folders) const {
    std::vector<Path> result;
    using fs_recursive= std::filesystem::recursive_directory_iterator;
    for (auto path_it=fs_recursive(path); path_it!=fs_recursive{}; ++path_it) {
        if (path_it.depth() >= depth)
            continue;

        if (path_it->is_regular_file() || (folders && path_it->is_directory()))
            result.push_back(path_it->path());
    }
    return result;
}

void OsDirectory::Duplicate(const std::shared_ptr<File> &file) {
    const auto &path=file->path;
    if (exists(path))
        remove(path);
    const auto &target_file=std::dynamic_pointer_cast<OsFile>(OpenFile(path, FileOpenMode::Create));
    if (const auto real_file = std::dynamic_pointer_cast<OsFile>(file)) {
        real_file->SendFile(target_file);
        return;
    }
    std::vector<uint8_t> buffer(4 * 1024);
    for (off_t pos_i=0; pos_i<static_cast<off_t>(file->GetSize()); ) {
        if (const auto remain_size{file->GetSize() - pos_i};
                remain_size < buffer.size())
            buffer.resize(remain_size);
        file->ReadInplace(std::span(buffer), pos_i);
        if (static_cast<size_t>(target_file->WriteVector(buffer, pos_i)) != buffer.size()) {}
        pos_i+=static_cast<off_t>(buffer.size());
    }

}
}
