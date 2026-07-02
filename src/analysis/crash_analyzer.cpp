#include "analysis/crash_analyzer.h"

#include <regex>
#include <unordered_map>

namespace browserfuzz {

CrashAnalyzer::CrashAnalyzer()
    : deduplicator_(std::make_unique<Deduplicator>()) {}

std::string CrashAnalyzer::classify_crash_type(const CrashInfo& crash) const {
    if (!crash.exception_type.empty() && crash.exception_type != "unknown") {
        return crash.exception_type;
    }

    static const std::vector<std::pair<std::regex, std::string>> patterns = {
        {std::regex("heap.*after.*free", std::regex::icase), "use-after-free"},
        {std::regex("heap.*overflow", std::regex::icase), "heap-buffer-overflow"},
        {std::regex("stack.*overflow", std::regex::icase), "stack-overflow"},
        {std::regex("null.*dereference", std::regex::icase),
         "null-pointer-dereference"},
        {std::regex("type.*confusion", std::regex::icase), "type-confusion"},
        {std::regex("integer.*overflow", std::regex::icase), "integer-overflow"},
        {std::regex("out.*of.*bounds", std::regex::icase), "out-of-bounds-access"},
        {std::regex("double.*free", std::regex::icase), "double-free"},
        {std::regex("invalid.*free", std::regex::icase), "invalid-free"},
        {std::regex("uninitialized", std::regex::icase), "use-of-uninitialized"},
    };

    const std::string haystack = crash.stderr_excerpt;
    for (const auto& [pattern, type] : patterns) {
        if (std::regex_search(haystack, pattern)) {
            return type;
        }
    }
    return "unknown-crash";
}

ExploitabilityRating CrashAnalyzer::rate_exploitability(
    const CrashInfo& crash) const {
    if (crash.exploitability != ExploitabilityRating::UNKNOWN) {
        return crash.exploitability;
    }

    const auto type = classify_crash_type(crash);
    if (type == "use-after-free" || type == "type-confusion" ||
        type == "heap-buffer-overflow") {
        return ExploitabilityRating::EXPLOITABLE;
    }
    if (type == "integer-overflow" || type == "out-of-bounds-access") {
        return ExploitabilityRating::PROBABLY_EXPLOITABLE;
    }
    if (type == "null-pointer-dereference" || type == "assertion-failure" ||
        type == "stack-overflow") {
        return ExploitabilityRating::PROBABLY_NOT_EXPLOITABLE;
    }
    return ExploitabilityRating::UNKNOWN;
}

std::vector<std::string> CrashAnalyzer::map_to_cwe(
    const std::string& crash_type) const {
    static const std::unordered_map<std::string, std::vector<std::string>> mapping =
        {
            {"use-after-free", {"CWE-416"}},
            {"heap-buffer-overflow", {"CWE-122"}},
            {"stack-buffer-overflow", {"CWE-121"}},
            {"stack-overflow", {"CWE-674"}},
            {"null-pointer-dereference", {"CWE-476"}},
            {"type-confusion", {"CWE-843"}},
            {"integer-overflow", {"CWE-190"}},
            {"out-of-bounds-access", {"CWE-787"}},
            {"double-free", {"CWE-415"}},
            {"invalid-free", {"CWE-590"}},
            {"use-of-uninitialized", {"CWE-457"}},
        };

    const auto it = mapping.find(crash_type);
    return it != mapping.end() ? it->second : std::vector<std::string>{"CWE-Unknown"};
}

std::string CrashAnalyzer::determine_severity(
    const std::string& crash_type, ExploitabilityRating rating) const {
    if (rating == ExploitabilityRating::EXPLOITABLE ||
        crash_type == "use-after-free" || crash_type == "type-confusion") {
        return "CRITICAL";
    }
    if (rating == ExploitabilityRating::PROBABLY_EXPLOITABLE) {
        return "HIGH";
    }
    if (rating == ExploitabilityRating::PROBABLY_NOT_EXPLOITABLE) {
        return "LOW";
    }
    return "MEDIUM";
}

AnalysisResult CrashAnalyzer::analyze(const CrashInfo& crash,
                                      const std::string& /*testcase*/) {
    AnalysisResult result;
    result.crash_type = classify_crash_type(crash);
    result.exploitability = rate_exploitability(crash);
    result.severity = determine_severity(result.crash_type, result.exploitability);
    result.cwe_ids = map_to_cwe(result.crash_type);
    result.recommended_action = "Submit to vendor with minimized POC";
    result.is_duplicate = deduplicator_->is_duplicate(crash);
    if (result.is_duplicate) {
        result.duplicate_of = deduplicator_->get_duplicate_id(crash);
    }
    return result;
}

}  // namespace browserfuzz
