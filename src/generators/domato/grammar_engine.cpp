#include "generators/domato/grammar_engine.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <unordered_set>

#include <fmt/format.h>

#include "generators/domato/variable_pool.h"

namespace browserfuzz {

namespace {

std::string trim(const std::string& value) {
    const auto start = value.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return {};
    }
    const auto end = value.find_last_not_of(" \t\r\n");
    return value.substr(start, end - start + 1);
}

bool starts_with(const std::string& value, const std::string& prefix) {
    return value.size() >= prefix.size() &&
           value.compare(0, prefix.size(), prefix) == 0;
}

}  // namespace

GrammarEngine::GrammarEngine() : GrammarEngine(Config{}) {}

GrammarEngine::GrammarEngine(Config config) : config_(std::move(config)) {}

std::vector<int> GrammarEngine::boundary_ints() {
    return {32768,      65535,      65536,      1073741824, 536870912, 268435456,
            -1,         2147483647, -2147483648};
}

int GrammarEngine::parse_from_file(const std::filesystem::path& path) {
    if (!std::filesystem::exists(path)) {
        return 1;
    }
    definitions_dir_ = path.parent_path();
    return parse_from_string(read_file(path), definitions_dir_);
}

void GrammarEngine::add_import(const std::string& name,
                               std::shared_ptr<GrammarEngine> grammar) {
    imports_[name] = std::move(grammar);
}

bool GrammarEngine::has_symbol(const std::string& name) const {
    return creators_.find(name) != creators_.end() || !line_rules_.empty();
}

GrammarEngine::RulePart GrammarEngine::parse_tag(const std::string& token) {
    RulePart part;
    part.kind = RulePart::Kind::Tag;
    std::istringstream stream(token.substr(1, token.size() - 2));
    std::string name;
    stream >> name;
    part.is_new = starts_with(name, "new");
    if (part.is_new) {
        std::string type_name;
        stream >> type_name;
        part.tag = type_name.empty() ? name.substr(3) : type_name;
    } else {
        part.tag = name;
    }

    std::string attribute;
    while (stream >> attribute) {
        const auto eq = attribute.find('=');
        if (eq == std::string::npos) {
            if (attribute == "nonrecursive") {
                part.nonrecursive = true;
            } else if (attribute == "root=true") {
                part.is_root = true;
            }
            continue;
        }
        const auto key = attribute.substr(0, eq);
        auto value = attribute.substr(eq + 1);
        if (!value.empty() && value.front() == '"' && value.back() == '"') {
            value = value.substr(1, value.size() - 2);
        }
        if (key == "p") {
            part.probability = std::stod(value);
        } else if (key == "id") {
            part.correlation_id = std::stoi(value);
        } else {
            part.attributes[key] = value;
        }
    }
    return part;
}

std::vector<GrammarEngine::RulePart> GrammarEngine::parse_parts(
    const std::string& rhs) {
    std::vector<RulePart> parts;
    std::string current;
    for (size_t i = 0; i < rhs.size(); ++i) {
        if (rhs[i] == '<') {
            if (!current.empty()) {
                RulePart text_part;
                text_part.kind = RulePart::Kind::Text;
                text_part.text = current;
                parts.push_back(text_part);
                current.clear();
            }
            const auto end = rhs.find('>', i);
            if (end == std::string::npos) {
                break;
            }
            parts.push_back(parse_tag(rhs.substr(i, end - i + 1)));
            i = end;
        } else {
            current.push_back(rhs[i]);
        }
    }
    if (!current.empty()) {
        RulePart text_part;
        text_part.kind = RulePart::Kind::Text;
        text_part.text = current;
        parts.push_back(text_part);
    }
    return parts;
}

