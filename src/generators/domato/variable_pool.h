#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "common/utils.h"

namespace browserfuzz {

struct HtmlVariable {
    std::string name;
    std::string type;
    std::string tag;
};

struct HtmlGenerationContext {
    std::vector<HtmlVariable> html_vars;
    std::string html_var_gen;
    int html_var_ctr{0};
    int svg_var_ctr{0};
    int mathml_var_ctr{0};
};

class VariablePool {
public:
    void clear();
    void add(const std::string& name, const std::string& type);
    std::string get_or_create(const std::string& type, bool prefer_reuse = true);
    std::string emit_getter_setters(const std::string& var_name,
                                    const std::string& type) const;
    std::string emit_pool_init() const;
    const std::unordered_map<std::string, std::vector<std::string>>& variables()
        const {
        return variables_;
    }

    void set_reuse_probability(double prob) { reuse_prob_ = prob; }
    void set_max_per_type(size_t max_count) { max_per_type_ = max_count; }

private:
    std::unordered_map<std::string, std::vector<std::string>> variables_;
    std::unordered_map<std::string, std::string> inheritance_;
    int next_var_{0};
    double reuse_prob_{0.75};
    size_t max_per_type_{5};
    Random rng_{42};
};

}  // namespace browserfuzz
