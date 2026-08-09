#include <unordered_map>
#include <vector>
#include <ranges>

#include "recompiler_layer/ir/ir_types.h"
namespace Auranx::RecompilerLayer::Frontend {

enum class BitClass {
    Constant,
    Immediate16,
    Immediate26
};
struct BitsRange {
    explicit BitsRange(const BitClass bits, const uint32_t value=0, const uint32_t end_=0, const uint32_t pos_=0) : type(bits), v(value), p(pos_), e(end_) {}
    BitClass type;
    uint32_t v, p, e;

    [[nodiscard]] auto Compare(const uint32_t value) const {
        const auto match_with=value >> p;
        if (e==31&&match_with==v)
            return true;
        for (uint32_t i=0; i<e-p; i++)
            if ((match_with&(1<<i)) != (v&(1<<i)))
                return false;
        return true;
    }
    template <typename T> requires std::is_arithmetic_v<T>
    [[nodiscard]] auto Bits(const uint32_t value) const {
        const auto from_=value>>p;
        T result={};
        for (size_t i=0; i<e-p; i++)
            result|=from_&(1<<i);
        return result;
    }
};

struct OpcodeLayout {
    OpcodeLayout(const std::vector<BitsRange> &bits_) {
        for (const BitsRange& bit : bits_) {
            bit_ranges.emplace_back(bit);
        }
    }
    template<std::size_t N>
    [[nodiscard]] auto GetImmediate(const uint32_t instruction) const {
        for (const BitsRange& bit : bit_ranges) {
            if constexpr (N==16)
                if (bit.type==BitClass::Immediate16)
                    return bit.Bits<uint16_t>(instruction);
            if constexpr (N==26)
                if (bit.type==BitClass::Immediate26)
                    return bit.Bits<uint32_t>(instruction);
        }
        std::unreachable();
    }

    [[nodiscard]] auto IsMatch(const uint32_t instruction) const {
        bool match=true;
        bool verified=false;
        for (const auto &bit_pattern: bit_ranges) {
            if (bit_pattern.type!=BitClass::Constant)
                continue;
            if (!bit_pattern.Compare(instruction))
                match=false;
            verified=true;
        }
        return verified&&match;
    }
    std::inplace_vector<BitsRange, 6> bit_ranges;
};
std::unordered_map<Ir::IrType, std::string> unloaded_map_table={
    {Ir::IrType::SupervisorCall, "C(0x6A0, 31,21);I16(, 20, 5);C(1, 4, 0)"},
    {Ir::IrType::BranchPcRelative, "C(0x5, 31,26);I26(, 25, 0)"}
};
std::unordered_map<Ir::IrType, OpcodeLayout> map_table;

void FetchTable() {
    for (const auto &[type, fmt_string]: unloaded_map_table) {
        auto map_of_bits = [&fmt_string] -> std::vector<BitsRange> {
            std::vector<BitsRange> result;
            for (const auto &state_value: fmt_string|std::ranges::views::split(';')) {
                const std::string_view statement{state_value};
                auto type_class=[](const auto &class_) {
                    if (class_.front() == 'C')
                        return BitClass::Constant;
                    if (class_ == "I16")
                        return BitClass::Immediate16;
                    if (class_ == "I26")
                        return BitClass::Immediate26;
                    std::unreachable();
                }(statement.substr(0, statement.find('(')));
                auto values=statement.substr(statement.find('('), statement.find(')'));
                values.remove_prefix(1);
                values.remove_suffix(1);
                std::inplace_vector<uint32_t, 3> values_list;
                for (const auto &value_digits: values|std::ranges::views::split(',')) {
                    const std::string_view digits{value_digits};
                    values_list.push_back(strtoul(digits.begin(), nullptr, 0));

                }
                if (values_list.size()!=3) {

                }
                result.emplace_back(type_class, values_list[0], values_list[1], values_list[2]);
            }
            return result;
        }();
        map_table.insert_or_assign(type, map_of_bits);
    }
}

void FetchIr(Ir::Ir &ir_output, const uint32_t instruction) {
    if (map_table.empty()) {
        FetchTable();
    }
    for (const auto &[ir_type, layout]: map_table) {
        if (!layout.IsMatch(instruction)) {
            continue;
        }
        ir_output.type=ir_type;
        Ir::IrValue value=[&layout, ir_type, instruction] -> uint64_t {
            if (ir_type==Ir::IrType::BranchPcRelative) {
                return layout.GetImmediate<26>(instruction);
            }
            return layout.GetImmediate<16>(instruction);
        }();

        ir_output.ir_values_ist.emplace_back(Ir::IrValueType::Integer, value);
        break;
    }

}
}
