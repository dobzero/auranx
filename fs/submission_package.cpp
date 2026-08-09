#include <ranges>
#include "submission_package.h"
#include "logger.h"
#include <types.h>



namespace Auranx::Fs {
auto GetNcaType(const Encfs::ContentType type) {
    switch (type) {
        case Encfs::ContentType::Program:
            return "program";
        case Encfs::ContentType::Meta:
            return "meta";
        case Encfs::ContentType::Control:
            return "control";
        case Encfs::ContentType::Manual:
            return "manual";
        case Encfs::ContentType::Data:
            return "data";
        case Encfs::ContentType::PublicData:
            return "public_data";
        default:
            std::unreachable();
    }
}
SubmissionPackage::SubmissionPackage(const std::shared_ptr<File> &nsp, Osfs::OsDirectory &tiks_dir, const std::shared_ptr<Crypto::KeysSet> &keys) :
    main_pfs(std::make_unique<PartitionFilesystem>(nsp)) {

    const auto &files=main_pfs->ListAll();
    for (const auto &file_path : files) {
        bool is_nca=true;
        if (file_path.extension() == ".tik") {
            const auto sp_tik_file=main_pfs->OpenFile(file_path, FileOpenMode::ReadOnly);
            if (auto out_tik=tiks_dir.OpenFile(file_path, FileOpenMode::ReadOnly); !*out_tik)
                tiks_dir.Duplicate(sp_tik_file);
            continue;
        }
        for (const auto &exc_fmts : {".cert"})
            if (file_path.extension() == exc_fmts)
                is_nca=false;
        if (!is_nca)
            continue;

        auto nca = std::make_shared<Encfs::ContentArchive>(main_pfs->OpenFile(file_path, FileOpenMode::ReadOnly), keys);
        Info()("preparing new nca named {} of type #{}", file_path.string(), GetNcaType(nca->content_type));
        auto &types = nca_by_content[nca->content_type];
        types.emplace_back(std::move(nca));
    }
    uint64_t total_size=0;
    for (const auto &ncas_by:nca_by_content|std::views::values) {
        for (const auto &nca:ncas_by) {
            total_size+=nca->size;
        }
    }
    if (nsp->GetSize() < total_size) {
        throw except{"wtf1"};
    }
}
}
