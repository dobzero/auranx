#include <ranges>

#include "types.h"
#include "loaders/loader.h"

namespace Auranx::Fs {
void PathList::AddToList(const std::vector<Path> &paths_) {
    std::ranges::copy(paths_.begin(), paths_.end(), std::back_inserter(paths));
}

Sdmc::Sdmc(const Directory &games_dir) {
    for (const auto &app_files = games_dir.ListFiles(3, false); const auto &sdmc_appfile : app_files) {
        if (std::ranges::find(sdmc_appfile, Path{"switch"}) != sdmc_appfile.end())
            if (const auto &parent_dir=sdmc_appfile.parent_path();
                parent_dir.stem() == sdmc_appfile.stem()) {
                if (Loaders::Loader::CheckSupportedExtension(sdmc_appfile))
                    homebrews[parent_dir.stem()]=sdmc_appfile;
            }
    }

}

std::vector<Path> Sdmc::GetAllHomebrewPaths() const {
    std::vector<Path> result;
    for (const auto &path : homebrews|std::views::values)
        result.push_back(path);
    return result;
}
}
