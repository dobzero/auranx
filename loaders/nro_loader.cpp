#include "loader.h"
#include "logger.h"
#include "types.h"
#include "dbg/debugger.h"

namespace Auranx::Loaders {
std::string Loader::to_string(const LoaderError error) {
    switch (error) {
        case LoaderError::Success:
            return "no error";
        case LoaderError::FileTooSmall:
            return "the file is too small";
        default:
            return {};
    }
}

bool Loader::CheckSupportedExtension(const Fs::Path &path) {
    if (const auto &ext= path.extension(); !ext.empty()) {
        for (const auto supported_extension : {".nro"})
            return ext == supported_extension;
    }
    return false;
}

#pragma pack(push, 1)
struct NroSection {
    uint32_t offset;
    uint32_t size;
    bool operator==(const NroSection &other_section) const {
        return offset==other_section.offset;
    }
};
using NroTypeOffset = NroSection;
struct NroHeader {
    std::array<uint8_t, 0x10> rocrt;
    uint32_t magic;
    uint32_t version;
    uint32_t file_size;
    uint32_t flags;
    NroSection
        text_section,
        ro_section,
        data_section;
    uint32_t bss_size;
    [[maybe_unused]] uint32_t pad0;
    std::array<uint8_t, 0x20> gnunote;
    [[maybe_unused]] std::array<uint8_t, 0x4 + 0x4> pad12;
    [[maybe_unused]] NroTypeOffset
        embedded_type,
        dynstr_type,
        dynsym_type;

};
#pragma pack(pop)
static_assert(sizeof(NroHeader) == 0x80);

Nro_Loader::Nro_Loader(const std::shared_ptr<Fs::File> &nro) : Loader(LoaderType::Nro), nro_file(nro) {
    if (nro->GetSize() < sizeof(NroHeader)) {
        last_error.emplace(LoaderError::FileTooSmall);
        return;
    }
    auto header=nro->ReadType<NroHeader>();
    if (!header.version && !header.flags) {
        if (const std::string_view brew_readonly{reinterpret_cast<const char *>(&header.rocrt[8]), 8}; brew_readonly != "HOMEBREW")
            return;
        header.rocrt.fill(0);
    }
    Dbg::GetDebugger()->RegisterBinarySha1(nro->path.stem(), header.gnunote);

    this->bss_size=header.bss_size;
    const auto filename=nro_file->path.filename();
    this->nro_name=filename.stem();
}

Nro_Loader::Nro_Loader(std::unordered_map<NroSectionType, SectionVector> &&sections, const uint64_t bss) : Loader(LoaderType::Nro),
    sections_content(sections), bss_size(bss) {}

bool Nro_Loader::CheckFileType(const std::shared_ptr<Fs::File> &file) {
    if (const auto header=file->ReadType<NroHeader>();
        header.magic == ConstValue<uint32_t>("NRO0")) {
        if (header.file_size == file->GetSize()) {
            return true;
        }
    }
    return false;
}

void Nro_Loader::ReadContent(const NroHeader & header, const std::shared_ptr<Fs::File> &nro) {
    for (const auto &type_section : {header.text_section, header.ro_section, header.data_section}) {
        NroSectionType type = [&type_section, &header] {
            if (type_section == header.text_section) {
                return NroSectionType::Text;
            }
            if (type_section == header.ro_section) {
                return NroSectionType::Ro;
            }
            return NroSectionType::Data;
        }();

        auto content=nro->ReadVector<uint8_t>(type_section.size, type_section.offset);
        sections_content.emplace(type, std::make_pair(type_section.offset, std::move(content)));
    }
}

auto SectionToType(const NroSectionType type) {
    switch (type) {
        case NroSectionType::Text:
            return "text";
        case NroSectionType::Ro:
            return "ro";
        case NroSectionType::Data:
            return "data";
    }
    std::unreachable();
}

void Nro_Loader::GetContent() {
    if (sections_content.empty())
        ReadContent(nro_file->ReadType<NroHeader>(), nro_file);
    for (const auto &[type, section_pair] : sections_content) {
        Info()("nro {}\tsection {},\toffset {:X},\tsize {:X}", nro_name, SectionToType(type), section_pair.first, section_pair.second.size());
    }
}

void Nro_Loader::Load(Kernel::Process::KProcess *into) {
    GetContent();
    std::vector<SectionVector> _content_to_load;
    for (auto &section_load: sections_content | std::views::values) {
        _content_to_load.emplace_back(std::move(section_load));
    }
    LoadExecutable(into, _content_to_load, bss_size);
}
}
