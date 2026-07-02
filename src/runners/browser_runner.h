#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "common/types.h"

namespace browserfuzz {

struct LaunchConfig {
    BrowserType type{BrowserType::Chrome};
    std::filesystem::path binary_path;
    std::vector<std::string> args;
    size_t timeout_ms{5000};
    size_t memory_limit_mb{2048};
    bool headless{true};
    bool enable_asan{false};
};

class MemoryMonitor;

class BrowserRunner {
public:
    explicit BrowserRunner(LaunchConfig config);
    virtual ~BrowserRunner();

    ExecutionResult execute(const std::string& testcase);
    const LaunchConfig& config() const { return config_; }

private:
    std::filesystem::path create_temp_html(const std::string& content);
    PROCESS_INFORMATION launch_browser(const std::filesystem::path& html_path);
    ExecutionResult monitor_execution(PROCESS_INFORMATION& pi);
    void kill_process_tree(DWORD pid);
    std::vector<std::string> build_command_line(
        const std::filesystem::path& html_path) const;

    LaunchConfig config_;
    std::unique_ptr<MemoryMonitor> mem_monitor_;
    std::filesystem::path temp_dir_;
};

std::unique_ptr<BrowserRunner> create_browser_runner(
    BrowserType type,
    const LaunchConfig& base_config,
    const std::filesystem::path& config_file =
        "data/config/fuzzer_config.json");

}  // namespace browserfuzz
