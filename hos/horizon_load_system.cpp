#include <algorithm>
#include <print>
#include "horizon_os.h"
#include "logger.h"

template <typename T>
static std::shared_ptr<T> ShareThis(T * self) {
    return std::shared_ptr<T>(self, []([[maybe_unused]] T * destroy){});
}

// TODO
static auto ToFileType(const std::span<Auranx::Loaders::LoaderType> &l_types) {
    std::vector<Auranx::Fs::FileType> types;
    for (const auto &loader_type : l_types) {
        if (loader_type==Auranx::Loaders::LoaderType::Nsp)
            types.push_back(Auranx::Fs::FileType::Nsp);
        if (loader_type==Auranx::Loaders::LoaderType::Nro)
            types.push_back(Auranx::Fs::FileType::Nro);
        if (loader_type==Auranx::Loaders::LoaderType::Elf)
            types.push_back(Auranx::Fs::FileType::Elf);
    }
    return types;
}

constexpr std::initializer_list<Auranx::Fs::Path> FilterNxFiles {
};
void Auranx::Hos::Horizon::SortFirstApp() {
    const Fs::Sdmc sdcard_fs(aura_dirs.games_dir);

    Fs::PathList list;
    auto sdcard_brews=sdcard_fs.GetAllHomebrewPaths();
    auto paths_to_remove= std::ranges::remove_if(sdcard_brews, [](const auto &path_brew) {
        return std::ranges::any_of(FilterNxFiles, [&](const auto &remove_homebrew_files) {
            if (std::ranges::find(path_brew, remove_homebrew_files) != path_brew.end())
                return true;
            return false;
        });
    });
    sdcard_brews.erase(paths_to_remove.begin(), paths_to_remove.end());
    auto types=ToFileType(loader_filter_types);
    if (std::ranges::contains(types, Fs::FileType::Nro))
        list.AddToList(sdcard_brews);
    list.AddToList(aura_dirs.GetAllOf(types));

    if (const auto loaders=Loaders::GetLoaders(list, *this); !loaders.empty())
        loader_current=loaders.front();
}

void Auranx::Hos::Horizon::DoLoad() const {
    if (!loader_current)
        return;

    auto * ld_process = process_manager.CreateProcess();
    if (!ld_process)
        return;
    loader_current->Load(ld_process);
    if (!loader_current->Failed()) {}
}

void Auranx::Hos::Horizon::ReloadHos() {
    keys_set = std::make_shared<Crypto::KeysSet>(ShareThis<Fs::Osfs::OsDirectory>(&aura_dirs.keys_dir));
    Info()("hos reloaded");
}

void Auranx::Hos::Horizon::ListProcs() const {
    const auto &process_list=kernel->process_list;
    std::println("pid\tservice\tname\t");
    for (const auto &[pid, ls_proc] : process_list) {
        std::println("{}\t{}\t{}", pid, ls_proc->is_system==true, std::string_view{ls_proc->name_or_service});
    }
}