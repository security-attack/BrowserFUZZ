#include "corpus/minimizer.h"

#include <functional>
#include <regex>
#include <sstream>
#include <vector>

namespace browserfuzz {

bool Minimizer::still_crashes(const std::string& candidate,
                              BrowserRunner& runner,
                              const CrashInfo& original) const {
    const auto result = runner.execute(candidate);
    if (result.status != ExecutionStatus::CRASH) {
        return false;
    }
    return result.exit_code == original.exit_code;
}

std::string Minimizer::remove_lines(const std::string& html) const {
    std::istringstream input(html);
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(input, line)) {
        lines.push_back(line);
    }
    if (lines.size() <= 1) {
        return html;
    }
    lines.resize(lines.size() / 2);
    std::ostringstream output;
    for (const auto& item : lines) {
        output << item << '\n';
    }
    return output.str();
}

std::string Minimizer::remove_tags(const std::string& html) const {
    static const std::regex tag_pattern(R"(</?[a-zA-Z0-9:-]+[^>]*>)");
    return std::regex_replace(html, tag_pattern, "");
}

std::string Minimizer::remove_attributes(const std::string& html) const {
    static const std::regex attr_pattern(R"(\s+[a-zA-Z_:][-a-zA-Z0-9_:.]*="[^"]*")");
    return std::regex_replace(html, attr_pattern, "");
}

std::string Minimizer::remove_whitespace(const std::string& html) const {
    static const std::regex whitespace(R"(\s+)");
    return std::regex_replace(html, whitespace, " ");
}

std::string Minimizer::minimize(const std::string& testcase,
                                BrowserRunner& runner,
                                const CrashInfo& original_crash) {
    std::string current = testcase;
    const std::vector<std::function<std::string(const std::string&)>> steps = {
        [this](const std::string& value) { return remove_whitespace(value); },
        [this](const std::string& value) { return remove_attributes(value); },
        [this](const std::string& value) { return remove_lines(value); },
        [this](const std::string& value) { return remove_tags(value); },
    };

    for (const auto& step : steps) {
        const auto candidate = step(current);
        if (candidate.size() < current.size() &&
            still_crashes(candidate, runner, original_crash)) {
            current = candidate;
        }
    }
    return current;
}

}  // namespace browserfuzz
