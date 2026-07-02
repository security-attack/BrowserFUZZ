#pragma once

#include <filesystem>
#include <memory>
#include <mutex>
#include <string>

#include "common/utils.h"
#include <unordered_map>
#include <vector>

#include "generators/mutation_engine.h"

namespace browserfuzz {

class Minimizer;

class CorpusManager {
public:
    explicit CorpusManager(const std::filesystem::path& corpus_path);
    ~CorpusManager();

    void load();
    void add_to_corpus(const std::string& testcase, size_t coverage_score = 0);
    std::string select_seed();
    void minimize_corpus();
    size_t size() const { return corpus_.size(); }

    std::string mutate_seed(const std::string& seed,
                            MutationEngine::Strategy strategy);

private:
    std::filesystem::path corpus_path_;
    std::vector<std::string> corpus_;
    std::unordered_map<std::string, size_t> coverage_map_;
    std::unique_ptr<Minimizer> minimizer_;
    std::unique_ptr<MutationEngine> mutation_engine_;
    mutable std::mutex mutex_;
    Random rng_;
};

}  // namespace browserfuzz
