#pragma once
#include <array>
#include <cstdint>
#include <ranges>
#include <utility>

namespace Auranx {
template<typename T, uint64_t Size>
struct AdapterEmplaceBack {
    explicit AdapterEmplaceBack(std::array<T, Size> & stl ) : container(stl) {}
    auto emplace_back(const T & data) {
        return &(container[next_index++]=data);
    }
    std::array<T, Size> & container;
    uint64_t next_index{};
};

template <uint64_t Size>
auto Hex2Bytes(const std::string_view &values) {
    std::array<uint8_t, Size> result_array{};
    if (!values.empty() && values.size()/2>result_array.size()) {
        return result_array;
    }
    AdapterEmplaceBack placeable(result_array);
    for (const auto byte_chars: values|std::views::chunk(2)) {
        auto Hex2Byte=[](const auto _char) {
            if (_char >= '0' && _char <= '9')
                return _char-'0';
            if (_char >= 'a' && _char <= 'f')
                return _char-'a'+10;
            if (_char >= 'A' && _char <= 'F')
                return _char-'A'+10;
            std::unreachable();
        };
        placeable.emplace_back(Hex2Byte(byte_chars[0]) << 4| Hex2Byte(byte_chars[1]));
    }
    return result_array;
}
}
