#pragma once

#include <memory>
#include <string>
#include <vector>

#include "analysis/deduplicator.h"
#include "common/types.h"

namespace browserfuzz {

class CrashAnalyzer {
public:
    CrashAnalyzer();

    AnalysisResult analyze(const CrashInfo& crash, const std::string& testcase);
    Deduplicator& deduplicator() { return *deduplicator_; }

private:
    std::string classify_crash_type(const CrashInfo& crash) const;
    ExploitabilityRating rate_exploitability(const CrashInfo& crash) const;
    std::vector<std::string> map_to_cwe(const std::string& crash_type) const;
    std::string determine_severity(const std::string& crash_type,
                                   ExploitabilityRating rating) const;

    std::unique_ptr<Deduplicator> deduplicator_;
};

}  // namespace browserfuzz