int GrammarEngine::parse_from_string(const std::string& content,
                                     const std::filesystem::path& base_dir) {
    std::istringstream stream(content);
    std::string line;
    while (std::getline(stream, line)) {
        line = trim(line);
        if (line.empty() || starts_with(line, "#")) {
            continue;
        }
        if (starts_with(line, "!include ")) {
            const auto include_path = base_dir / trim(line.substr(9));
            parse_from_file(include_path);
            continue;
        }
        if (starts_with(line, "!import ")) {
            continue;
        }
        if (line == "!begin lines") {
            in_line_mode_ = true;
            in_helper_mode_ = false;
            continue;
        }
        if (line == "!begin helperlines") {
            in_line_mode_ = true;
            in_helper_mode_ = true;
            continue;
        }
        if (line == "!end lines" || line == "!end helperlines") {
            in_line_mode_ = false;
            in_helper_mode_ = false;
            continue;
        }
        if (starts_with(line, "!lineguard ")) {
            config_.line_guard = trim(line.substr(11));
            continue;
        }
        if (starts_with(line, "!max_recursion ")) {
            config_.max_recursion = static_cast<size_t>(std::stoul(trim(line.substr(15))));
            continue;
        }
        if (starts_with(line, "!var_reuse_prob ")) {
            config_.var_reuse_prob = std::stod(trim(line.substr(16)));
            continue;
        }
        if (starts_with(line, "!varformat ")) {
            config_.var_format = trim(line.substr(11));
            continue;
        }
        if (starts_with(line, "!extends ")) {
            std::istringstream ext(line.substr(9));
            std::string child;
            std::string parent;
            ext >> child >> parent;
            inheritance_[child].push_back(parent);
            continue;
        }

        const auto eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        Rule rule;
        rule.symbol = trim(line.substr(0, eq));
        rule.parts = parse_parts(trim(line.substr(eq + 1)));
        rule.is_code_line = in_line_mode_;
        rule.is_helper = in_helper_mode_;

        if (rule.is_code_line) {
            if (rule.is_helper) {
                helper_line_rules_.push_back(rule);
            } else {
                line_rules_.push_back(rule);
            }
            creators_["line"].push_back(rule);
            continue;
        }

        for (const auto& part : rule.parts) {
            if (part.is_root) {
                root_symbol_ = rule.symbol;
            }
        }
        creators_[rule.symbol].push_back(rule);
        if (rule.parts.empty() ||
            std::any_of(rule.parts.begin(), rule.parts.end(),
                        [](const RulePart& p) { return p.nonrecursive; })) {
            nonrecursive_creators_[rule.symbol].push_back(rule);
        }
    }

    normalize_probabilities();
    compute_interesting_lines();
    return 0;
}

void GrammarEngine::normalize_probabilities() {
    auto build_cdf = [](const std::vector<Rule>& rules) {
        std::vector<double> cdf;
        if (rules.empty()) {
            return cdf;
        }
        double sum = 0.0;
        bool has_prob = false;
        for (const auto& rule : rules) {
            double p = -1.0;
            for (const auto& part : rule.parts) {
                if (part.probability >= 0.0) {
                    p = part.probability;
                    has_prob = true;
                    break;
                }
            }
            if (p < 0.0) {
                p = 1.0;
            }
            sum += p;
            cdf.push_back(sum);
        }
        if (!has_prob || sum <= 0.0) {
            return std::vector<double>{};
        }
        for (auto& value : cdf) {
            value /= sum;
        }
        return cdf;
    };

    for (const auto& [symbol, rules] : creators_) {
        creator_cdfs_[symbol] = build_cdf(rules);
    }
    for (const auto& [symbol, rules] : nonrecursive_creators_) {
        nonrecursive_cdfs_[symbol] = build_cdf(rules);
    }
}

void GrammarEngine::compute_interesting_lines() {
    all_line_indices_.clear();
    interesting_lines_.clear();
    for (size_t i = 0; i < line_rules_.size(); ++i) {
        all_line_indices_.push_back(i);
        for (const auto& part : line_rules_[i].parts) {
            if (part.kind == RulePart::Kind::Text || part.is_new) {
                continue;
            }
            interesting_lines_[part.tag].push_back(i);
        }
    }
}

const GrammarEngine::Rule& GrammarEngine::select_rule(const std::string& symbol,
                                                      bool force_nonrecursive) {
    const auto& source =
        force_nonrecursive && nonrecursive_creators_.count(symbol)
            ? nonrecursive_creators_.at(symbol)
            : creators_.at(symbol);
    const auto& cdf = force_nonrecursive && nonrecursive_cdfs_.count(symbol)
                          ? nonrecursive_cdfs_.at(symbol)
                          : creator_cdfs_.at(symbol);
    if (source.empty()) {
        throw std::runtime_error("No creators for symbol: " + symbol);
    }
    if (cdf.empty()) {
        return source[rng_.random_index(source.size())];
    }
    const double pick = rng_.random_int(0, 1000000) / 1000000.0;
    const auto it = std::lower_bound(cdf.begin(), cdf.end(), pick);
    const size_t index =
        static_cast<size_t>(std::distance(cdf.begin(), it));
    return source[(std::min)(index, source.size() - 1)];
}

