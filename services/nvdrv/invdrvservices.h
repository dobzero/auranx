#pragma once

#include <expected>

#include "../service.h"
#include "fs/types.h"
#include "kernel/types.h"
namespace Auranx::Services::Nvdrv {
enum class NvError {
    Success,
    NotImplemented,
    NotSupported
};
class IoctlDevice {
public:
    explicit IoctlDevice(Kernel::Process::KProcess * pcurr) : dev_process(pcurr) {}
    virtual ~IoctlDevice() = default;
    void virtual Ioctl()=0;

    Kernel::Process::KProcess *dev_process;
};
class NvHostCtrl final : public IoctlDevice {
public:
    explicit NvHostCtrl(Kernel::Process::KProcess * pcurr) : IoctlDevice(pcurr) {}
    void Ioctl() override {

    }
};
class NvMap final : public IoctlDevice {
public:
    explicit NvMap(Kernel::Process::KProcess * pcurr) : IoctlDevice(pcurr) {}
    void Ioctl() override {

    }
};

class Nvdrv final : public Service {
public:
    explicit Nvdrv(std::uint64_t value);

    std::expected<int32_t, NvError> Open(const Fs::Path &path);
    NvError Close(int32_t fd);
    void SubmitServiceCommand() override;

    std::unordered_map<int32_t, std::unique_ptr<IoctlDevice>> ioctl_devices;
};
}
