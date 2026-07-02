#include "monitors/memory_monitor.h"

#include <Psapi.h>
#include <stdexcept>

namespace browserfuzz {

PROCESS_MEMORY_COUNTERS_EX MemoryMonitor::get_memory_counters(
    HANDLE process) const {
    PROCESS_MEMORY_COUNTERS_EX pmc{};
    pmc.cb = sizeof(pmc);
    if (!GetProcessMemoryInfo(
            process, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc),
            sizeof(pmc))) {
        throw std::runtime_error("Failed to get process memory info");
    }
    return pmc;
}

MemoryStats MemoryMonitor::get_process_memory(HANDLE process) const {
    const auto pmc = get_memory_counters(process);
    return MemoryStats{
        .working_set_mb = pmc.WorkingSetSize / (1024 * 1024),
        .private_bytes_mb = pmc.PrivateUsage / (1024 * 1024),
        .virtual_size_mb = pmc.PeakPagefileUsage / (1024 * 1024),
        .page_faults = pmc.PageFaultCount,
        .oom_detected = false,
    };
}

bool MemoryMonitor::is_memory_limit_exceeded(HANDLE process,
                                             size_t limit_mb) const {
    const auto stats = get_process_memory(process);
    return stats.working_set_mb > limit_mb;
}

}  // namespace browserfuzz
