#include <thread>
#include <linux/landlock.h>
#include <sys/syscall.h>
#include <sys/prctl.h>
#include <sys/file.h>
#include <unistd.h>
#include <fcntl.h>

#include "application.h"
namespace Auranx {
void Application::Sandbox() {
    landlock_ruleset_attr attr = {
        .handled_access_fs = LANDLOCK_ACCESS_FS_EXECUTE,
    };
    const auto ruleset_fd = static_cast<int32_t>(syscall(__NR_landlock_create_ruleset, &attr, sizeof(attr), 0));
    prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0);
    if (syscall(__NR_landlock_restrict_self, ruleset_fd, 0)) {
        sandboxed=true;
    }
    close(ruleset_fd);
}

struct format_text {
    template <typename ... Args>
    explicit format_text(const std::format_string<Args...> &fmt, Args && ... args) : result(std::format(fmt, std::forward<Args>(args)...)) {
    }
    void WriteTo(const int32_t fd) const {
        if (write(fd, result.c_str(), result.size()) == -1){}
    }
    std::string result;
};

Application::Application() : pure_dbg(Dbg::GetDebugger()), stdout_logger(GetLogger()) {
    if (!getuid()) {
    }
    start_time = std::chrono::system_clock::now();
    lock=open("/tmp/auranx.lock", O_RDWR | O_CREAT, 0666);
    int32_t result=0;
    do {
        result=flock(lock, LOCK_EX | LOCK_NB);
        if (result!=0)
            std::this_thread::sleep_for(std::chrono::seconds(2));
    } while (result < 0);

    const format_text pid_str{"{}", getpid()};
    pid_str.WriteTo(lock);
}

Application::~Application() {
    if (ftruncate(lock, 0) == -1) {

    }
    close(lock);
}
}
