#pragma once

#include <chrono>
#include <mutex>
#include <string>
#include <unordered_map>

#include "common/types.h"

namespace browserfuzz {

class StatsTracker {
public:
    void increment_iterations(size_t count = 1);
    void record_crash(bool unique);
    void record_hang();
    void record_timeout();
    void record_oom();
    void set_corpus_size(size_t size);
    void increment_crash_type(const std::string& crash_type,
                              ExploitabilityRating rating);

    FuzzerStats snapshot() const;
    std::string render_dashboard(const std::vector<BrowserType>& browsers,
                                 size_t thread_count) const;

private:
    mutable std::mutex mutex_;
    FuzzerStats stats_;
    std::chrono::steady_clock::time_point start_time_{std::chrono::steady_clock::now()};
    std::unordered_map<std::string, size_t> crash_breakdown_;
    std::unordered_map<std::string, size_t> exploitability_counts_;
};

}  // namespace browserfuzz
