#pragma once
#include <cstdint>
#include <list>
#include <memory>

#include "kernel/kauto.h"
namespace Auranx::Services {
class Service;
}
namespace Auranx::Kernel::Hipc {
class KPort;
struct KServerPort {
    std::list<uint32_t> incoming;
    std::list<uint32_t> incoming_light;
    KPort *parent;
};
struct KClientPort {
    uint32_t num_sessions;
    uint32_t max_sessions;
    KPort *parent;
};
class KPort : public KAutoObject {
public:
    explicit KPort(Kernel *kernel, const std::shared_ptr<Services::Service> &service_port);
    std::shared_ptr<Services::Service> service;
private:

    KServerPort serverside;
    KClientPort clientside;
    bool initialized={};
    bool is_light={};
};
}
