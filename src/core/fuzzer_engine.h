#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "analysis/crash_analyzer.h"
#include "analysis/triage.h"
#include "common/types.h"
#include "core/config.h"
#include "core/stats.h"
#include "corpus/corpus_manager.h"
#include "generators/generator_base.h"
#include "monitors/crash_monitor.h"
#include "reporting/report_generator.h"
#include "runners/browser_runner.h"

namespace browserfuzz {

class FuzzerEngine {
public:
    using Config = FuzzerConfig;

    explicit FuzzerEngine(Config config);
    ~FuzzerEngine();

    void run();
    void stop();

private:
    void fuzzing_loop(size_t thread_id);
    void process_crash(const CrashInfo& crash, const std::string& testcase,
                       BrowserType browser);
    std::string generate_testcase(size_t thread_id);
    void update_statistics();
    void setup_directories();
    GeneratorPtr create_weighted_generator(uint32_t seed);

    Config config_;
    std::unique_ptr<CrashMonitor> monitor_;
    std::unique_ptr<CrashAnalyzer> analyzer_;
    std::unique_ptr<CorpusManager> corpus_;
    std::unique_ptr<Triage> triage_;
    std::unique_ptr<ReportGenerator> reporter_;
    StatsTracker stats_;

    std::vector<std::unique_ptr<GeneratorBase>> generators_;
    std::vector<std::unique_ptr<BrowserRunner>> runners_;
    std::vector<BrowserType> browser_rotation_;

    std::mutex crash_mutex_;
    std::atomic<bool> should_stop_{false};
    std::atomic<size_t> total_iterations_{0};
    std::atomic<size_t> crashes_found_{0};
    std::atomic<size_t> unique_crashes_{0};
};

}  // namespace browserfuzz
