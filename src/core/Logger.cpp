#include "Logger.h"
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>

namespace pxl {

Logger& Logger::instance() {
    static Logger logger;
    return logger;
}

void Logger::init(const std::string& log_file) {
    std::vector<spdlog::sink_ptr> sinks;
    sinks.push_back(std::make_shared<spdlog::sinks::stdout_color_sink_mt>());

    if (!log_file.empty()) {
        sinks.push_back(std::make_shared<spdlog::sinks::basic_file_sink_mt>(log_file, true));
    }

    logger_ = std::make_shared<spdlog::logger>("pixellent", sinks.begin(), sinks.end());
    logger_->set_level(spdlog::level::debug);
    logger_->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] %v");
    spdlog::set_default_logger(logger_);
}

void Logger::info(const std::string& msg)  { if (logger_) logger_->info(msg); }
void Logger::warn(const std::string& msg)  { if (logger_) logger_->warn(msg); }
void Logger::error(const std::string& msg) { if (logger_) logger_->error(msg); }
void Logger::debug(const std::string& msg) { if (logger_) logger_->debug(msg); }

} // namespace pxl
