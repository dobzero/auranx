
#include <inplace_vector>
#include <cstring>
#include <span>
#include "aes_cipher.h"
namespace Auranx {
AesCipher::AesCipher(const AesCypherType type_cypher, const uint8_t *key, const int32_t key_length, const bool encrypt) : type(type_cypher) {
    mbedtls_cipher_init(&ctx);
    mbedtls_cipher_setup(&ctx, mbedtls_cipher_info_from_type([type_cypher] {
        switch (type_cypher) {
            case AesCypherType::AesXts128:
                return MBEDTLS_CIPHER_AES_128_XTS;
        }
        return MBEDTLS_CIPHER_NULL;
    }()));

    if (mbedtls_cipher_get_key_bitlen(&ctx) != key_length * 8) {
    }
    mbedtls_cipher_setkey(&ctx, key, key_length*8, encrypt?MBEDTLS_ENCRYPT:MBEDTLS_DECRYPT);

}

AesCipher::~AesCipher() {
    mbedtls_cipher_free(&ctx);
}

void AesCipher::UpdateIv(const uint64_t sector, void(*callback)(std::array<uint8_t, 16> &tweak, uint64_t sector)) {
    std::array<uint8_t, 16> tweak{};
    callback(tweak, sector);
    mbedtls_cipher_set_iv(&ctx, tweak.data(), tweak.size());
}


// (start1 < end2) && (start2 < end1);
static bool IsOverlap(std::span<const uint8_t> buffer1, std::span<const uint8_t> buffer2) {
    const auto end1 = buffer1.begin() + static_cast<int64_t>(buffer1.size());
    const auto end2 = buffer2.begin() + static_cast<int64_t>(buffer2.size());
    return buffer1.data() < end2.base() && buffer2.data() < end1.base();
}

void AesCipher::Update(uint8_t *output, const uint8_t *input, const uint64_t size) {
    std::inplace_vector<uint8_t, 4096> buffer(4096);
    auto * dest = [&] -> uint8_t *{
        if (output == input || IsOverlap({output, size}, {input, size}))
            return buffer.data();
        return output;
    }();

    for (uint64_t i_off=0; i_off<size; ) {
        const auto step_size=std::min(size-i_off, 4096UL);
        uint64_t step_out=0;
        mbedtls_cipher_update(&ctx, input+i_off, step_size, dest+i_off, &step_out);

        i_off+=step_out;
    }

    if (dest!=output)
        std::memcpy(output, dest, size);
}
}
