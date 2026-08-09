#include <fs/osfs/os_directory.h>
#include <fs/osfs/os_file.h>
#include "loader.h"
#include "types.h"
#include "hos/horizon_os.h"

namespace Auranx::Loaders {
Fs::FileType GetTypeByData(const std::span<uint8_t> &data) {
    if (const SpanReader reader(data); reader.Read<uint32_t>(0x10) == ConstValue<uint32_t>("NRO0")) {
        if (reader.Read<uint32_t>(0x18))
            return Fs::FileType::Nro;
    } else if (reader.Read<uint32_t>() == ConstValue<uint32_t>("PFS0")) {
        return Fs::FileType::Nsp;
    }

    return {};
}

std::vector<std::shared_ptr<Loader>> GetLoaders(const Fs::Path &target_path, const Hos::Horizon &system) {
    std::vector<std::shared_ptr<Loader>> loaders;
    auto GetLoaderByType = [&](const Fs::Path &path) -> std::shared_ptr<Loader> {
        auto [is_loader, type] = Fs::GetFileType(path);
        if (is_loader != Fs::FileCategory::Homebrew)
            return nullptr;
        switch (type) {
            case Fs::FileType::Elf:
                return std::make_shared<Elf_Loader>(std::make_shared<Fs::Osfs::OsDirectory>(path));
            case Fs::FileType::Nro:
                return std::make_shared<Nro_Loader>(std::make_shared<Fs::Osfs::OsFile>(path));
            case Fs::FileType::Nsp:
                return std::make_shared<Nsp_Loader>(std::make_shared<Fs::Osfs::OsFile>(path), system.aura_dirs.tik_dir, system.keys_set);
            default:
                return nullptr;
        }
    };
    auto GetEntryLoader = [&](const auto &path) {
        if (auto result=GetLoaderByType(path))
            if (!result->Failed())
                loaders.emplace_back(result);
    };
    if (is_directory(target_path) && Fs::IsElfDir(target_path)) {
        GetEntryLoader(target_path);
    } else if (is_directory(target_path)) {
        for (const Fs::Osfs::OsDirectory dir_view(target_path);
                const auto &each_file: dir_view.ListFiles(1, false)) {
            GetEntryLoader(each_file);
        }
    } else if (auto result=GetLoaderByType(target_path); !result->Failed()) {
        loaders.emplace_back(result);
    }
    return loaders;
}

std::vector<std::shared_ptr<Loader>> GetLoaders(const Fs::PathList &paths_list, const Hos::Horizon &system) {
    std::vector<std::shared_ptr<Loader>> loaders;

    for (const auto &path : paths_list.paths) {
        const auto &loaders_opened=GetLoaders(path, system);
        if (!loaders_opened.empty())
            std::ranges::move(loaders_opened, std::back_inserter(loaders));
    }
    return loaders;
}


uint32_t operator|(Kernel::Process::MemoryPermission lhs, Kernel::Process::MemoryPermission rhs) {
    return static_cast<uint32_t>(lhs) | static_cast<uint32_t>(rhs);
}


void Copy(uint8_t * dest, const uint8_t * src, const size_t size) {
    uint64_t i=0;
    for (; size-i && (size-i%128); i+=128) {
        memcpy(dest+i, src+i, 128);
    }
    while (i<size) {
        *(dest+i)=*(src+i);
        i++;
    }
}

void Loader::LoadExecutable(Kernel::Process::KProcess * into, std::vector<SectionVector> & sections, const uint64_t bss_size) const {
    if (Failed())
        return;

    std::vector<std::pair<uint64_t, uint64_t>> process_code_addr;
    uint64_t last_align_size=0;
    for (const auto &[section_id, section_]:
            sections|std::views::reverse|std::views::enumerate) {

        const auto &[section_align, section_content]=section_;
        auto *next_addr_area=reinterpret_cast<void *>(section_align);
        if (section_align > last_align_size) {

        }

        const auto align_size=((section_content.size()+(section_id>=2?bss_size:0))+4095)&~4095;
        auto *result=into->MapMemory(next_addr_area, next_addr_area, align_size);
        Copy(static_cast<uint8_t*>(result), section_content.data(), section_content.size());

        into->SetMemoryPermission(next_addr_area, align_size, [&] {
            using namespace Kernel::Process;
            switch (section_id) {
                case 0:
                    return MemoryPermission::Execute|MemoryPermission::Read;
                case 1:
                    return std::to_underlying(MemoryPermission::Read);
                default:
                    return MemoryPermission::Read|MemoryPermission::Write;
            }
        }());
        last_align_size=align_size;
        process_code_addr.emplace_back(reinterpret_cast<uint64_t>(section_align), align_size);
    }
}


}
