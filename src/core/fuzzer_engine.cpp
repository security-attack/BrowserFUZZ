#include "core/fuzzer_engine.h"

#include <chrono>
#include <csignal>
#include <filesystem>
#include <thread>

#include <fmt/format.h>

#include "common/logger.h"
#include "common/utils.h"
#include "generators/css_generator.h"
#include "generators/dom_generator.h"
#include "generators/input_generator.h"
#include "generators/js_generator.h"
#include "generators/domato/domato_generator.h"
#include "generators/mutation_engine.h"
#include "runners/chrome_runner.h"
#include "runners/edge_runner.h"
#include "runners/firefox_runner.h"

namespace browserfuzz {

namespace {

FuzzerEngine* g_engine_instance = nullptr;

void signal_handler(int) {
    if (g_engine_instance) {
        g_engine_instance->stop();
    }
}

}  // namespace

class WeightedGenerator : public GeneratorBase {
public:
    WeightedGenerator(GeneratorWeights weights, const DomatoSettings& domato_settings,
                      uint32_t seed)
        : weights_(weights), rng_(seed) {
        dom_ = std::make_unique<DOMGenerator>(seed + 1);
        js_ = std::make_unique<JSGenerator>(seed + 2);
        css_ = std::make_unique<CSSGenerator>(seed + 3);
        input_ = std::make_unique<InputGenerator>(seed + 4);
        if (domato_settings.enabled) {
            DomatoConfig domato_config;
            domato_config.domato_root = domato_settings.domato_root;
            domato_config.rules_dir = domato_settings.rules_dir;
            domato_config.template_path = domato_settings.template_path;
            domato_config.python_command = domato_settings.python_command;
            domato_config.main_js_lines = domato_settings.main_js_lines;
            domato_config.event_handler_js_lines =
                domato_settings.event_handler_js_lines;
            domato_config.prefer_python = domato_settings.prefer_python;
            domato_config.enable_mutation_hybrid = domato_settings.mutation_hybrid;
            domato_config.mutation_hybrid_probability =
                domato_settings.mutation_hybrid_probability;
            domato_ = std::make_unique<DomatoGenerator>(domato_config, seed + 5);
        }
    }

    std::string generate() override {
        const int total = weights_.dom_weight + weights_.js_weight +
                          weights_.css_weight + weights_.input_weight +
                          (domato_ ? weights_.domato_weight : 0);
        if (total <= 0) {
            return dom_->generate();
        }
        const int pick = rng_.random_int(0, (std::max)(total - 1, 0));
        int cursor = 0;
        if (domato_ && weights_.domato_weight > 0) {
            cursor += weights_.domato_weight;
            if (pick < cursor) {
                return domato_->generate();
            }
        }
        cursor += weights_.dom_weight;
        if (pick < cursor) {
            return dom_->generate();
        }
        cursor += weights_.js_weight;
        if (pick < cursor) {
            return js_->generate();
        }
        cursor += weights_.css_weight;
        if (pick < cursor) {
            return css_->generate();
        }
        return input_->generate();
    }

    std::string name() const override { return "WeightedGenerator"; }

private:
    GeneratorWeights weights_;
    Random rng_;
    std::unique_ptr<DOMGenerator> dom_;
    std::unique_ptr<JSGenerator> js_;
    std::unique_ptr<CSSGenerator> css_;
    std::unique_ptr<InputGenerator> input_;
    std::unique_ptr<DomatoGenerator> domato_;
};

FuzzerEngine::FuzzerEngine(Config config) : config_(std::move(config)) {
    setup_directories();
    Logger::init(config_.log_path);

    monitor_ = std::make_unique<CrashMonitor>();
    analyzer_ = std::make_unique<CrashAnalyzer>();
    corpus_ = std::make_unique<CorpusManager>(
        config_.resume ? config_.output_corpus_path : config_.corpus_path);
    corpus_->load();
    triage_ = std::make_unique<Triage>();
    reporter_ = std::make_unique<ReportGenerator>(config_.report_path);

    LaunchConfig launch_config;
    launch_config.timeout_ms = config_.timeout_ms;
    launch_config.memory_limit_mb = config_.memory_limit_mb;
    launch_config.enable_asan = config_.enable_asan;

    for (size_t i = 0; i < config_.thread_count; ++i) {
        generators_.push_back(std::make_unique<WeightedGenerator>(
            config_.generator_weights, config_.domato,
            static_cast<uint32_t>(i + 1)));
    }

    for (const auto browser : config_.target_browsers) {
        browser_rotation_.push_back(browser);
        switch (browser) {
            case BrowserType::Chrome:
                runners_.push_back(std::make_unique<ChromeRunner>(launch_config));
                break;
            case BrowserType::Edge:
                runners_.push_back(std::make_unique<EdgeRunner>(launch_config));
                break;
            case BrowserType::Firefox:
                runners_.push_back(std::make_unique<FirefoxRunner>(launch_config));
                break;
        }
    }

    if (runners_.empty()) {
        throw std::runtime_error("No browser runners configured");
    }

    stats_.set_corpus_size(corpus_->size());
    g_engine_instance = this;
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);
}

FuzzerEngine::~FuzzerEngine() {
    g_engine_instance = nullptr;
}

