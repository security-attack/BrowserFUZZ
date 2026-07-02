#include "corpus/corpus_manager.h"

#include <algorithm>
#include <mutex>

#include "common/utils.h"
#include "corpus/minimizer.h"

namespace browserfuzz {

CorpusManager::CorpusManager(const std::filesystem::path& corpus_path)
    : corpus_path_(corpus_path),
      minimizer_(std::make_unique<Minimizer>()),
      mutation_engine_(std::make_unique<MutationEngine>()) {}

CorpusManager::~CorpusManager() = default;

void CorpusManager::load() {
    std::lock_guard lock(mutex_);
    corpus_.clear();
    if (!std::filesystem::exists(corpus_path_)) {
        std::filesystem::create_directories(corpus_path_);
        return;
    }

    for (const auto& entry :
         std::filesystem::recursive_directory_iterator(corpus_path_)) {
        if (entry.is_regular_file()) {
            corpus_.push_back(read_file(entry.path()));
        }
    }
}

void CorpusManager::add_to_corpus(const std::string& testcase,
                                size_t coverage_score) {
    std::lock_guard lock(mutex_);
    corpus_.push_back(testcase);
    coverage_map_[testcase] = coverage_score;
}

std::string CorpusManager::select_seed() {
    std::lock_guard lock(mutex_);
    if (corpus_.empty()) {
        return {};
    }
    return corpus_[rng_.random_index(corpus_.size())];
}

void CorpusManager::minimize_corpus() {
    std::lock_guard lock(mutex_);
    std::sort(corpus_.begin(), corpus_.end(),
              [this](const std::string& a, const std::string& b) {
                  return a.size() < b.size();
              });
    corpus_.erase(std::unique(corpus_.begin(), corpus_.end()), corpus_.end());
}

std::string CorpusManager::mutate_seed(const std::string& seed,
                                       MutationEngine::Strategy strategy) {
    return mutation_engine_->mutate(seed, strategy);
}

}  // namespace browserfuzz
