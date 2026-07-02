#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace browserfuzz {

enum class BrowserType { Chrome, Edge, Firefox };

enum class ExploitabilityRating {
    EXPLOITABLE,
    PROBABLY_EXPLOITABLE,
    PROBABLY_NOT_EXPLOITABLE,
    UNKNOWN
};

enum class ExecutionStatus {
    NO_CRASH,
    CRASH,
    HANG,
    OOM,
    TIMEOUT
};

struct CrashInfo {
    DWORD exit_code{0};
    std::string exception_type;
    std::string crash_address;
    std::string faulting_instruction;
    std::vector<std::string> stack_trace;
    std::string stderr_excerpt;
    ExploitabilityRating exploitability{ExploitabilityRating::UNKNOWN};
};

struct ExecutionResult {
    ExecutionStatus status{ExecutionStatus::NO_CRASH};
    DWORD exit_code{0};
    std::string stdout_output;
    std::string stderr_output;
    size_t memory_peak_mb{0};
    size_t execution_time_ms{0};
};

struct AnalysisResult {
    std::string crash_type;
    ExploitabilityRating exploitability{ExploitabilityRating::UNKNOWN};
    std::string severity;
    std::vector<std::string> cwe_ids;
    std::string recommended_action;
    bool is_duplicate{false};
    std::string duplicate_of;
};

struct FuzzerStats {
    size_t total_iterations{0};
    size_t crashes_found{0};
    size_t unique_crashes{0};
    size_t duplicate_crashes{0};
    size_t hangs{0};
    size_t timeouts{0};
    size_t ooms{0};
    size_t corpus_size{0};
    double exec_per_sec{0.0};
};

std::string browser_type_to_string(BrowserType type);
BrowserType browser_type_from_string(const std::string& name);
std::string exploitability_to_string(ExploitabilityRating rating);
std::string execution_status_to_string(ExecutionStatus status);

}  // namespace browserfuzz
