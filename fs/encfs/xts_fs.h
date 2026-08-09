#pragma once
#include "aes_cipher.h"
namespace Auranx::Fs::Encfs {

class XtsFs {
public:
    XtsFs(const uint8_t *key, int32_t key_length, uint64_t sector_start_, uint64_t sector_size_);

    uint64_t Update(uint8_t *output, const uint8_t *input, uint64_t offset, uint64_t size);
    template <typename T>
    T Read(const void *input, const uint64_t size=sizeof(T), const uint64_t offset=0) {
        T value;
        Update(reinterpret_cast<uint8_t *>(&value), static_cast<const uint8_t *>(input), offset, size);
        return value;
    }

    AesCipher xts_cypher;
    uint64_t sector=0;
    uint64_t sector_size=0x200;


    uint64_t updated_size=0;
};
}
