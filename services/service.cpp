
#include "nvdrv/invdrvservices.h"
#include "service.h"

#include "logger.h"
#include "types.h"
#include "pm/pm.h"
namespace Auranx::Services {
template<typename T> requires std::derived_from<T, Service>
void CreateService(ServicesContainer &container, const std::string_view &value) {
    const auto service=ConstValue<uint64_t>(value);
    container.emplace(service, std::make_shared<T>(service));
    Success()("service {} created successfully", value);
}

void Service::RunServiceLoop(const Kernel::Process::KProcess *kp) {
    kp ? loop_count++ : 0;
}

std::shared_ptr<Service> ServiceStorage::GetServiceHandle(const uint64_t value) {
    if (opened_services.empty()) {
        CreateService<Pm::Pm>(opened_services, "pm:");
        CreateService<Nvdrv::Nvdrv>(opened_services, "nvdrv:");
    }
    if (opened_services.contains(value)) {
        return opened_services[value];
    }
    return nullptr;
}
}
