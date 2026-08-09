#include "keys_set.h"

#include "logger.h"
#include "types.h"
#include "ranges.h"
namespace Auranx::Crypto {

auto to_string(const KeyOriginType type) {
    if (type == KeyOriginType::Titles)
        return "title.keys";
    return "prod.keys";
}
constexpr std::string_view Trim(const std::string_view &str) {
    const auto start=str.find_first_not_of(" \t");
    if (start == std::string_view::npos)
        return "";
    const auto end=str.find_last_not_of(" \t");
    return str.substr(start, end-start+1);
}
std::pair<std::string_view, std::string_view> SplitKeys(const std::string_view &line) {
    const auto pairs=Trim(line);
    auto key = Trim(pairs.substr(0, pairs.find_first_of('=')-1));
    auto value = Trim(pairs.substr(pairs.find_first_of('=')+1));
    return {key, value};
}

using std::operator""sv;
KeysSet::KeysSet(const std::shared_ptr<Fs::Osfs::OsDirectory> &keys_dir) {
    Info()("keyring: testing keys!");
    auto GetAllKeys = [&](std::string &&lines, const KeyOriginType type) {
        if (type != KeyOriginType::Titles) {
            InsertNamedKeys(lines);
        } else {
            InsertKeysTitle(lines);

        }
    };

    for (const auto type : TypeRange(KeyOriginType::Production, KeyOriginType::Titles)) {
        if (const auto &key_lines=keys_dir->OpenFile(to_string(type), Fs::FileOpenMode::ReadOnly); *key_lines) {
            GetAllKeys(key_lines->GetAllLines(), type);
        }
    }
}

KeysSet::~KeysSet() {
    mutex__named_map.unlock();
}

void KeysSet::InsertKey128(const std::string_view &key, const std::string_view &value) {
    const Key key_128(Hex2Bytes<16>(key));
    const Key value_128(Hex2Bytes<16>(value));

    if (!keys_title.contains(key_128))
        keys_title.emplace(key_128, value_128);
}

void KeysSet::InsertKeysTitle(const std::string &lines) {
    keys_title.reserve(std::count(lines.begin(), lines.end(), '\n'));
    for (const auto &line : std::views::split(lines, "\n"sv)) {
        if (line.empty())
            break;
        const auto &[key, value]=SplitKeys(std::string_view{line});
        InsertKey128(key, value);
    }
}

void KeysSet::InsertNamedKeys(const std::string &lines) {
    if (!mutex__named_map.try_lock()) {
        return;
    }
    for (const auto &line : std::views::split(lines, "\n"sv)) {
        auto [key_name, key_value]=SplitKeys(std::string_view{line});

        for (const auto &target_named_keys : {"header_"sv, "key_area_key_"sv, "keyblob_"sv, "titlekek_"sv}) {
            if (!key_name.starts_with(target_named_keys))
                continue;
            const auto key_index = [&] -> std::optional<uint64_t> {
                if (const auto last_char=key_name.find_last_of('_'); last_char!=std::string_view::npos && isxdigit(key_name[last_char+1])) {
                    const auto index_str=key_name.substr(last_char+1);
                    const auto key_index_value=std::strtoul(index_str.data(), nullptr, 16);
                    return key_index_value;
                }
                return {};
            }();
            if (key_name.starts_with("key_area_key_")) {
                KeyAreaEncryptionKeyIndex area_index_key=[&] {
                    const auto area_type=key_name.substr(target_named_keys.size());
                    if (area_type.starts_with("application"))
                        return KeyAreaEncryptionKeyIndex::Application;
                    if (area_type.starts_with("ocean"))
                        return KeyAreaEncryptionKeyIndex::Ocean;
                    return KeyAreaEncryptionKeyIndex::System;
                }();
                named_keys_area_kek.emplace(key_name, NamedKeyValue{Key(Hex2Bytes<16>(key_value)), key_index, area_index_key});
            } else {
                MixedKeyTypes mixed_key_types;
                switch (key_value.size()) {
                    case 32:
                        mixed_key_types= Key(Hex2Bytes<16>(key_value));
                        break;
                    case 64:
                        mixed_key_types= Key(Hex2Bytes<32>(key_value));
                        break;
                    default:
                        mixed_key_types= std::string(key_value);
                        break;
                }

                if (mixed_key_types.index()!=std::variant_npos)
                    named_keys_area_kek.emplace(key_name, NamedKeyValue{mixed_key_types, key_index});
            }

        }
    }
    Info()("keyring: {} new named keys added", named_keys_area_kek.size());
    if (named_keys_area_kek.contains("header_key")) {
        Info()("keyring: header_key found");
        header_key=&named_keys_area_kek.at("header_key");
    }
}
}
