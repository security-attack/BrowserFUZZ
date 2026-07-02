#include "common/logger.h"

#include <filesystem>

#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>

namespace browserfuzz {

std::shared_ptr<spdlog::logger> Logger::logger_;

void Logger::init(const std::filesystem::path& log_dir) {
    std::filesystem::create_directories(log_dir);
    auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
    auto file_sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(
        (log_dir / "browserfuzz.log").string(), true);

    logger_ = std::make_shared<spdlog::logger>(
        "browserfuzz", spdlog::sinks_init_list{console_sink, file_sink});
    logger_->set_level(spdlog::level::info);
    logger_->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] %v");
    spdlog::register_logger(logger_);
}

std::shared_ptr<spdlog::logger>& Logger::get() {
    if (!logger_) {
        init("output/logs");
    }
    return logger_;
}

}  // namespace browserfuzz
