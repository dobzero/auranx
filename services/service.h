#pragma once

#include <memory>
#include <utility>
#include <vector>
#include <unordered_map>
namespace Auranx::Kernel::Process {
class KProcess;
}
namespace Auranx::Services {
class Service {
public:
    virtual ~Service() = default;
    explicit Service(const uint64_t value, std::string hosted) : nameval(value), hosted_by(std::move(hosted)) {}

    [[nodiscard]]auto * ServiceName() const {
        return reinterpret_cast<const char *>(&nameval);
    }
    void RunServiceLoop(const Kernel::Process::KProcess *kp);

    virtual void SubmitServiceCommand()=0;
    uint64_t nameval;
protected:
    std::string hosted_by;
    std::vector<uint64_t> services_cat;
    uint64_t loop_count{};
};

using ServicesContainer=std::unordered_map<uint64_t, std::shared_ptr<Service>>;
class ServiceStorage {
    public:
    // https://switchbrew.org/wiki/Services_API#GetServiceHandle
    std::shared_ptr<Service> GetServiceHandle(uint64_t value);
    ServicesContainer opened_services;
};
}
