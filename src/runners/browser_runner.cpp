#include "runners/browser_runner.h"

#include <chrono>
#include <sstream>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <TlHelp32.h>

#include "common/logger.h"
#include "common/utils.h"
#include "core/config.h"
#include "monitors/memory_monitor.h"

namespace browserfuzz {

namespace {

constexpr DWORD kExceptionOutOfMemory = 0xC0000017;

std::wstring quote_arg(const std::wstring& arg) {
    if (arg.find_first_of(L" \t\"") == std::wstring::npos) {
        return arg;
    }
    std::wstring quoted = L"\"";
    for (wchar_t ch : arg) {
        if (ch == L'"') {
            quoted += L"\\\"";
        } else {
            quoted += ch;
        }
    }
    quoted += L"\"";
    return quoted;
}

std::wstring to_wide(const std::string& value) {
    if (value.empty()) {
        return L"";
    }
    const int size = MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, nullptr, 0);
    std::wstring result(size - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, result.data(), size);
    return result;
}

}  // namespace

BrowserRunner::BrowserRunner(LaunchConfig config)
    : config_(std::move(config)),
      mem_monitor_(std::make_unique<MemoryMonitor>()),
      temp_dir_(create_temp_directory("browserfuzz")) {}

BrowserRunner::~BrowserRunner() = default;

std::filesystem::path BrowserRunner::create_temp_html(const std::string& content) {
    const auto path = temp_dir_ / (sha256_hex(content).substr(0, 12) + ".html");
    write_file(path, content);
    return path;
}

std::vector<std::string> BrowserRunner::build_command_line(
    const std::filesystem::path& html_path) const {
    std::vector<std::string> args = config_.args;
    const std::string file_url = "file:///" +
                                 html_path.generic_string();
    if (config_.type == BrowserType::Firefox) {
        args.push_back(file_url);
    } else {
        args.push_back(file_url);
    }
    return args;
}

PROCESS_INFORMATION BrowserRunner::launch_browser(
    const std::filesystem::path& html_path) {
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};

    const auto args = build_command_line(html_path);
    std::wostringstream cmd;
    cmd << quote_arg(to_wide(config_.binary_path.string()));
    for (const auto& arg : args) {
        cmd << L' ' << quote_arg(to_wide(arg));
    }

    std::wstring command_line = cmd.str();
    std::vector<wchar_t> mutable_command_line(command_line.begin(),
                                              command_line.end());
    mutable_command_line.push_back(L'\0');
    if (!CreateProcessW(nullptr, mutable_command_line.data(), nullptr, nullptr,
                        FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        throw std::runtime_error("CreateProcess failed for " +
                                 config_.binary_path.string());
    }
    return pi;
}

void BrowserRunner::kill_process_tree(DWORD pid) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return;
    }

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (entry.th32ParentProcessID == pid) {
                kill_process_tree(entry.th32ProcessID);
            }
        } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);

    HANDLE process = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
    if (process) {
        TerminateProcess(process, 1);
        CloseHandle(process);
    }
}

ExecutionResult BrowserRunner::monitor_execution(PROCESS_INFORMATION& pi) {
    ExecutionResult result;
    const auto start = std::chrono::steady_clock::now();
    size_t peak_memory = 0;

    while (true) {
        const DWORD wait_result =
            WaitForSingleObject(pi.hProcess, 100);
        try {
            peak_memory =
                (std::max)(peak_memory, mem_monitor_->get_process_memory(pi.hProcess)
                                          .working_set_mb);
            if (mem_monitor_->is_memory_limit_exceeded(pi.hProcess,
                                                       config_.memory_limit_mb)) {
                kill_process_tree(pi.dwProcessId);
                result.status = ExecutionStatus::OOM;
                break;
            }
        } catch (const std::exception&) {
        }

        if (wait_result == WAIT_OBJECT_0) {
            break;
        }

        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start);
        if (elapsed.count() >= static_cast<long long>(config_.timeout_ms)) {
            kill_process_tree(pi.dwProcessId);
            result.status = ExecutionStatus::TIMEOUT;
            break;
        }
    }

    DWORD exit_code = 0;
    GetExitCodeProcess(pi.hProcess, &exit_code);
    result.exit_code = exit_code;
    result.memory_peak_mb = peak_memory;
    result.execution_time_ms = static_cast<size_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start)
            .count());

    if (result.status == ExecutionStatus::TIMEOUT) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return result;
    }

    if (exit_code == kExceptionOutOfMemory) {
        result.status = ExecutionStatus::OOM;
    } else if (exit_code >= 0x80000000 || (exit_code != 0 && exit_code != 1)) {
        result.status = ExecutionStatus::CRASH;
    } else {
        result.status = ExecutionStatus::NO_CRASH;
    }

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return result;
}

ExecutionResult BrowserRunner::execute(const std::string& testcase) {
    const auto html_path = create_temp_html(testcase);
    auto pi = launch_browser(html_path);
    return monitor_execution(pi);
}

std::unique_ptr<BrowserRunner> create_browser_runner(
    BrowserType type, const LaunchConfig& base_config,
    const std::filesystem::path& config_file) {
    LaunchConfig config = base_config;
    config.type = type;
    const auto browser_config = get_browser_config(type, config_file);
    if (!browser_config.binary_path.empty()) {
        config.binary_path = browser_config.binary_path;
    }
    if (!browser_config.args.empty()) {
        config.args = browser_config.args;
    }
    return std::make_unique<BrowserRunner>(config);
}

}  // namespace browserfuzz
