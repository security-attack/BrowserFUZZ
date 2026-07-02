#include "analysis/triage.h"

namespace browserfuzz {

Triage::TriageResult Triage::triage(const AnalysisResult& analysis) const {
    TriageResult result;
    result.should_save = !analysis.is_duplicate;
    result.should_minimize =
        analysis.exploitability == ExploitabilityRating::EXPLOITABLE ||
        analysis.exploitability == ExploitabilityRating::PROBABLY_EXPLOITABLE;
    result.should_report = result.should_save && result.should_minimize;

    if (analysis.severity == "CRITICAL") {
        result.priority = "P0";
        result.notes = "Immediate vendor submission recommended";
    } else if (analysis.severity == "HIGH") {
        result.priority = "P1";
        result.notes = "High-value crash, minimize and validate";
    } else if (analysis.is_duplicate) {
        result.priority = "P3";
        result.notes = "Duplicate crash signature";
        result.should_save = false;
        result.should_report = false;
    } else {
        result.priority = "P2";
        result.notes = "Track in corpus and monitor frequency";
    }
    return result;
}

}  // namespace browserfuzz
