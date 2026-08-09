#include <iostream>
#include "logger.h"

namespace Auranx {

std::weak_ptr<BufferedLogger> logger;
std::shared_ptr<BufferedLogger> GetLogger() {
    if (logger.expired()) {
        const auto &default_log = std::make_shared<BufferedLogger>(std::make_shared<Fs::Osfs::OsFile>(1, true));
        logger = default_log;
        return default_log;
    }
    return logger.lock();
}

BufferedLogger::BufferedLogger(const std::shared_ptr<Fs::Osfs::OsFile> &file) {
    this->logfile=file;
}

BufferedLogger::~BufferedLogger() {
    Flush();
}

void BufferedLogger::Clear() {
    log_lines.clear();
}

void BufferedLogger::Flush() {
    if (logfile->WriteVector(log_lines)) {
    }
    log_lines.clear();
}

void BufferedLogger::Write(const LogLevel level, const std::span<const char> &logmsg) {
    const auto &type_name = [&] -> std::string {
        switch (level) {
            case LogLevel::Success:
                return "success";
            case LogLevel::Info:
                return "info";
            case LogLevel::Warning:
                return "warning";
            case LogLevel::Error:
                return "error";
        }
        std::unreachable();
    }();

    std::scoped_lock lock(log_mutex);
    if (buffering)
        std::format_to(std::back_inserter(log_lines), "{}: {}", type_name, std::string_view{logmsg.data()});
    else std::print(std::cout, "{}: {}", type_name, std::string_view{logmsg.data()});
}
}
