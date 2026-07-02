#include "core/stats.h"

#include <fmt/format.h>

#include "common/utils.h"

namespace browserfuzz {

void StatsTracker::increment_iterations(size_t count) {
    std::lock_guard lock(mutex_);
    stats_.total_iterations += count;
    const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::steady_clock::now() - start_time_);
    if (elapsed.count() > 0) {
        stats_.exec_per_sec =
            static_cast<double>(stats_.total_iterations) / elapsed.count();
    }
}

void StatsTracker::record_crash(bool unique) {
    std::lock_guard lock(mutex_);
    ++stats_.crashes_found;
    if (unique) {
        ++stats_.unique_crashes;
    } else {
        ++stats_.duplicate_crashes;
    }
}

void StatsTracker::record_hang() {
    std::lock_guard lock(mutex_);
    ++stats_.hangs;
}

void StatsTracker::record_timeout() {
    std::lock_guard lock(mutex_);
    ++stats_.timeouts;
}

void StatsTracker::record_oom() {
    std::lock_guard lock(mutex_);
    ++stats_.ooms;
}

void StatsTracker::set_corpus_size(size_t size) {
    std::lock_guard lock(mutex_);
    stats_.corpus_size = size;
}

void StatsTracker::increment_crash_type(const std::string& crash_type,
                                        ExploitabilityRating rating) {
    std::lock_guard lock(mutex_);
    ++crash_breakdown_[crash_type];
    ++exploitability_counts_[exploitability_to_string(rating)];
}

FuzzerStats StatsTracker::snapshot() const {
    std::lock_guard lock(mutex_);
    return stats_;
}

std::string StatsTracker::render_dashboard(
    const std::vector<BrowserType>& browsers, size_t thread_count) const {
    std::lock_guard lock(mutex_);
    const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::steady_clock::now() - start_time_);

    std::string browser_list;
    for (size_t i = 0; i < browsers.size(); ++i) {
        browser_list += browser_type_to_string(browsers[i]);
        if (i + 1 < browsers.size()) {
            browser_list += ", ";
        }
    }

    std::string breakdown;
    for (const auto& [type, count] : crash_breakdown_) {
        breakdown += fmt::format("\n  {}: {}", type, count);
    }
    if (breakdown.empty()) {
        breakdown = "\n  (none yet)";
    }

    return fmt::format(
        R"(======================================== BrowserFUZZ v1.0.0
Target: {}

Threads: {}

Uptime: {}

[Execution Stats]
Total Iterations: {}
Exec/sec: {:.1f}
Crashes Found: {}
  Unique: {}
  Duplicates: {}
Hangs: {}
Timeouts: {}
OOMs: {}

[Crash Breakdown]{}

[Corpus Stats]
Seeds: {}

Press Ctrl+C to stop fuzzing
)",
        browser_list, thread_count, format_duration(elapsed),
        stats_.total_iterations, stats_.exec_per_sec, stats_.crashes_found,
        stats_.unique_crashes, stats_.duplicate_crashes, stats_.hangs,
        stats_.timeouts, stats_.ooms, breakdown, stats_.corpus_size);
}

}  // namespace browserfuzz
