#pragma once
#include <inplace_vector>
#include <source_location>
#include <cstring>
#include <format>
#include <memory>
#include <mutex>

#include <fs/osfs/os_file.h>
enum class LogLevel {
    Success, Info, Warning, Error
};

namespace Auranx {
class Logger {
public:
    virtual ~Logger() = default;

    virtual void Write(LogLevel level, const std::span<const char> &logmsg)=0;
    std::mutex log_mutex;
    bool buffering=true;
};

struct LogFormatBuilder {
    explicit LogFormatBuilder(const LogLevel level, const std::shared_ptr<Logger> &logger, const std::source_location &source) : logger_impl(logger), loc(source), type(level) {}
    template<typename ...Args>
    void operator()(const std::format_string<Args...> &format, Args &&...args) {

        auto back_buffer = std::back_inserter(fmt_buffer);
        std::format_to(back_buffer, "{}:{} - ", std::strrchr(loc.file_name(), '/') + 1, loc.line());
        std::format_to(back_buffer, format, std::forward<Args>(args)...);
        fmt_buffer.push_back('\n');

        if (logger_impl)
            logger_impl->Write(type, fmt_buffer);
    }

    std::shared_ptr<Logger> logger_impl;
    std::source_location loc;
    LogLevel type;
    std::inplace_vector<char, 1024> fmt_buffer;
};

class BufferedLogger final : public Logger {
public:
    explicit BufferedLogger(const std::shared_ptr<Fs::Osfs::OsFile> &file);
    ~BufferedLogger() override;

    void Write(LogLevel level, const std::span<const char> &logmsg) override;
    void Clear();
    void Flush();
private:
    std::shared_ptr<Fs::Osfs::OsFile> logfile;
    std::vector<char> log_lines;

};

std::shared_ptr<BufferedLogger> GetLogger();

inline auto Success(const std::shared_ptr<Logger> &logger = GetLogger(), const std::source_location &source=std::source_location::current()) {
    return LogFormatBuilder(LogLevel::Success, logger, source);
}
inline auto Info(const std::shared_ptr<Logger> &logger = GetLogger(), const std::source_location &source=std::source_location::current()) {
    return LogFormatBuilder(LogLevel::Info, logger, source);
}
inline auto Warning(const std::shared_ptr<Logger> &logger = GetLogger(), const std::source_location &source=std::source_location::current()) {
    return LogFormatBuilder(LogLevel::Warning, logger, source);
}

}
