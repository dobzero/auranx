#include "debugger.h"
namespace Auranx::Dbg {
void Debugger::RegisterBinarySha1(const Fs::Path &path, const std::span<uint8_t> &digest) {
    if (binary_sha1.contains(path)) {
        return;
    }
    auto &result_digest=binary_sha1[path];
    std::ranges::copy(digest, result_digest.begin());
}

void Debugger::ApplySymbols(const std::vector<const Elf64_Sym *> &debug_symbols, std::string &&str_symbols) {
    table_of_strings = std::move(str_symbols);
    dbg_sym_values.reserve(debug_symbols.size());
    for (const auto *elf_symbol : debug_symbols) {
        const auto type = [&] {
            if (ELF64_ST_TYPE(elf_symbol->st_info) == STT_FUNC)
                return SymbolType::Function;
            if (ELF64_ST_TYPE(elf_symbol->st_info) == STT_OBJECT)
                return SymbolType::Object;
            return SymbolType::None;
        }();
        if (type != SymbolType::None)
            dbg_sym_values.insert_or_assign(elf_symbol->st_value, DebugSymbol{type, &table_of_strings[elf_symbol->st_name]});
    }
    for (const auto &[symbol_addr, symbol] : dbg_sym_values) {
        const auto type=[&] {
            if (symbol_addr==program_base_addr)
                return TargetSymbol::EntryPoint;
            if (symbol.symbol_name == "memcpy")
                return TargetSymbol::C_memcpy;
            return TargetSymbol::None;

        }();
        if (type != TargetSymbol::None)
            target_symbols.emplace(type, std::make_pair(symbol_addr, &symbol));

    }
}

std::weak_ptr<Debugger> debugger;
std::shared_ptr<Debugger> GetDebugger() {
    if (debugger.expired()) {
        const auto &dbg = std::make_shared<Debugger>();
        debugger = dbg;
        return dbg;
    }
    auto lock= debugger.lock();
    return lock;
}
}
