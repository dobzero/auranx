#include "loader.h"
#include "logger.h"

namespace Auranx::Loaders {
Nsp_Loader::Nsp_Loader(const std::shared_ptr<Fs::File> &nsp, Fs::Osfs::OsDirectory &tiks_dir, const std::shared_ptr<Crypto::KeysSet> &keys) : Loader(LoaderType::Nsp),
    fs_sp_loader(std::make_unique<Fs::SubmissionPackage>(nsp, tiks_dir, keys)) {
    Info()("nsp loader finished");

}

bool Nsp_Loader::CheckFileType(const std::shared_ptr<Fs::File> &file) {
    if (const Fs::PartitionFilesystem pfs{file}; pfs.is_valid_pfs)
        if (const auto files=pfs.ListAll(); !files.empty())
            return true;
    return false;
}

void Nsp_Loader::GetContent() {
}

void Nsp_Loader::Load(Kernel::Process::KProcess *into) {
}
}
