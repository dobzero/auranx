#pragma once
#include <unordered_map>
#include <memory>
#include <vector>

#include <fs/types.h>
#include <fs/submission_package.h>

#include "kernel/process/kprocess.h"
namespace Auranx::Hos {
class Horizon;
}

namespace Auranx::Loaders {
enum class LoaderType {
    Nro, Nsp, Elf
};
enum class LoaderError {
    Success,
    FileTooSmall
};
using SectionVector=std::pair<uint64_t, std::vector<uint8_t>>;

class Loader {
public:
    virtual ~Loader() = default;


    explicit Loader(const LoaderType type) : type(type) {}
    [[nodiscard]] bool Failed() const {
        return last_error ? *last_error !=LoaderError::Success : false;
    }
    static std::string to_string(LoaderError);
    static bool CheckSupportedExtension(const Fs::Path &path);
    static bool CheckFileType(const std::shared_ptr<Fs::File> &file) { return file != nullptr;}

    virtual void GetContent()=0;
    virtual void Load(Kernel::Process::KProcess * into)=0;
    LoaderType type;

    protected:
    void LoadExecutable(Kernel::Process::KProcess * into, std::vector<SectionVector> &sections, uint64_t bss_size) const;
    std::optional<LoaderError> last_error{};
};
enum class NroSectionType {
    Text, Ro, Data
};
struct NroHeader;

class Nro_Loader final : public Loader {
    public:
    explicit Nro_Loader(const std::shared_ptr<Fs::File> &nro);
    explicit Nro_Loader(std::unordered_map<NroSectionType, SectionVector> &&sections, uint64_t bss);

    static bool CheckFileType(const std::shared_ptr<Fs::File> &file);
    void ReadContent(const NroHeader & header, const std::shared_ptr<Fs::File> &nro);
    void GetContent() override;

    void Load(Kernel::Process::KProcess *into) override;

    std::unordered_map<NroSectionType, SectionVector> sections_content;
    std::shared_ptr<Fs::File> nro_file;
    uint64_t bss_size;


    std::string nro_name;
};
class Nsp_Loader final : public Loader {
    public:
    explicit Nsp_Loader(const std::shared_ptr<Fs::File> &nsp, Fs::Osfs::OsDirectory &tiks_dir, const std::shared_ptr<Crypto::KeysSet> &keys);
    static bool CheckFileType(const std::shared_ptr<Fs::File> &file);
    void GetContent() override;

    void Load(Kernel::Process::KProcess *into) override;

    std::unique_ptr<Fs::SubmissionPackage> fs_sp_loader;
};

class Elf_Loader final : public Loader {
    public:
    explicit Elf_Loader(const std::shared_ptr<Fs::Directory> &elf_dir);
    void GetContent() override;

    void Load(Kernel::Process::KProcess *into) override;

    std::unique_ptr<Nro_Loader> nro_loader;
};

Fs::FileType GetTypeByData(const std::span<uint8_t> &data);
std::vector<std::shared_ptr<Loader>> GetLoaders(const Fs::PathList &paths_list, const Hos::Horizon &system);
}
