#include "monitors/crash_monitor.h"

#include <regex>
#include <sstream>

#include <fmt/format.h>

#include "monitors/windbg_integration.h"

namespace browserfuzz {

namespace {

constexpr DWORD kAccessViolation = 0xC0000005;
constexpr DWORD kHeapCorruption = 0xC0000374;
constexpr DWORD kStackBufferOverrun = 0xC0000409;
constexpr DWORD kStackOverflow = 0xC00000FD;
constexpr DWORD kOutOfMemory = 0xC0000017;

}  // namespace

CrashMonitor::CrashMonitor()
    : windbg_(std::make_unique<WinDbgIntegration>()) {}

CrashMonitor::~CrashMonitor() = default;

bool CrashMonitor::is_crash_exit_code(DWORD code) const {
    if (code == 0 || code == 1) {
        return false;
    }
    return code >= 0x80000000 || code == kAccessViolation ||
           code == kHeapCorruption || code == kStackBufferOverrun ||
           code == kStackOverflow;
}

std::string CrashMonitor::parse_exception_type(
    const std::string& stderr_output) const {
    static const std::vector<std::pair<std::string, std::string>> patterns = {
        {"heap-use-after-free", "use-after-free"},
        {"heap-buffer-overflow", "heap-buffer-overflow"},
        {"stack-buffer-overflow", "stack-buffer-overflow"},
        {"global-buffer-overflow", "global-buffer-overflow"},
        {"double-free", "double-free"},
        {"type confusion", "type-confusion"},
        {"CHECK failed", "assertion-failure"},
        {"Assertion failure", "assertion-failure"},
        {"MOZ_CRASH", "assertion-failure"},
        {"Received signal 11", "access-violation"},
    };

    for (const auto& [needle, type] : patterns) {
        if (stderr_output.find(needle) != std::string::npos) {
            return type;
        }
    }
    return "unknown";
}

ExploitabilityRating CrashMonitor::calculate_exploitability(
    const CrashInfo& crash) const {
    if (crash.exception_type.find("use-after-free") != std::string::npos ||
        crash.exception_type.find("heap-buffer-overflow") != std::string::npos ||
        crash.exception_type.find("type-confusion") != std::string::npos) {
        return ExploitabilityRating::EXPLOITABLE;
    }
    if (crash.exception_type.find("integer-overflow") != std::string::npos ||
        crash.exception_type.find("out-of-bounds") != std::string::npos) {
        return ExploitabilityRating::PROBABLY_EXPLOITABLE;
    }
    if (crash.exception_type.find("assertion") != std::string::npos ||
        crash.exception_type.find("null") != std::string::npos) {
        return ExploitabilityRating::PROBABLY_NOT_EXPLOITABLE;
    }
    if (crash.exit_code == kAccessViolation) {
        return ExploitabilityRating::PROBABLY_EXPLOITABLE;
    }
    return ExploitabilityRating::UNKNOWN;
}

std::vector<std::string> CrashMonitor::extract_stack_trace(
    const std::string& stderr_output) const {
    std::vector<std::string> frames;
    std::istringstream stream(stderr_output);
    std::string line;
    while (std::getline(stream, line)) {
        if (line.find("!") != std::string::npos ||
            line.find("#") != std::string::npos) {
            frames.push_back(line);
        }
    }
    return frames;
}

CrashInfo CrashMonitor::analyze_crash(const ExecutionResult& result) {
    CrashInfo crash;
    crash.exit_code = result.exit_code;
    crash.stderr_excerpt = result.stderr_output.substr(0, 4096);
    crash.exception_type = parse_exception_type(result.stderr_output);
    crash.stack_trace = extract_stack_trace(result.stderr_output);
    crash.crash_address = fmt::format("0x{:08X}", result.exit_code);
    crash.exploitability = calculate_exploitability(crash);
    return crash;
}

}  // namespace browserfuzz
