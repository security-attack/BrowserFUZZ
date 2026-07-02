#pragma once

#include <filesystem>
#include <memory>
#include <string>

#include <spdlog/spdlog.h>

namespace browserfuzz {

class Logger {
public:
    static void init(const std::filesystem::path& log_dir);
    static std::shared_ptr<spdlog::logger>& get();

private:
    static std::shared_ptr<spdlog::logger> logger_;
};

}  // namespace browserfuzz
