#pragma once
#include <memory>

#include "encfs/content_archive.h"
#include "partition_filesystem.h"
#include "osfs/os_directory.h"
#include "types.h"

namespace Auranx::Fs {
class SubmissionPackage {
public:
    explicit SubmissionPackage(const std::shared_ptr<File> &nsp, Osfs::OsDirectory &tiks_dir, const std::shared_ptr<Crypto::KeysSet> &keys);
    std::unique_ptr<PartitionFilesystem> main_pfs;

    std::unordered_map<Encfs::ContentType, std::vector<std::shared_ptr<Encfs::ContentArchive>>> nca_by_content;
};
}
