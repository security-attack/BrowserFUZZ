#include "common/types.h"

#include <algorithm>
#include <stdexcept>
#include <unordered_map>

namespace browserfuzz {

namespace {

const std::unordered_map<BrowserType, std::string> kBrowserNames = {
    {BrowserType::Chrome, "chrome"},
    {BrowserType::Edge, "edge"},
    {BrowserType::Firefox, "firefox"},
};

}  // namespace

std::string browser_type_to_string(BrowserType type) {
    const auto it = kBrowserNames.find(type);
    return it != kBrowserNames.end() ? it->second : "unknown";
}

BrowserType browser_type_from_string(const std::string& name) {
    std::string lower = name;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    for (const auto& [type, label] : kBrowserNames) {
        if (label == lower) {
            return type;
        }
    }
    throw std::invalid_argument("Unknown browser type: " + name);
}

std::string exploitability_to_string(ExploitabilityRating rating) {
    switch (rating) {
        case ExploitabilityRating::EXPLOITABLE:
            return "EXPLOITABLE";
        case ExploitabilityRating::PROBABLY_EXPLOITABLE:
            return "PROBABLY_EXPLOITABLE";
        case ExploitabilityRating::PROBABLY_NOT_EXPLOITABLE:
            return "PROBABLY_NOT_EXPLOITABLE";
        case ExploitabilityRating::UNKNOWN:
        default:
            return "UNKNOWN";
    }
}

std::string execution_status_to_string(ExecutionStatus status) {
    switch (status) {
        case ExecutionStatus::NO_CRASH:
            return "NO_CRASH";
        case ExecutionStatus::CRASH:
            return "CRASH";
        case ExecutionStatus::HANG:
            return "HANG";
        case ExecutionStatus::OOM:
            return "OOM";
        case ExecutionStatus::TIMEOUT:
            return "TIMEOUT";
        default:
            return "UNKNOWN";
    }
}

}  // namespace browserfuzz
