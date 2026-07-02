#include <iostream>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

#include <cxxopts.hpp>

#include "analysis/crash_analyzer.h"
#include "common/logger.h"
#include "common/utils.h"
#include "core/config.h"
#include "core/fuzzer_engine.h"
#include "corpus/minimizer.h"
#include "generators/domato/domato_generator.h"
#include "monitors/crash_monitor.h"
#include "reporting/report_generator.h"
#include "runners/browser_runner.h"

namespace {

std::vector<std::string> split_csv(const std::string& value) {
    std::vector<std::string> parts;
    std::stringstream stream(value);
    std::string item;
    while (std::getline(stream, item, ',')) {
        if (!item.empty()) {
            parts.push_back(item);
        }
    }
    return parts;
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        cxxopts::Options options("browserfuzz", "Multi-Browser Fuzzer for Windows");
        options.add_options()
            ("b,browsers", "Target browsers: chrome,edge,firefox,all",
             cxxopts::value<std::string>()->default_value("all"))
            ("t,threads", "Worker thread count",
             cxxopts::value<size_t>()->default_value("4"))
            ("timeout", "Execution timeout in milliseconds",
             cxxopts::value<size_t>()->default_value("5000"))
            ("max-iterations", "Maximum fuzz iterations",
             cxxopts::value<size_t>()->default_value("1000000"))
            ("corpus", "Seed corpus directory",
             cxxopts::value<std::string>()->default_value("data/seeds"))
            ("crashes", "Crash output directory",
             cxxopts::value<std::string>()->default_value("output/crashes"))
            ("config", "Configuration file",
             cxxopts::value<std::string>()->default_value(
                 "data/config/fuzzer_config.json"))
            ("resume", "Resume from existing corpus", cxxopts::value<bool>())
            ("analyze", "Analyze a crash POC", cxxopts::value<std::string>())
            ("browser", "Browser for analyze/minimize",
             cxxopts::value<std::string>()->default_value("edge"))
            ("report", "Generate report for analyzed crash",
             cxxopts::value<bool>()->default_value("false"))
            ("minimize", "Minimize a crashing testcase",
             cxxopts::value<std::string>())
            ("output", "Output path for minimized testcase",
             cxxopts::value<std::string>()->default_value("minimized.html"))
            ("generate-domato", "Generate one Domato-style sample and exit",
             cxxopts::value<std::string>())
            ("domato-only", "Use only Domato generator during fuzzing",
             cxxopts::value<bool>()->default_value("false"))
            ("domato-weight", "Domato generator weight",
             cxxopts::value<int>()->default_value("40"))
            ("h,help", "Print usage");

        const auto result = options.parse(argc, argv);
        if (result.count("help")) {
            std::cout << options.help() << std::endl;
            return 0;
        }

        browserfuzz::Logger::init("output/logs");

        auto config = browserfuzz::Config::load_from_file(result["config"].as<std::string>());
        config = browserfuzz::Config::merge_cli(
            config, split_csv(result["browsers"].as<std::string>()),
            result["threads"].as<size_t>(), result["timeout"].as<size_t>(),
            result["max-iterations"].as<size_t>(),
            result["corpus"].as<std::string>(), result["crashes"].as<std::string>(),
            result.count("resume") ? result["resume"].as<bool>() : false);

        if (result.count("generate-domato")) {
            browserfuzz::DomatoConfig domato_config;
            domato_config.domato_root = config.domato.domato_root;
            domato_config.rules_dir = config.domato.rules_dir;
            domato_config.template_path = config.domato.template_path;
            domato_config.python_command = config.domato.python_command;
            domato_config.prefer_python = config.domato.prefer_python;
            browserfuzz::DomatoGenerator generator(domato_config);
            const auto sample = generator.generate();
            const auto output_path = result["generate-domato"].as<std::string>();
            browserfuzz::write_file(output_path, sample);
            std::cout << "Domato sample written to " << output_path << "\n"
                      << "Python backend: "
                      << (generator.is_python_ready() ? "yes" : "no") << "\n"
                      << "Native backend: "
                      << (generator.is_native_ready() ? "yes" : "no") << std::endl;
            return 0;
        }

        if (result["domato-only"].as<bool>()) {
            config.generator_weights = {0, 0, 0, 0,
                                        result["domato-weight"].as<int>()};
        } else if (result.count("domato-weight")) {
            config.generator_weights.domato_weight =
                result["domato-weight"].as<int>();
        }

        if (result.count("minimize")) {
            const auto poc_path = result["minimize"].as<std::string>();
            const auto testcase = browserfuzz::read_file(poc_path);
            browserfuzz::LaunchConfig launch_config;
            launch_config.timeout_ms = config.timeout_ms;
            launch_config.memory_limit_mb = config.memory_limit_mb;
            const auto browser =
                browserfuzz::browser_type_from_string(result["browser"].as<std::string>());
            auto runner = browserfuzz::create_browser_runner(browser, launch_config,
                                                             result["config"].as<std::string>());
            browserfuzz::CrashMonitor monitor;
            const auto exec = runner->execute(testcase);
            if (exec.status != browserfuzz::ExecutionStatus::CRASH) {
                std::cerr << "Input did not crash the selected browser.\n";
                return 1;
            }
            browserfuzz::Minimizer minimizer;
            const auto minimized =
                minimizer.minimize(testcase, *runner, monitor.analyze_crash(exec));
            browserfuzz::write_file(result["output"].as<std::string>(), minimized);
            std::cout << "Minimized testcase written to "
                      << result["output"].as<std::string>() << std::endl;
            return 0;
        }

        if (result.count("analyze")) {
            const auto poc_path = result["analyze"].as<std::string>();
            const auto testcase = browserfuzz::read_file(poc_path);
            browserfuzz::LaunchConfig launch_config;
            launch_config.timeout_ms = config.timeout_ms;
            launch_config.memory_limit_mb = config.memory_limit_mb;
            const auto browser =
                browserfuzz::browser_type_from_string(result["browser"].as<std::string>());
            auto runner = browserfuzz::create_browser_runner(browser, launch_config,
                                                             result["config"].as<std::string>());
            browserfuzz::CrashMonitor monitor;
            browserfuzz::CrashAnalyzer analyzer;
            const auto exec = runner->execute(testcase);
            const auto crash = monitor.analyze_crash(exec);
            const auto analysis = analyzer.analyze(crash, testcase);

            std::cout << "Crash type: " << analysis.crash_type << "\n"
                      << "Severity: " << analysis.severity << "\n"
                      << "Exploitability: "
                      << browserfuzz::exploitability_to_string(analysis.exploitability)
                      << "\n";

            if (result["report"].as<bool>()) {
                browserfuzz::ReportGenerator reporter("output/reports");
                browserfuzz::ReportGenerator::BugReport report;
                report.title = std::filesystem::path(poc_path).stem().string();
                report.summary = "Manual crash analysis";
                report.affected_browser = browser;
                report.crash_type = analysis.crash_type;
                report.exploitability = analysis.exploitability;
                report.severity = analysis.severity;
                report.cwe_ids = analysis.cwe_ids;
                report.poc_path = poc_path;
                report.stack_trace = crash.stack_trace;
                report.reproduction_steps =
                    "Open the attached POC in the selected browser.";
                report.impact_analysis = "Potential browser memory corruption.";
                reporter.generate_markdown_report(report);
                reporter.generate_json_report(report);
                reporter.generate_msrc_submission(report);
                std::cout << "Reports written to output/reports\n";
            }
            return 0;
        }

        browserfuzz::FuzzerEngine engine(config);
        engine.run();
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Fatal error: " << ex.what() << std::endl;
        return 1;
    }
}
