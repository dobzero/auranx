#pragma once
#include "crypto/keys_set.h"
#include "fs/types.h"

namespace Auranx::Fs::Encfs {
enum class ContentType : uint8_t {
    Program, Meta, Control, Manual, Data, PublicData
};

class ContentArchive {
    public:
    explicit ContentArchive(const std::shared_ptr<File> &nca, const std::shared_ptr<Crypto::KeysSet> &keys, bool is_nsp=false);
    ContentType content_type=ContentType::Program;
    uint64_t size=0;
};

}
