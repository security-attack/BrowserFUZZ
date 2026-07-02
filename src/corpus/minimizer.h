#pragma once

#include <string>

#include "common/types.h"
#include "monitors/crash_monitor.h"
#include "runners/browser_runner.h"

namespace browserfuzz {

class Minimizer {
public:
    std::string minimize(const std::string& testcase, BrowserRunner& runner,
                       const CrashInfo& original_crash);

private:
    bool still_crashes(const std::string& candidate, BrowserRunner& runner,
                       const CrashInfo& original) const;
    std::string remove_lines(const std::string& html) const;
    std::string remove_tags(const std::string& html) const;
    std::string remove_attributes(const std::string& html) const;
    std::string remove_whitespace(const std::string& html) const;
};

}  // namespace browserfuzz
