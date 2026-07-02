#pragma once

#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "common/utils.h"
#include "generators/domato/variable_pool.h"

namespace browserfuzz {

class GrammarEngine {
public:
    struct Config {
        size_t max_recursion{50};
        double var_reuse_prob{0.75};
        double interesting_line_prob{0.9};
        std::string line_guard{"try { <line> } catch(e) {}"};
        std::string var_format{"var%05d"};
    };

    GrammarEngine();
    explicit GrammarEngine(Config config);

    int parse_from_file(const std::filesystem::path& path);
    void add_import(const std::string& name, std::shared_ptr<GrammarEngine> grammar);

    std::string generate_symbol(const std::string& name);
    std::string generate_code(size_t num_lines,
                              const std::vector<HtmlVariable>& initial_vars = {});

    bool has_symbol(const std::string& name) const;
    const Config& config() const { return config_; }

private:
    struct RulePart {
        enum class Kind { Text, Tag };
        Kind kind{Kind::Text};
        std::string text;
        std::string tag;
        bool is_new{false};
        int correlation_id{-1};
        double probability{-1.0};
        bool nonrecursive{false};
        bool is_root{false};
        std::map<std::string, std::string> attributes;
    };

    struct Rule {
        std::string symbol;
        std::vector<RulePart> parts;
        bool is_code_line{false};
        bool is_helper{false};
    };

    struct GenerationContext {
        int last_var{0};
        std::vector<std::string> lines;
        VariablePool variables;
        std::vector<size_t> interesting_line_indices;
        bool force_var_reuse{false};
    };

    int parse_from_string(const std::string& content,
                          const std::filesystem::path& base_dir);
    std::string expand_symbol(const std::string& symbol, GenerationContext& ctx,
                              size_t depth, bool force_nonrecursive);
    std::string expand_rule(const Rule& rule, GenerationContext& ctx, size_t depth,
                           bool force_nonrecursive);
    std::string expand_part(const RulePart& part, GenerationContext& ctx,
                            size_t depth, bool force_nonrecursive,
                            std::map<int, std::string>& correlation);
    std::string generate_builtin(const RulePart& part, GenerationContext& ctx,
                                 size_t depth, bool force_nonrecursive);
    const Rule& select_rule(const std::string& symbol, bool force_nonrecursive);
    void normalize_probabilities();
    void compute_interesting_lines();
    std::vector<RulePart> parse_parts(const std::string& rhs);
    RulePart parse_tag(const std::string& token);

    static std::vector<int> boundary_ints();

    Config config_;
    std::string root_symbol_;
    std::filesystem::path definitions_dir_{"."};
    std::unordered_map<std::string, std::vector<Rule>> creators_;
    std::unordered_map<std::string, std::vector<Rule>> nonrecursive_creators_;
    std::unordered_map<std::string, std::vector<double>> creator_cdfs_;
    std::unordered_map<std::string, std::vector<double>> nonrecursive_cdfs_;
    std::unordered_map<std::string, std::vector<std::string>> inheritance_;
    std::unordered_map<std::string, std::shared_ptr<GrammarEngine>> imports_;
    std::vector<Rule> line_rules_;
    std::vector<Rule> helper_line_rules_;
    std::vector<size_t> all_line_indices_;
    std::unordered_map<std::string, std::vector<size_t>> interesting_lines_;
    bool in_line_mode_{false};
    bool in_helper_mode_{false};
    Random rng_;
};

}  // namespace browserfuzz
