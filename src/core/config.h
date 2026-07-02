#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "common/types.h"

namespace browserfuzz {

struct BrowserConfig {
    bool enabled{true};
    std::filesystem::path binary_path;
    std::vector<std::string> args;
};

struct GeneratorWeights {
    int dom_weight{25};
    int js_weight{20};
    int css_weight{10};
    int input_weight{5};
    int domato_weight{40};
};

struct DomatoSettings {
    bool enabled{true};
    bool prefer_python{true};
    bool mutation_hybrid{true};
    double mutation_hybrid_probability{0.25};
    std::filesystem::path domato_root{"data/domato"};
    std::filesystem::path rules_dir{"data/domato/rules"};
    std::filesystem::path template_path{"data/domato/template.html"};
    std::string python_command{"python"};
    size_t main_js_lines{1000};
    size_t event_handler_js_lines{500};
};

struct FuzzerConfig {
    std::vector<BrowserType> target_browsers;
    size_t max_iterations{1000000};
    size_t timeout_ms{5000};
    size_t memory_limit_mb{2048};
    size_t thread_count{4};
    bool enable_asan{false};
    bool enable_coverage{false};
    bool resume{false};
    std::filesystem::path corpus_path{"data/seeds"};
    std::filesystem::path crash_path{"output/crashes"};
    std::filesystem::path output_corpus_path{"output/corpus"};
    std::filesystem::path log_path{"output/logs"};
    std::filesystem::path report_path{"output/reports"};
    std::filesystem::path dictionary_path{"data/dictionaries"};
    GeneratorWeights generator_weights{};
    DomatoSettings domato{};
    bool auto_triage{true};
    bool auto_minimize{true};
    bool deduplicate{true};
    bool auto_generate_reports{true};
    size_t minimize_interval{10000};
};

class Config {
public:
    static FuzzerConfig load_from_file(const std::filesystem::path& path);
    static void save_to_file(const FuzzerConfig& config,
                             const std::filesystem::path& path);
    static FuzzerConfig merge_cli(const FuzzerConfig& base,
                                  const std::vector<std::string>& browsers,
                                  size_t threads,
                                  size_t timeout_ms,
                                  size_t max_iterations,
                                  const std::filesystem::path& corpus,
                                  const std::filesystem::path& crashes,
                                  bool resume);
};

BrowserConfig get_browser_config(BrowserType type,
                                 const std::filesystem::path& config_file =
                                     "data/config/fuzzer_config.json");

}  // namespace browserfuzz
