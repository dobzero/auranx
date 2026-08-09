#include "types.h"
#include "xts_fs.h"
namespace Auranx::Fs::Encfs {
XtsFs::XtsFs(const uint8_t *key, const int32_t key_length, const uint64_t sector_start_, const uint64_t sector_size_) : xts_cypher(AesCypherType::AesXts128, key, key_length, false), sector(sector_start_), sector_size(sector_size_) {}

void GetNintendoTweak(std::array<uint8_t, 16> &tweak, const uint64_t sector) {
    /*
    for (int64_t i=0; i<8; i++) {
        tweak[i]=sector>> (64-(i?i+1:1)*8)&0xFF;
    }
    */
    const auto result=std::byteswap(sector);
    memcpy(tweak.data()+8, &result, 8);
    memset(tweak.data(), 0, 8);
}

uint64_t XtsFs::Update(uint8_t *output, const uint8_t *input, const uint64_t offset, const uint64_t size) {
    uint64_t result=0;
    if (offset%sector_size||offset%size) {
        throw except{"offset needs to be aligned to sector_size"};
    }

    uint64_t update_sector=sector+offset?offset/sector_size:0;
    for (uint64_t i_off = 0; i_off < size; i_off+=sector_size) {
        xts_cypher.UpdateIv(update_sector, GetNintendoTweak);
        xts_cypher.Update(output+i_off, input+i_off, sector_size);
        result+=sector_size;
        update_sector++;
    }
    updated_size+=result;
    return result;
}
}
