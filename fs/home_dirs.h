#pragma once
#include <functional>

#include "osfs/os_directory.h"
namespace Auranx::Fs {
class HomeDirs {
public:
    explicit HomeDirs(const Path &new_home=std::filesystem::current_path());

    static void ScanCacheDirs(const Osfs::OsDirectory &target_dir, const std::function<void(const Osfs::OsDirectory&)>& callback, bool delete_old) ;

    std::vector<Path> GetElfs();
    std::vector<Path> GetAllOf(const std::span<FileType> &types);
    void RescanHome();

    Osfs::OsDirectory fw_dir;
    Osfs::OsDirectory tik_dir;
    Osfs::OsDirectory keys_dir;
    Osfs::OsDirectory icons_dir;
    Osfs::OsDirectory games_dir;
    Osfs::OsDirectory test_files_dir;

    uint64_t max_system_fds=0;
private:
    std::vector<Path> files;
    std::vector<std::pair<FileType, Path>> loadable_files;
};

bool IsElfDir(const Path &path);
Path GetHomeDir();
}