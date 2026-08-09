#include <algorithm>
#include "content_archive.h"
#include "types.h"
#include "xts_fs.h"

namespace Auranx::Fs::Encfs {

#pragma pack(push, 1)
struct NcaPlainHeader {
    [[maybe_unused]] std::array<uint8_t, 0x100> rsa_2048_fixed_key;
    std::array<uint8_t, 0x100> rsa_2048_npdm_key; // equal to 0 when not a program
    uint32_t magic;
    uint8_t distribution_type;
    ContentType content_type;
    [[maybe_unused]] uint8_t key_gen_old;
    [[maybe_unused]] uint8_t key_area_encryption_key_index;
    [[maybe_unused]] uint64_t content_size;
    [[maybe_unused]] std::array<uint8_t, 0xC00-0x210> pad0;
};
#pragma pack(pop)
static_assert(sizeof(NcaPlainHeader)%0x200==0);

ContentArchive::ContentArchive(const std::shared_ptr<File> &nca, const std::shared_ptr<Crypto::KeysSet> &keys, const bool is_nsp) {
    if (nca->GetSize() < sizeof(NcaPlainHeader)) {
        return;
    }
    auto header=nca->ReadType<NcaPlainHeader>();
    if (header.magic >> 8 != ConstValue<uint32_t>("NCA0") >> 8) {
        const auto & header_key=keys->GetHeaderKey();
        XtsFs xts_decrypt(header_key.data(), header_key.size(), 0, 0x200);
        header = xts_decrypt.Read<NcaPlainHeader>(&header);
    }
    if (!header.distribution_type && is_nsp) {
        throw except{"nca isn't from a downloadable content"};
    }
    if (header.content_type != ContentType::Program) {
        if (std::ranges::none_of(header.rsa_2048_npdm_key, [](const auto byte_rule) { return byte_rule==0; })) {

        }
    }
    this->content_type=header.content_type;
    this->size=header.content_size;

}
}
