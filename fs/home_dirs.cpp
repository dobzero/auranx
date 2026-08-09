
#include <inplace_vector>
#include <algorithm>
#include <unistd.h>
#include <pwd.h>

#include "../types.h"
#include "home_dirs.h"

#include "logger.h"
#include "loaders/loader.h"
#include "osfs/os_file.h"
namespace Auranx::Fs {
using namespace std::filesystem;

HomeDirs::HomeDirs(const Path &new_home) :
    fw_dir(new_home / "fw"),
    tik_dir(new_home / "tiks"),
    keys_dir(new_home / "keys"),
    icons_dir(new_home / "icons"),
    games_dir(new_home / "games"),
    test_files_dir(new_home / "test") {

    if (const Osfs::OsFile max_fd("/proc/sys/fs/file-max", FileOpenMode::ReadOnly); max_fd) {
        const auto line=max_fd.ReadLine();
        max_system_fds=strtoul(line.c_str(), nullptr, 10);
    }

}

void HomeDirs::ScanCacheDirs(const Osfs::OsDirectory &target_dir, const std::function<void(const Osfs::OsDirectory&)>& callback, const bool delete_old) {
    const auto &path_dir=target_dir.path;
    if (delete_old)
        remove_all(path_dir);
    if (!exists(path_dir))
        create_directories(path_dir);
    callback(target_dir);
}

std::vector<Path> HomeDirs::GetElfs() {
    std::array elf_list{FileType::Elf};
    auto result= GetAllOf(elf_list);
    Info()("{} ARM64 ELF files found", result.size());
    return result;
}

std::vector<Path> HomeDirs::GetAllOf(const std::span<FileType> &types) {
    std::vector<Path> result;
    for (const auto &[l_type, lpath] : loadable_files) {
        for (const auto file_type : types) {
            if (file_type==l_type)
                result.emplace_back(lpath);
        }
    }
    return result;
}

void HomeDirs::RescanHome() {
    using Dir=Osfs::OsDirectory;

    auto GetFiles = [&](const Dir &home_dir) {
        const auto &files_list=home_dir.ListAll();
        for (const auto &fs_path :files_list) {
            if (auto [category, type] = GetFileType(fs_path); category == FileCategory::Homebrew)
                loadable_files.emplace_back(type, fs_path);
        }
        std::ranges::move(files_list, std::back_inserter(files));
    };
    auto DeleteOld = [&](const Dir &home_dir) {
        return std::ranges::any_of(std::initializer_list{fw_dir, tik_dir}, [&](const Dir &dir) { return dir == home_dir; });
    };

    for (const auto &home_dir : {fw_dir, tik_dir, keys_dir, icons_dir, games_dir, test_files_dir}) {
        ScanCacheDirs(home_dir, GetFiles, DeleteOld(home_dir));
    }
}

Path GetHomeDir() {
    const auto * home_value = [] {
        if (const auto home_val = std::getenv("HOME"); home_val)
            return home_val;
        const passwd *pwd= getpwuid(getuid());
        return pwd ? pwd->pw_dir : nullptr;
    }();
    return home_value ? home_value : "";
}

bool IsElfDir(const Path &path) {
    const Osfs::OsDirectory elf_dir(path);
    const auto &files = elf_dir.ListFiles(1, false);
    std::unordered_map<std::string, bool > elf_structure;
    for (const auto &elf_dir_file: files) {
        if (elf_dir_file.extension() == ".elf")
            elf_structure["elf"]=true;
    }
    return elf_structure.contains("elf");
}

std::pair<FileCategory, FileType> GetFileType(const Path& path) {
    if (!is_directory(path)) {
        const Osfs::OsFile file_test(path);
        if (const auto magic_value=file_test.ReadType<uint32_t>();
                magic_value == ConstValue<uint32_t>("META"))
            return {FileCategory::Exefs, FileType::Npdm};

        std::inplace_vector<uint8_t, 4096> content(4096);
        file_test.ReadInplace(std::span{content.begin(), content.end()});
        if (const auto details= Loaders::GetTypeByData(content); details != FileType::Other) {
            return {FileCategory::Homebrew, details};
        }
    } else if (IsElfDir(path)) {
        return {FileCategory::Homebrew, FileType::Elf};
    }

    return{};
}
Path GetFdPath(int32_t fd) {
    const auto fd_link = Path{"/proc/self/fd/"} / std::format("{}", fd);
    std::string result;
    result.resize(1024);
    if (const auto link_total=readlink(fd_link.c_str(), result.data(), result.size()); link_total > 0)
        result.resize(link_total);
    else if (link_total==-1)
        return {};
    return result;
}

}