void FuzzerEngine::setup_directories() {
    std::filesystem::create_directories(config_.crash_path);
    std::filesystem::create_directories(config_.output_corpus_path);
    std::filesystem::create_directories(config_.log_path);
    std::filesystem::create_directories(config_.report_path);
    std::filesystem::create_directories("output/hangs");
}

std::string FuzzerEngine::generate_testcase(size_t thread_id) {
    const auto seed = corpus_->select_seed();
    if (!seed.empty() && (total_iterations_.load() % 3 != 0)) {
        const auto strategy = static_cast<MutationEngine::Strategy>(
            thread_id % (static_cast<size_t>(MutationEngine::Strategy::CSS_SPECIFIC) + 1));
        return corpus_->mutate_seed(seed, strategy);
    }
    return generators_[thread_id % generators_.size()]->generate();
}

void FuzzerEngine::process_crash(const CrashInfo& crash,
                                 const std::string& testcase,
                                 BrowserType browser) {
    auto analysis = analyzer_->analyze(crash, testcase);
    const auto triage_result = triage_->triage(analysis);

    if (config_.deduplicate && analysis.is_duplicate) {
        stats_.record_crash(false);
        analyzer_->deduplicator().add_crash(crash, config_.crash_path);
        return;
    }

    const auto crash_id = sha256_hex(testcase).substr(0, 8);
    const auto poc_path = config_.crash_path / ("crash_" + crash_id + ".html");
    write_file(poc_path, testcase);
    analyzer_->deduplicator().add_crash(crash, poc_path);

    stats_.record_crash(true);
    stats_.increment_crash_type(analysis.crash_type, analysis.exploitability);
    ++unique_crashes_;

    if (config_.auto_generate_reports && triage_result.should_report) {
        ReportGenerator::BugReport report;
        report.title = "crash_" + crash_id;
        report.summary = fmt::format("{} crash discovered in {}",
                                     analysis.crash_type,
                                     browser_type_to_string(browser));
        report.affected_browser = browser;
        report.crash_type = analysis.crash_type;
        report.exploitability = analysis.exploitability;
        report.severity = analysis.severity;
        report.cwe_ids = analysis.cwe_ids;
        report.poc_path = poc_path;
        report.stack_trace = crash.stack_trace;
        report.reproduction_steps =
            fmt::format("1. Open `{}`\n2. Observe crash with exception code {}",
                        poc_path.filename().string(),
                        format_exit_code(crash.exit_code));
        report.impact_analysis =
            "Potential memory corruption in browser rendering or script engine.";
        reporter_->generate_markdown_report(report);
        reporter_->generate_json_report(report);
        reporter_->generate_msrc_submission(report);
    }

    corpus_->add_to_corpus(testcase);
    Logger::get()->critical("Crash found: {} ({})", analysis.crash_type,
                            exploitability_to_string(analysis.exploitability));
}

void FuzzerEngine::fuzzing_loop(size_t thread_id) {
    while (!should_stop_.load()) {
        try {
            const auto testcase = generate_testcase(thread_id);
            auto& runner = *runners_[thread_id % runners_.size()];
            const auto browser =
                browser_rotation_[thread_id % browser_rotation_.size()];
            const auto result = runner.execute(testcase);

            switch (result.status) {
                case ExecutionStatus::CRASH: {
                    std::lock_guard lock(crash_mutex_);
                    ++crashes_found_;
                    process_crash(monitor_->analyze_crash(result), testcase,
                                  browser);
                    break;
                }
                case ExecutionStatus::HANG:
                    stats_.record_hang();
                    break;
                case ExecutionStatus::TIMEOUT:
                    stats_.record_timeout();
                    break;
                case ExecutionStatus::OOM:
                    stats_.record_oom();
                    break;
                case ExecutionStatus::NO_CRASH:
                    break;
            }

            total_iterations_.fetch_add(1);
            stats_.increment_iterations(1);

            if (total_iterations_.load() >= config_.max_iterations) {
                should_stop_.store(true);
            }
            if (config_.minimize_interval > 0 &&
                total_iterations_.load() % config_.minimize_interval == 0) {
                corpus_->minimize_corpus();
                stats_.set_corpus_size(corpus_->size());
            }
        } catch (const std::exception& e) {
            Logger::get()->error("Thread {} error: {}", thread_id, e.what());
        }
    }
}

void FuzzerEngine::update_statistics() {
    Logger::get()->info(stats_.render_dashboard(config_.target_browsers,
                                                config_.thread_count));
}

void FuzzerEngine::run() {
    Logger::get()->info("Starting BrowserFUZZ with {} threads",
                        config_.thread_count);

    std::vector<std::thread> workers;
    workers.reserve(config_.thread_count);
    for (size_t i = 0; i < config_.thread_count; ++i) {
        workers.emplace_back(&FuzzerEngine::fuzzing_loop, this, i);
    }

    while (!should_stop_.load()) {
        std::this_thread::sleep_for(std::chrono::seconds(30));
        update_statistics();
        if (total_iterations_.load() >= config_.max_iterations) {
            break;
        }
    }

    should_stop_.store(true);
    for (auto& worker : workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }
    update_statistics();
}

void FuzzerEngine::stop() {
    should_stop_.store(true);
}

GeneratorPtr FuzzerEngine::create_weighted_generator(uint32_t seed) {
    return std::make_unique<WeightedGenerator>(config_.generator_weights,
                                               config_.domato, seed);
}

}  // namespace browserfuzz
