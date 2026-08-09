#include "invdrvservices.h"
namespace Auranx::Services::Nvdrv {
Nvdrv::Nvdrv(const std::uint64_t value) : Service(value, "NV services") {

}

std::expected<int32_t, NvError> Nvdrv::Open(const Fs::Path &path) {
    const auto &kernel = Kernel::GetKernel();
    auto * current_process = kernel->GetCurrentProcess();

    auto ioctl_dev = [&]() -> std::unique_ptr<IoctlDevice> {
        if (path == "/dev/nvhost-ctrl")
            return std::make_unique<NvHostCtrl>(current_process);
        if (path == "/dev/nvmap")
            return std::make_unique<NvMap>(current_process);

        return nullptr;
    }();
    if (!ioctl_dev)
        return std::unexpected(NvError::NotImplemented);
    auto attached_fd=current_process->files_table.AllocateFd(path);
    ioctl_devices.emplace(attached_fd, std::move(ioctl_dev));
    return attached_fd;
}

NvError Nvdrv::Close(const int32_t fd) {
    if (!ioctl_devices.contains(fd)) {
        return NvError::NotSupported;
    }
    auto * process = ioctl_devices[fd]->dev_process;
    process->files_table.DeallocateFd(fd);
    ioctl_devices.erase(fd);
    return NvError::Success;
}

void Nvdrv::SubmitServiceCommand() {
}
}
