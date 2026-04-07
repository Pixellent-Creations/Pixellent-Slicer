#pragma once

#include <string>
#include <memory>

namespace spdlog { class logger; }

namespace pxl {

class Logger {
public:
    static Logger& instance();
    void init(const std::string& log_file = "");

    void info(const std::string& msg);
    void warn(const std::string& msg);
    void error(const std::string& msg);
    void debug(const std::string& msg);

private:
    Logger() = default;
    std::shared_ptr<spdlog::logger> logger_;
};

} // namespace pxl
