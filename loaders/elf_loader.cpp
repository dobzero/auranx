// ReSharper disable CppRedundantParentheses
#include "dbg/debugger.h"
#include "loader.h"
#include "types.h"

#include <fs/osfs/os_file.h>
Auranx::Loaders::Elf_Loader::Elf_Loader(const std::shared_ptr<Fs::Directory> &elf_dir) : Loader(LoaderType::Elf) {
    const auto &files= elf_dir->ListFiles(1, true);

    std::unordered_map<std::string, std::shared_ptr<Fs::FsBase>> elf_content_fs;
    for (const auto &extensions : {".elf", ".nacp", ".jpg", "romfs"})
        elf_content_fs[extensions]={};

    for (const auto &elf_files:files) {
        auto elf_target{elf_files.filename()};
        if (elf_target.has_extension())
            elf_target=elf_target.extension();

        if (const auto content_it = elf_content_fs.find(elf_target); content_it != elf_content_fs.end()) {
            if (!is_directory(elf_files))
                content_it->second = std::dynamic_pointer_cast<Fs::Osfs::OsFile>(elf_dir->OpenFile(elf_files.filename(), Fs::FileOpenMode::ReadOnly));
            else content_it->second={};
        }
    }

    std::unordered_map<NroSectionType, std::pair<uint64_t, std::vector<uint8_t>>> nro_elf_sections;
    uint64_t bss_size={};

    const auto &elf_file = std::dynamic_pointer_cast<Fs::Osfs::OsFile>(elf_content_fs[".elf"]);
    const auto *elf_hdr = static_cast<Elf64_Ehdr *>(elf_file->MapFile());
    const auto *elf_bin = reinterpret_cast<const uint8_t *>(elf_hdr);

    if (memcmp(elf_hdr->e_ident, "\177ELF", 4) != 0)
        return;
    if (elf_hdr->e_machine != EM_AARCH64)
        return;
    if (const Elf64_Off ph_end = elf_hdr->e_phoff + elf_hdr->e_phnum * sizeof(Elf64_Phdr);
            ph_end < elf_hdr->e_phoff || ph_end > elf_file->GetSize())
        return;
    auto * phdrs_list= reinterpret_cast<const Elf64_Phdr *>(&elf_bin[elf_hdr->e_phoff]);

    size_t j = 0;
    for (size_t i=0; i<4; i++) {
        const auto * elf_phdr = [&]-> const Elf64_Phdr* {
            while (j < elf_hdr->e_phnum) {
                const auto * cur = &phdrs_list[j];
                if (i < 2 || (i==2 && cur->p_type != PT_LOAD)) j++;
                if (cur->p_type == PT_LOAD || i == 3) {
                    return cur;
                }
            }
            return nullptr;
        }();
        if (!elf_phdr)
            continue;
        if (i == 3) {
            if (const auto tmp_size = (elf_phdr->p_filesz + 0xFFF) & ~0xFFF; elf_phdr->p_memsz > tmp_size)
                bss_size = ((elf_phdr->p_memsz - tmp_size) + 0xFFF) & ~0xFFF;
            else bss_size=0;
            continue;
        }
        const auto file_offset = elf_phdr->p_offset;
        const auto file_size =(elf_phdr->p_filesz + 0xFFF) & ~0xFF;

        std::vector<uint8_t> content(file_size);
        memcpy(content.data(), elf_bin + file_offset, file_size);
        nro_elf_sections.emplace(static_cast<NroSectionType>(i), std::make_pair(elf_phdr->p_vaddr, std::move(content)));
    }

    std::vector<const Elf64_Sym *> debug_symbols;
    std::optional<std::string> str_symbols;
    size_t cur_sect_hdr_ofs = elf_hdr->e_shoff;
    std::array<uint8_t, 0x20> build_id{};
    for (int32_t i = 0; i < elf_hdr->e_shnum; i++) {
        if (const auto *cur_shdr = reinterpret_cast<const Elf64_Shdr *>(elf_bin + cur_sect_hdr_ofs); cur_shdr->sh_type == SHT_NOTE) {
            const auto *note_hdr = reinterpret_cast<const Elf64_Nhdr *>(elf_bin + cur_shdr->sh_offset);
            if (const auto *note_name = reinterpret_cast<const uint8_t*>(note_hdr) + sizeof(Elf64_Nhdr);
                note_hdr->n_type == NT_GNU_BUILD_ID && note_hdr->n_namesz == 4 && memcmp(note_name, "GNU\00", 4) == 0) {
                size_t build_id_size = note_hdr->n_descsz;
                if (build_id_size > 0x20) {
                    build_id_size = 0x20;
                }
                memcpy(build_id.data(), note_name + note_hdr->n_namesz, build_id_size);
            }
        } else if (cur_shdr->sh_type == SHT_STRTAB) {
            if ([&] {
                if (!str_symbols)
                    return true;
                return str_symbols->size() < cur_shdr->sh_size;
            }()) {
                str_symbols.emplace(reinterpret_cast<const char *>(elf_bin + cur_shdr->sh_offset), reinterpret_cast<const char *>(elf_bin + cur_shdr->sh_offset + cur_shdr->sh_size));
            }
        } else if (cur_shdr->sh_type == SHT_SYMTAB) {
            auto const * symbols = reinterpret_cast<const Elf64_Sym*>(elf_bin + cur_shdr->sh_offset);
            const auto sym_list=std::span(symbols, cur_shdr->sh_size / cur_shdr->sh_entsize);
            debug_symbols.reserve(sym_list.size());
            for (const auto &symbol_addr : sym_list) {
                debug_symbols.emplace_back(&symbol_addr);
            }
        }
        cur_sect_hdr_ofs += elf_hdr->e_shentsize;
    }

    if (!debug_symbols.empty()) {
        const auto &dbg{Dbg::GetDebugger()};
        dbg->program_base_addr = elf_hdr->e_entry;
        dbg->ApplySymbols(debug_symbols, std::move(str_symbols.value()));
    }
    nro_loader = std::make_unique<Nro_Loader>(std::move(nro_elf_sections), bss_size);


    elf_file->UnmapFile(const_cast<uint8_t *>(elf_bin));
}

void Auranx::Loaders::Elf_Loader::GetContent() {

}

void Auranx::Loaders::Elf_Loader::Load(Kernel::Process::KProcess *into) {
    nro_loader->Load(into);
}
