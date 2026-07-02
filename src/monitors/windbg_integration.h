#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>

#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace browserfuzz {

class WinDbgIntegration {
public:
    struct WindbgDebugInfo {
        std::string exception_record;
        std::string context_record;
        std::vector<std::string> disassembly;
        std::map<std::string, std::string> registers;
        std::vector<std::string> memory_dumps;
    };

    WindbgDebugInfo analyze_crash_dump(const std::filesystem::path& dump_path);

private:
    bool create_minidump(DWORD pid, const std::filesystem::path& output);
    WindbgDebugInfo parse_windbg_output(const std::string& output);
    std::string run_windbg_command(const std::filesystem::path& dump,
                                     const std::string& command);
};

}  // namespace browserfuzz
