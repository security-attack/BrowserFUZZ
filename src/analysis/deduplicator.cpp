#include "analysis/deduplicator.h"

#include <fmt/format.h>
#include <regex>

#include "common/utils.h"

namespace browserfuzz {

std::string Deduplicator::normalize_stack_frame(const std::string& frame) const {
    static const std::regex pattern(R"((.+?)!(.+?)\+0x[0-9a-fA-F]+)");
    std::smatch matches;
    if (std::regex_search(frame, matches, pattern) && matches.size() >= 3) {
        return fmt::format("{}!{}", matches[1].str(), matches[2].str());
    }
    return frame;
}

std::string Deduplicator::compute_stack_hash(
    const std::vector<std::string>& stack) const {
    std::vector<std::string> normalized;
    const size_t frame_count = (std::min)(stack.size(), size_t(8));
    normalized.reserve(frame_count);
    for (size_t i = 0; i < frame_count; ++i) {
        normalized.push_back(normalize_stack_frame(stack[i]));
    }

    std::string combined;
    for (size_t i = 0; i < normalized.size(); ++i) {
        if (i > 0) {
            combined += "|";
        }
        combined += normalized[i];
    }
    if (combined.empty()) {
        combined = "no-stack";
    }
    return sha256_hex(combined).substr(0, 16);
}

bool Deduplicator::is_duplicate(const CrashInfo& crash) const {
    std::lock_guard lock(mutex_);
    const auto hash = compute_stack_hash(crash.stack_trace);
    return crash_db_.find(hash) != crash_db_.end();
}

std::string Deduplicator::get_duplicate_id(const CrashInfo& crash) const {
    return compute_stack_hash(crash.stack_trace);
}

void Deduplicator::add_crash(const CrashInfo& crash,
                             const std::filesystem::path& poc) {
    std::lock_guard lock(mutex_);
    const auto hash = compute_stack_hash(crash.stack_trace);
    auto& signature = crash_db_[hash];
    if (signature.count == 0) {
        signature.hash = hash;
        signature.crash_type = crash.exception_type;
        signature.stack_frames = crash.stack_trace;
        signature.first_seen_poc = poc;
    }
    ++signature.count;
}

std::vector<Deduplicator::CrashSignature> Deduplicator::get_unique_crashes()
    const {
    std::lock_guard lock(mutex_);
    std::vector<CrashSignature> signatures;
    signatures.reserve(crash_db_.size());
    for (const auto& [_, signature] : crash_db_) {
        signatures.push_back(signature);
    }
    return signatures;
}

}  // namespace browserfuzz
