#include "pm.h"
#include "types.h"
Auranx::Services::Pm::Pm::Pm(const uint64_t value) : Service(value, "Process Manager services") {
    for (const auto pm_services : {"bm", "info", "shell"})
        services_cat.push_back(ConstValue<uint64_t>(pm_services));
}

void Auranx::Services::Pm::Pm::SubmitServiceCommand() {

}
