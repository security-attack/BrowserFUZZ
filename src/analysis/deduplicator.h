#pragma once

#include <filesystem>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "common/types.h"

namespace browserfuzz {

class Deduplicator {
public:
    struct CrashSignature {
        std::string hash;
        std::string crash_type;
        std::vector<std::string> stack_frames;
        size_t count{0};
        std::filesystem::path first_seen_poc;
    };

    bool is_duplicate(const CrashInfo& crash) const;
    std::string get_duplicate_id(const CrashInfo& crash) const;
    void add_crash(const CrashInfo& crash, const std::filesystem::path& poc);
    std::vector<CrashSignature> get_unique_crashes() const;

private:
    std::string compute_stack_hash(const std::vector<std::string>& stack) const;
    std::string normalize_stack_frame(const std::string& frame) const;

    mutable std::mutex mutex_;
    std::unordered_map<std::string, CrashSignature> crash_db_;
};

}  // namespace browserfuzz
