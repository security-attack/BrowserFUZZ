#include "core/config.h"

#include <fstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace browserfuzz {

namespace {

BrowserConfig parse_browser_config(const nlohmann::json& node) {
    BrowserConfig config;
    config.enabled = node.value("enabled", true);
    if (node.contains("binary_path")) {
        config.binary_path = node["binary_path"].get<std::string>();
    }
    if (node.contains("args")) {
        config.args = node["args"].get<std::vector<std::string>>();
    }
    return config;
}

std::vector<BrowserType> enabled_browsers(const nlohmann::json& browsers) {
    std::vector<BrowserType> result;
    if (browsers.contains("chrome") &&
        browsers["chrome"].value("enabled", false)) {
        result.push_back(BrowserType::Chrome);
    }
    if (browsers.contains("edge") && browsers["edge"].value("enabled", false)) {
        result.push_back(BrowserType::Edge);
    }
    if (browsers.contains("firefox") &&
        browsers["firefox"].value("enabled", false)) {
        result.push_back(BrowserType::Firefox);
    }
    return result;
}

}  // namespace

FuzzerConfig Config::load_from_file(const std::filesystem::path& path) {
    FuzzerConfig config;
    if (!std::filesystem::exists(path)) {
        config.target_browsers = {BrowserType::Chrome, BrowserType::Edge,
                                  BrowserType::Firefox};
        return config;
    }

    std::ifstream file(path);
    nlohmann::json root;
    file >> root;

    if (root.contains("browsers")) {
        config.target_browsers = enabled_browsers(root["browsers"]);
    }
    if (root.contains("fuzzer")) {
        const auto& fuzzer = root["fuzzer"];
        config.max_iterations = fuzzer.value("max_iterations", config.max_iterations);
        config.timeout_ms = fuzzer.value("timeout_ms", config.timeout_ms);
        config.memory_limit_mb =
            fuzzer.value("memory_limit_mb", config.memory_limit_mb);
        config.thread_count = fuzzer.value("thread_count", config.thread_count);
        config.enable_asan = fuzzer.value("enable_asan", config.enable_asan);
        config.enable_coverage =
            fuzzer.value("enable_coverage", config.enable_coverage);
    }
    if (root.contains("generators")) {
        const auto& gen = root["generators"];
        config.generator_weights.dom_weight = gen.value("dom_weight", 25);
        config.generator_weights.js_weight = gen.value("js_weight", 20);
        config.generator_weights.css_weight = gen.value("css_weight", 10);
        config.generator_weights.input_weight = gen.value("input_weight", 5);
        config.generator_weights.domato_weight = gen.value("domato_weight", 40);
    }
    if (root.contains("domato")) {
        const auto& domato = root["domato"];
        config.domato.enabled = domato.value("enabled", config.domato.enabled);
        config.domato.prefer_python =
            domato.value("prefer_python", config.domato.prefer_python);
        config.domato.mutation_hybrid =
            domato.value("mutation_hybrid", config.domato.mutation_hybrid);
        config.domato.mutation_hybrid_probability =
            domato.value("mutation_hybrid_probability",
                         config.domato.mutation_hybrid_probability);
        config.domato.domato_root =
            domato.value("root", config.domato.domato_root);
        config.domato.rules_dir = domato.value("rules_dir", config.domato.rules_dir);
        config.domato.template_path =
            domato.value("template_path", config.domato.template_path);
        config.domato.python_command =
            domato.value("python_command", config.domato.python_command);
        config.domato.main_js_lines =
            domato.value("main_js_lines", config.domato.main_js_lines);
        config.domato.event_handler_js_lines = domato.value(
            "event_handler_js_lines", config.domato.event_handler_js_lines);
    }
    if (root.contains("corpus")) {
        const auto& corpus = root["corpus"];
        config.corpus_path = corpus.value("seed_directory", config.corpus_path);
        config.output_corpus_path =
            corpus.value("output_directory", config.output_corpus_path);
        config.minimize_interval =
            corpus.value("minimize_interval", config.minimize_interval);
    }
    if (root.contains("crashes")) {
        const auto& crashes = root["crashes"];
        config.crash_path =
            crashes.value("output_directory", config.crash_path);
        config.auto_triage = crashes.value("auto_triage", config.auto_triage);
        config.auto_minimize = crashes.value("auto_minimize", config.auto_minimize);
        config.deduplicate = crashes.value("deduplicate", config.deduplicate);
    }
    if (root.contains("reporting")) {
        const auto& reporting = root["reporting"];
        config.auto_generate_reports =
            reporting.value("auto_generate", config.auto_generate_reports);
    }

    if (config.target_browsers.empty()) {
        config.target_browsers = {BrowserType::Chrome, BrowserType::Edge,
                                  BrowserType::Firefox};
    }
    return config;
}

