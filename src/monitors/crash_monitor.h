#pragma once

#include <memory>
#include <regex>
#include <string>

#include "common/types.h"
#include "runners/browser_runner.h"

namespace browserfuzz {

class WinDbgIntegration;

class CrashMonitor {
public:
    CrashMonitor();
    ~CrashMonitor();

    CrashInfo analyze_crash(const ExecutionResult& result);

private:
    bool is_crash_exit_code(DWORD code) const;
    std::string parse_exception_type(const std::string& stderr_output) const;
    ExploitabilityRating calculate_exploitability(const CrashInfo& crash) const;
    std::vector<std::string> extract_stack_trace(const std::string& stderr_output) const;

    std::unique_ptr<WinDbgIntegration> windbg_;
};

}  // namespace browserfuzz
