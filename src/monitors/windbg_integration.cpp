#include "monitors/windbg_integration.h"

#include <fstream>
#include <sstream>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <DbgHelp.h>

#include <fmt/format.h>

#include "common/logger.h"

namespace browserfuzz {

WinDbgIntegration::WindbgDebugInfo WinDbgIntegration::analyze_crash_dump(
    const std::filesystem::path& dump_path) {
    if (!std::filesystem::exists(dump_path)) {
        return {};
    }

    const std::string output = run_windbg_command(dump_path, "!analyze -v; kb; r");
    return parse_windbg_output(output);
}

bool WinDbgIntegration::create_minidump(DWORD pid,
                                        const std::filesystem::path& output) {
    HANDLE process = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (!process) {
        return false;
    }

    HANDLE file = CreateFileW(output.c_str(), GENERIC_WRITE, 0, nullptr,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        CloseHandle(process);
        return false;
    }

    MINIDUMP_EXCEPTION_INFORMATION exception_info{};
    const BOOL success =
        MiniDumpWriteDump(process, pid, file, MiniDumpWithFullMemory, nullptr,
                          nullptr, nullptr);
    CloseHandle(file);
    CloseHandle(process);
    return success == TRUE;
}

WinDbgIntegration::WindbgDebugInfo WinDbgIntegration::parse_windbg_output(
    const std::string& output) {
    WindbgDebugInfo info;
    info.exception_record = output;
    std::istringstream stream(output);
    std::string line;
    while (std::getline(stream, line)) {
        if (line.find("RetAddr") != std::string::npos ||
            line.find("!") != std::string::npos) {
            info.disassembly.push_back(line);
        }
        if (line.find('=') != std::string::npos && line.size() < 80) {
            const auto pos = line.find('=');
            info.registers[line.substr(0, pos)] = line.substr(pos + 1);
        }
    }
    return info;
}

std::string WinDbgIntegration::run_windbg_command(
    const std::filesystem::path& dump, const std::string& command) {
    const auto script_path = dump.parent_path() / "windbg_script.txt";
    {
        std::ofstream script(script_path);
        script << command << "\nq\n";
    }

    std::string windbg_path = R"(C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\windbg.exe)";
    if (!std::filesystem::exists(windbg_path)) {
        Logger::get()->warn("WinDbg not found at {}", windbg_path);
        return {};
    }

    const std::string cmdline = fmt::format(
        R"("{} -z "{}" -c "$<{}"")", windbg_path, dump.string(),
        script_path.string());

    FILE* pipe = _popen(cmdline.c_str(), "r");
    if (!pipe) {
        return {};
    }

    std::string output;
    char buffer[4096];
    while (fgets(buffer, sizeof(buffer), pipe)) {
        output += buffer;
    }
    _pclose(pipe);
    return output;
}

}  // namespace browserfuzz