std::string GrammarEngine::generate_builtin(const RulePart& part,
                                            GenerationContext& ctx, size_t depth,
                                            bool force_nonrecursive) {
    const auto& tag = part.tag;
    if (tag == "lt") {
        return "<";
    }
    if (tag == "gt") {
        return ">";
    }
    if (tag == "cr") {
        return "\r";
    }
    if (tag == "lf") {
        return "\n";
    }
    if (tag == "newline") {
        return expand_symbol("newline", ctx, depth + 1, force_nonrecursive);
    }
    if (tag == "boolean") {
        return rng_.random_bool() ? "true" : "false";
    }
    if (tag == "fuzzint") {
        static const std::vector<int> common = {0, 0, 0, 1, 1, -1};
        if (rng_.random_bool(0.7)) {
            return std::to_string(common[rng_.random_index(common.size())]);
        }
        return std::to_string(rng_.random_int(0, 100));
    }
    if (tag == "interestingint" || tag == "short") {
        const auto values = boundary_ints();
        return std::to_string(values[rng_.random_index(values.size())]);
    }
    if (tag == "string" || tag == "htmlsafestring" || tag == "DOMString") {
        const size_t len = part.attributes.count("min") && part.attributes.count("max")
                               ? rng_.random_int(std::stoi(part.attributes.at("min")),
                                                 std::stoi(part.attributes.at("max")))
                               : rng_.random_int(1, 32);
        return fmt::format("\"{}\"", rng_.random_string(len));
    }
    if (tag == "hex") {
        return fmt::format("{:02x}", rng_.random_int(0, 255));
    }
    if (tag == "int" || tag == "int32" || tag == "uint32" || tag == "int16" ||
        tag == "uint16" || tag == "int8" || tag == "uint8") {
        int min_val = -2147483648;
        int max_val = 2147483647;
        if (part.attributes.count("min")) {
            min_val = std::stoi(part.attributes.at("min"));
        }
        if (part.attributes.count("max")) {
            max_val = std::stoi(part.attributes.at("max"));
        }
        return std::to_string(rng_.random_int(min_val, max_val));
    }
    if (tag == "float" || tag == "double") {
        return fmt::format("{}", rng_.random_int(-1000000, 1000000) / 1000.0);
    }
    if (tag == "import") {
        const auto from = part.attributes.at("from");
        const auto symbol = part.attributes.at("symbol");
        const auto it = imports_.find(from);
        if (it != imports_.end()) {
            return it->second->generate_symbol(symbol);
        }
        return {};
    }
    if (tag == "lines") {
        const size_t count = part.attributes.count("count")
                                 ? static_cast<size_t>(std::stoi(part.attributes.at("count")))
                                 : 10;
        return generate_code(count);
    }
    return expand_symbol(tag, ctx, depth + 1, force_nonrecursive);
}

std::string GrammarEngine::expand_part(const RulePart& part, GenerationContext& ctx,
                                       size_t depth, bool force_nonrecursive,
                                       std::map<int, std::string>& correlation) {
    if (part.kind == RulePart::Kind::Text) {
        return part.text;
    }
    if (part.correlation_id >= 0 &&
        correlation.count(part.correlation_id) > 0) {
        return correlation.at(part.correlation_id);
    }

    static const std::unordered_set<std::string> builtins = {
        "lt", "gt", "cr", "lf", "newline", "boolean", "fuzzint", "interestingint",
        "short", "string", "htmlsafestring", "DOMString", "hex", "int", "int32",
        "uint32", "int16", "uint16", "int8", "uint8", "float", "double", "import",
        "lines"};

    std::string expanded;
    if (builtins.count(part.tag) > 0) {
        expanded = generate_builtin(part, ctx, depth, force_nonrecursive);
    } else if (part.is_new) {
        ++ctx.last_var;
        const auto var_name = fmt::format("var{:05d}", ctx.last_var);
        ctx.variables.add(var_name, part.tag);
        expanded = var_name;
    } else {
        expanded = ctx.variables.get_or_create(part.tag, ctx.force_var_reuse);
    }

    if (part.correlation_id >= 0) {
        correlation[part.correlation_id] = expanded;
    }
    return expanded;
}

