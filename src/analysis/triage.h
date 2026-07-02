#pragma once

#include <string>

#include "analysis/crash_analyzer.h"
#include "common/types.h"

namespace browserfuzz {

class Triage {
public:
    struct TriageResult {
        bool should_save{false};
        bool should_minimize{false};
        bool should_report{false};
        std::string priority;
        std::string notes;
    };

    TriageResult triage(const AnalysisResult& analysis) const;
};

}  // namespace browserfuzz
