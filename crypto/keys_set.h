#pragma once
#include <unordered_map>
#include <variant>
#include <cstring>
#include <memory>
#include <mutex>

#include <fs/osfs/os_directory.h>
namespace Auranx::Crypto {

using Inplace128 = std::array<uint8_t, 16>;
using Inplace256 = std::array<uint8_t, 32>;

template<typename T>
struct Key {
    Key() = default;
    Key(const T &bytes) : key_data(bytes) {}
    auto operator==(const Key& other_key) const {
        return std::ranges::equal(key_data, other_key.key_data);
    }
    T key_data;
};
template<typename T> void hash_combine(size_t &seed, T const &v) {
    std::hash<T> hasher;
    seed ^= hasher(v) + 0x9E3779B9 + (seed << 6) + (seed >> 2);
}
struct Key128Hash {
    std::size_t operator()(const Key<Inplace128> &key) const {
        std::size_t result=0;
        std::array<uint64_t, 2> pairs{};
        std::memcpy(&pairs[0], &key.key_data[0], 8);
        std::memcpy(&pairs[1], &key.key_data[8], 8);
        hash_combine(result, pairs[0]);
        hash_combine(result, pairs[1]);
        return result;
    }
};

enum class KeyOriginType : uint32_t {
    Production,
    Titles
};

enum class KeyAreaEncryptionKeyIndex {
    Application, Ocean, System
};

using MixedKeyTypes = std::variant<Key<Inplace128>, Key<Inplace256>, std::string>;
struct NamedKeyValue {
    MixedKeyTypes key_;
    std::optional<uint64_t> index;
    std::optional<KeyAreaEncryptionKeyIndex> area_encryption_type;
};

class KeysSet {
    public:
    explicit KeysSet(const std::shared_ptr<Fs::Osfs::OsDirectory>& keys_dir);
    ~KeysSet();
    void InsertKey128(const std::string_view &key, const std::string_view &value);
    void InsertKeysTitle(const std::string &lines);

    void InsertNamedKeys(const std::string & lines);

    std::unordered_map<Key<Inplace128>, Key<Inplace128>, Key128Hash> keys_title;
    auto & GetHeaderKey() const {
        const auto &header=header_key->key_;
        const auto &title=std::get<Key<Inplace256>>(header);
        return title.key_data;

    }
    NamedKeyValue * header_key{nullptr};
    std::unordered_map<std::string, NamedKeyValue> named_keys_area_kek;
    std::mutex mutex__named_map; // NOLINT(*-reserved-identifier)
};
}