void Config::save_to_file(const FuzzerConfig& config,
                          const std::filesystem::path& path) {
    nlohmann::json root;
    root["fuzzer"]["max_iterations"] = config.max_iterations;
    root["fuzzer"]["timeout_ms"] = config.timeout_ms;
    root["fuzzer"]["memory_limit_mb"] = config.memory_limit_mb;
    root["fuzzer"]["thread_count"] = config.thread_count;
    std::ofstream file(path);
    file << root.dump(2);
}

FuzzerConfig Config::merge_cli(const FuzzerConfig& base,
                               const std::vector<std::string>& browsers,
                               size_t threads,
                               size_t timeout_ms,
                               size_t max_iterations,
                               const std::filesystem::path& corpus,
                               const std::filesystem::path& crashes,
                               bool resume) {
    FuzzerConfig config = base;
    if (!browsers.empty()) {
        config.target_browsers.clear();
        for (const auto& browser : browsers) {
            if (browser == "all") {
                config.target_browsers = {BrowserType::Chrome, BrowserType::Edge,
                                          BrowserType::Firefox};
                break;
            }
            config.target_browsers.push_back(browser_type_from_string(browser));
        }
    }
    if (threads > 0) {
        config.thread_count = threads;
    }
    if (timeout_ms > 0) {
        config.timeout_ms = timeout_ms;
    }
    if (max_iterations > 0) {
        config.max_iterations = max_iterations;
    }
    if (!corpus.empty()) {
        config.corpus_path = corpus;
    }
    if (!crashes.empty()) {
        config.crash_path = crashes;
    }
    config.resume = resume;
    return config;
}

BrowserConfig get_browser_config(BrowserType type,
                                 const std::filesystem::path& config_file) {
    BrowserConfig config;
    if (!std::filesystem::exists(config_file)) {
        switch (type) {
            case BrowserType::Chrome:
                config.binary_path =
                    R"(C:\Program Files\Google\Chrome\Application\chrome.exe)";
                config.args = {"--no-sandbox", "--headless=new", "--disable-gpu",
                               "--disable-dev-shm-usage", "--disable-extensions",
                               "--mute-audio", "--no-first-run"};
                break;
            case BrowserType::Edge:
                config.binary_path =
                    R"(C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe)";
                config.args = {"--no-sandbox", "--headless=new", "--disable-gpu",
                               "--disable-dev-shm-usage", "--disable-extensions",
                               "--mute-audio", "--no-first-run"};
                break;
            case BrowserType::Firefox:
                config.binary_path =
                    R"(C:\Program Files\Mozilla Firefox\firefox.exe)";
                config.args = {"-headless", "-new-instance", "-no-remote",
                               "-purgecaches"};
                break;
        }
        return config;
    }

    std::ifstream file(config_file);
    nlohmann::json root;
    file >> root;
    const std::string key = browser_type_to_string(type);
    if (root.contains("browsers") && root["browsers"].contains(key)) {
        return parse_browser_config(root["browsers"][key]);
    }
    return config;
}

}  // namespace browserfuzz
