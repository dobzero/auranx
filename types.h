#pragma once
#include <memory_resource>
#include <inplace_vector>
#include <type_traits>
#include <stacktrace>
#include <iostream>
#include <utility>
#include <cstring>
#include <format>
#include <ranges>
#include <list>

namespace Auranx {
template <typename T> requires std::is_integral_v<T>
T ConstValue(const std::string_view &const_str) {
    T value={};
    const auto [_, status]=std::from_chars(const_str.data(), const_str.data() + const_str.size(), value);
    if (status!=std::errc{}) {
        std::memcpy(&value, const_str.data(), std::min(const_str.size(), sizeof(T)));
    }
    return value;
}

class except : public std::runtime_error {
public:
    template<typename ...Args>
    explicit except(const std::format_string<Args...> &fmt, Args&& ...args) : std::runtime_error(std::format(fmt, args...)) {
#if !NDEBUG
        for (const auto st = std::stacktrace::current(); const auto &st_line:st) {
            std::print(std::cerr, "{} — {}:{}\n", st_line.description(), st_line.source_file(), st_line.source_line());
        }
#endif
    }
};

struct SpanReader {
    explicit SpanReader(const std::span<uint8_t> &data) : local_data(data) {}
    template <typename T> requires std::is_trivial_v<T>
    [[nodiscard]] T Read(const off_t offset=0) const {
        T value;
        std::memcpy(&value, &local_data[offset], sizeof(T));
        return value;
    }
    std::span<uint8_t> local_data;
};

template<typename T> requires std::is_enum_v<T> && std::is_integral_v<std::underlying_type_t<T>>
auto TypeRange(const T first, const T last) {
    return std::views::iota(std::to_underlying(first), std::to_underlying(last) + 1) | std::views::transform([](const auto value) {
        return static_cast<decltype(first)>(value);
    });
}

template<typename T>
auto UnpackItems(uint64_t count, T **items) {
    std::inplace_vector<T *, 100> result;
    if (result.capacity() < count)
        result.reserve(count);
    for (T **start=items; start<items+count; ++start) {
        result.push_back(*start);
    }
    return result;
}
template <typename T, uint64_t Size>
struct FlatList {
    FlatList() : mem_pool(local_buffer.data(), sizeof(local_buffer)), list(&mem_pool) {}
    FlatList(FlatList &&fl_move)=delete;

    std::array<uint8_t, sizeof(T)*Size> local_buffer;
    std::pmr::monotonic_buffer_resource mem_pool;
    std::pmr::list<T> list;
};
namespace Format {
    template <typename T>
    constexpr auto Pointer(T p) -> const void* {
        void *result{};
        memcpy(&result, &p, sizeof(void*));
        return result;
    }
}
}
