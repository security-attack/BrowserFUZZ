#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "common/types.h"

namespace browserfuzz {

class ReportGenerator {
public:
    struct BugReport {
        std::string title;
        std::string summary;
        BrowserType affected_browser{BrowserType::Edge};
        std::string version;
        std::string crash_type;
        ExploitabilityRating exploitability{ExploitabilityRating::UNKNOWN};
        std::string severity;
        std::vector<std::string> cwe_ids;
        std::filesystem::path poc_path;
        std::filesystem::path crash_log_path;
        std::vector<std::string> stack_trace;
        std::string reproduction_steps;
        std::string impact_analysis;
    };

    explicit ReportGenerator(std::filesystem::path output_dir);

    void generate_markdown_report(const BugReport& report) const;
    void generate_json_report(const BugReport& report) const;
    void generate_msrc_submission(const BugReport& report) const;

private:
    std::string format_for_msrc(const BugReport& report) const;

    std::filesystem::path output_dir_;
};

}  // namespace browserfuzz
