#pragma once

#include "reporting/report_generator.h"

namespace browserfuzz {

std::string format_msrc_report(const ReportGenerator::BugReport& report);

}  // namespace browserfuzz
