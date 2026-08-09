#include "kport.h"
namespace Auranx::Kernel::Hipc {
KPort::KPort(Kernel *kernel, const std::shared_ptr<Services::Service> &service_port) : KAutoObject(AutoType::KPort, kernel), service(service_port),
    serverside({.parent = this}),
    clientside( {.parent = this}) {

}
}