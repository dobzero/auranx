#pragma once
#include "logger.h"
#include "dbg/debugger.h"

namespace Auranx {
class Application {
public:
    Application();
    ~Application();
    void Sandbox();

    std::shared_ptr<Dbg::Debugger> pure_dbg;
    std::shared_ptr<Logger> stdout_logger;
    bool sandboxed=false;

private:
    std::chrono::time_point<std::chrono::high_resolution_clock> start_time;
    int32_t lock=0;
};
}
