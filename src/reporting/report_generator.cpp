#include "reporting/report_generator.h"

#include <fstream>

#include <fmt/format.h>
#include <nlohmann/json.hpp>

#include "common/utils.h"
#include "reporting/msrc_formatter.h"

namespace browserfuzz {

ReportGenerator::ReportGenerator(std::filesystem::path output_dir)
    : output_dir_(std::move(output_dir)) {
    std::filesystem::create_directories(output_dir_);
}

void ReportGenerator::generate_markdown_report(const BugReport& report) const {
    const auto path = output_dir_ / (report.title + ".md");
    write_file(path, format_for_msrc(report));
}

void ReportGenerator::generate_json_report(const BugReport& report) const {
    nlohmann::json json;
    json["title"] = report.title;
    json["summary"] = report.summary;
    json["browser"] = browser_type_to_string(report.affected_browser);
    json["version"] = report.version;
    json["crash_type"] = report.crash_type;
    json["exploitability"] = exploitability_to_string(report.exploitability);
    json["severity"] = report.severity;
    json["cwe_ids"] = report.cwe_ids;
    json["poc_path"] = report.poc_path.string();
    json["stack_trace"] = report.stack_trace;
    json["reproduction_steps"] = report.reproduction_steps;
    json["impact_analysis"] = report.impact_analysis;

    const auto path = output_dir_ / (report.title + ".json");
    write_file(path, json.dump(2));
}

void ReportGenerator::generate_msrc_submission(const BugReport& report) const {
    const auto path = output_dir_ / (report.title + "_msrc.md");
    write_file(path, format_msrc_report(report));
}

std::string ReportGenerator::format_for_msrc(const BugReport& report) const {
    return format_msrc_report(report);
}

}  // namespace browserfuzz
