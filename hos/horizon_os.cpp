#include <ranges>
#include <thread>
#include "horizon_os.h"
#include "logger.h"

namespace Auranx::Hos {
Horizon::Horizon(Fs::HomeDirs &dirs) : aura_dirs(dirs), kernel(std::make_shared<Kernel::Kernel>()) {
    Kernel::SetKernel(kernel);
    process_manager.kernel= kernel;

    SetLoaderFilter(Loaders::LoaderType::Nro, true);
    SetLoaderFilter(Loaders::LoaderType::Elf, true);
    SetLoaderFilter(Loaders::LoaderType::Nsp, true);

    RegisterService(ConstValue<uint64_t>("pm:"));
}

Horizon::~Horizon() {
    using namespace std::chrono_literals;
    if (process_manager.HasARunningProcess())
        process_manager.KillAll();
    while (process_manager.CountOfRunningProcesses(true)) {
        std::this_thread::sleep_for(1ms);
    }
}

void Horizon::RegisterService(const uint64_t value) {
    const auto service=services_storage.GetServiceHandle(value);
    auto &ports_list= this->kernel->port_list;
    for (const auto &alive_service: ports_list.list | std::views::keys) {
        if (alive_service==service)
            return;
    }
    auto * port=kernel->object_allocator.Allocate<Kernel::Hipc::KPort>(&*kernel, service);
    auto *k_process=kernel->CreateProcess(service);
    k_process->name_or_service = service->ServiceName();
    k_process->is_system=true;

    ports_list.list.emplace_back(service, port);

}

void Horizon::SetLoaderFilter(const Loaders::LoaderType type, const bool enable) {
    if (const auto rm_type=std::ranges::find(loader_filter_types, type); rm_type!=loader_filter_types.end())
        loader_filter_types.erase(rm_type);
    if (!enable)
        return;
    loader_filter_types.push_back(type);
    Info()("filter number {} enabled", std::to_underlying(type));
}

void Horizon::NullifyFilters() {
    loader_filter_types.clear();
}


void Horizon::Start() {
    Info()("starting hos emulation");
    if (loader_current) {
        if (!system_multi_cores)
            system_multi_cores.emplace(&*kernel, false);
    } else {
        return;
    }
    auto * process=kernel->GetCurrentProcess();
    if (!process)
        return;
    process->Start();

    system_multi_cores->Run();
}

void Horizon::Stop() {
    Info()("stopping hos emulation");

    if (auto * process=kernel->GetCurrentProcess(); process)
        process->Kill();
    if (system_multi_cores)
        system_multi_cores->Stop();
}
}
