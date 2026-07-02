#pragma once

#include <Windows.h>
#include <Psapi.h>

namespace browserfuzz {

struct MemoryStats {
    size_t working_set_mb{0};
    size_t private_bytes_mb{0};
    size_t virtual_size_mb{0};
    size_t page_faults{0};
    bool oom_detected{false};
};

class MemoryMonitor {
public:
    MemoryStats get_process_memory(HANDLE process) const;
    bool is_memory_limit_exceeded(HANDLE process, size_t limit_mb) const;

private:
    PROCESS_MEMORY_COUNTERS_EX get_memory_counters(HANDLE process) const;
};

}  // namespace browserfuzz
