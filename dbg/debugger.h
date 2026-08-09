#pragma once
#include <unordered_map>
#include <elf.h>
#include <span>


#include "fs/types.h"
namespace Auranx::Dbg {
class Debugger {
public:
    void RegisterBinarySha1(const Fs::Path &path, const std::span<uint8_t> &digest);


    void ApplySymbols(const std::vector<const Elf64_Sym *> &debug_symbols, std::string &&str_symbols);
    uint64_t program_base_addr{};
private:
    std::unordered_map<std::string, std::array<uint8_t, 20>> binary_sha1;

    enum class SymbolType {
        None, Function, Object
    };
    struct DebugSymbol {
        SymbolType type;
        std::string_view symbol_name;
    };
    std::unordered_map<uint64_t, DebugSymbol> dbg_sym_values;

    enum class TargetSymbol {
        None,
        EntryPoint,
        C_memcpy
    };
    std::unordered_map<TargetSymbol, std::pair<uint64_t, const DebugSymbol*>> target_symbols;

    std::string table_of_strings;
};

std::shared_ptr<Debugger> GetDebugger();
}