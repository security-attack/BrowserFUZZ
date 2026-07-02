#include "generators/domato/domato_bridge.h"

#include <cstdio>
#include <sstream>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <fmt/format.h>

#include "common/logger.h"
#include "common/utils.h"

namespace browserfuzz {

DomatoBridge::DomatoBridge(Config config) : config_(std::move(config)) {}

std::filesystem::path DomatoBridge::find_python_script() const {
    const auto script = config_.domato_root / "generator.py";
    if (std::filesystem::exists(script)) {
        return script;
    }
    return {};
}

bool DomatoBridge::is_available() const {
    if (availability_checked_) {
        return available_;
    }
    availability_checked_ = true;
    const auto script = find_python_script();
    if (script.empty()) {
        available_ = false;
        return false;
    }

    const std::string cmd =
        fmt::format("{} \"{}\" --help", config_.python_command, script.string());
    FILE* pipe = _popen(cmd.c_str(), "r");
    if (!pipe) {
        available_ = false;
        return false;
    }
    char buffer[256];
    std::string output;
    while (fgets(buffer, sizeof(buffer), pipe)) {
        output += buffer;
    }
    const int code = _pclose(pipe);
    available_ = code == 0 || output.find("DOMATO") != std::string::npos;
    return available_;
}

std::string DomatoBridge::run_python_generator(
    const std::filesystem::path& output_file) const {
    const auto script = find_python_script();
    const auto template_path = config_.domato_root / "template.html";
    const std::string cmd = fmt::format(
        R"({} "{}" -f "{}" -t "{}")", config_.python_command, script.string(),
        output_file.string(), template_path.string());

    FILE* pipe = _popen(cmd.c_str(), "r");
    if (!pipe) {
        throw std::runtime_error("Failed to launch Domato Python generator");
    }
    char buffer[4096];
    while (fgets(buffer, sizeof(buffer), pipe)) {
        Logger::get()->debug("domato: {}", buffer);
    }
    const int code = _pclose(pipe);
    if (code != 0 || !std::filesystem::exists(output_file)) {
        throw std::runtime_error("Domato Python generator failed");
    }
    return read_file(output_file);
}

std::string DomatoBridge::generate_sample() const {
    const auto temp_file =
        std::filesystem::temp_directory_path() /
        fmt::format("browserfuzz_domato_{}.html", GetTickCount64());
    const auto sample = run_python_generator(temp_file);
    std::filesystem::remove(temp_file);
    return sample;
}

}  // namespace browserfuzz