std::string GrammarEngine::expand_rule(const Rule& rule, GenerationContext& ctx,
                                       size_t depth, bool force_nonrecursive) {
    std::map<int, std::string> correlation;
    std::string result;
    for (const auto& part : rule.parts) {
        result += expand_part(part, ctx, depth, force_nonrecursive, correlation);
    }
    if (rule.is_code_line) {
        ctx.lines.push_back(result);
    }
    return result;
}

std::string GrammarEngine::expand_symbol(const std::string& symbol,
                                         GenerationContext& ctx, size_t depth,
                                         bool force_nonrecursive) {
    if (depth >= config_.max_recursion) {
        if (!force_nonrecursive && nonrecursive_creators_.count(symbol) > 0) {
            return expand_symbol(symbol, ctx, depth, true);
        }
        throw std::runtime_error("Maximum recursion reached for " + symbol);
    }
    if (creators_.find(symbol) == creators_.end()) {
        throw std::runtime_error("Unknown symbol: " + symbol);
    }
    const auto& rule = select_rule(symbol, force_nonrecursive);
    return expand_rule(rule, ctx, depth, force_nonrecursive);
}

std::string GrammarEngine::generate_symbol(const std::string& name) {
    GenerationContext ctx;
    ctx.variables.set_reuse_probability(config_.var_reuse_prob);
    if (!name.empty()) {
        return expand_symbol(name, ctx, 0, false);
    }
    if (!root_symbol_.empty()) {
        return expand_symbol(root_symbol_, ctx, 0, false);
    }
    return {};
}

std::string GrammarEngine::generate_code(size_t num_lines,
                                         const std::vector<HtmlVariable>& initial_vars) {
    if (line_rules_.empty()) {
        return {};
    }
    GenerationContext ctx;
    ctx.variables.set_reuse_probability(config_.var_reuse_prob);
    for (const auto& var : initial_vars) {
        ctx.variables.add(var.name, var.type);
    }
    ctx.variables.add("document", "Document");
    ctx.variables.add("window", "Window");

    while (ctx.lines.size() < num_lines) {
        ctx.force_var_reuse = false;
        size_t line_index = 0;
        if (rng_.random_bool(config_.interesting_line_prob) &&
            !ctx.variables.variables().empty()) {
            std::vector<size_t> candidates;
            for (const auto& [type, _] : ctx.variables.variables()) {
                if (interesting_lines_.count(type)) {
                    const auto& indices = interesting_lines_.at(type);
                    candidates.insert(candidates.end(), indices.begin(), indices.end());
                }
            }
            if (!candidates.empty()) {
                ctx.force_var_reuse = true;
                line_index = rng_.pick(candidates);
            } else {
                line_index = rng_.pick(all_line_indices_);
            }
        } else {
            line_index = rng_.pick(all_line_indices_);
        }

        try {
            expand_rule(line_rules_[line_index], ctx, 0, false);
        } catch (const std::exception&) {
            continue;
        }
    }

    if (config_.line_guard.empty()) {
        std::ostringstream out;
        for (size_t i = 0; i < ctx.lines.size(); ++i) {
            if (i > 0) {
                out << '\n';
            }
            out << ctx.lines[i];
        }
        return out.str();
    }

    std::vector<std::string> guarded;
    guarded.reserve(ctx.lines.size());
    for (const auto& line : ctx.lines) {
        auto guarded_line = config_.line_guard;
        const auto pos = guarded_line.find("<line>");
        if (pos != std::string::npos) {
            guarded_line.replace(pos, 6, line);
        }
        guarded.push_back(guarded_line);
    }
    std::ostringstream out;
    for (size_t i = 0; i < guarded.size(); ++i) {
        if (i > 0) {
            out << '\n';
        }
        out << guarded[i];
    }
    return out.str();
}

}  // namespace browserfuzz
