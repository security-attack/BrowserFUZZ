#include "generators/domato/variable_pool.h"

#include <fmt/format.h>

namespace browserfuzz {

void VariablePool::clear() {
    variables_.clear();
    next_var_ = 0;
}

void VariablePool::add(const std::string& name, const std::string& type) {
    variables_[type].push_back(name);
    const auto parent = inheritance_.find(type);
    if (parent != inheritance_.end()) {
        variables_[parent->second].push_back(name);
    }
}

std::string VariablePool::get_or_create(const std::string& type, bool prefer_reuse) {
    const auto it = variables_.find(type);
    if (it != variables_.end() && !it->second.empty()) {
        if (prefer_reuse || rng_.random_bool(reuse_prob_) ||
            it->second.size() >= max_per_type_) {
            return rng_.pick(it->second);
        }
    }
    const std::string name = fmt::format("var{:05d}", ++next_var_);
    add(name, type);
    return name;
}

std::string VariablePool::emit_getter_setters(const std::string& var_name,
                                              const std::string& type) const {
    return fmt::format(
        "if (!{}) {{ {} = GetVariable(fuzzervars, '{}'); }} else {{ "
        "SetVariable(fuzzervars, {}, '{}'); }}\n",
        var_name, var_name, type, var_name, type);
}

std::string VariablePool::emit_pool_init() const {
    return R"(var fuzzervars = {};
SetVariable(fuzzervars, window, 'Window');
SetVariable(fuzzervars, document, 'Document');
SetVariable(fuzzervars, document.body.firstChild, 'Element');
)";
}

}  // namespace browserfuzz
