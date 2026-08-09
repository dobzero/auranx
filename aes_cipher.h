#pragma once

#include <mbedtls/cipher.h>
namespace Auranx {
enum class AesCypherType {
    AesXts128
};
class AesCipher {
public:
    AesCipher(AesCypherType type_cypher, const uint8_t *key, int32_t key_length, bool encrypt);
    ~AesCipher();

    void UpdateIv(uint64_t sector, void(* callback)(std::array<uint8_t, 16> &tweak, uint64_t sector));

    AesCypherType type;

    void Update(uint8_t *output, const uint8_t *input, uint64_t size);
private:
    mbedtls_cipher_context_t ctx{};
};
}
