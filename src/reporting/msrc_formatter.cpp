#include "reporting/msrc_formatter.h"

#include <fmt/format.h>

namespace browserfuzz {

std::string format_msrc_report(const ReportGenerator::BugReport& report) {
    std::string cwe_list;
    for (size_t i = 0; i < report.cwe_ids.size(); ++i) {
        cwe_list += report.cwe_ids[i];
        if (i + 1 < report.cwe_ids.size()) {
            cwe_list += ", ";
        }
    }

    std::string stack;
    for (const auto& frame : report.stack_trace) {
        stack += frame + "\n";
    }

    return fmt::format(
        R"(# {} — {}

## Summary
{}

## Product Information
- **Product:** {}
- **Version:** {}
- **Platform:** Windows 10/11 x64

## Vulnerability Details
- **Type:** {}
- **CWE:** {}
- **Severity:** {}
- **Exploitability:** {}

## Reproduction Steps
{}

## Crash Analysis
{}

## Impact
{}

## Proof of Concept
Attached: {}

## Additional Information
Discovered via automated fuzzing with BrowserFUZZ
)",
        browser_type_to_string(report.affected_browser), report.crash_type,
        report.summary, browser_type_to_string(report.affected_browser),
        report.version.empty() ? "Unknown" : report.version, report.crash_type,
        cwe_list.empty() ? "Unknown" : cwe_list, report.severity,
        exploitability_to_string(report.exploitability),
        report.reproduction_steps, stack, report.impact_analysis,
        report.poc_path.filename().string());
}

}  // namespace browserfuzz
