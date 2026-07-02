#include "generators/domato/domato_generator.h"

#include <fmt/format.h>

#include "generators/domato/domato_bridge.h"
#include "generators/domato/grammar_engine.h"
#include "generators/domato/html_id_binder.h"
#include "generators/domato/tag_registry.h"
#include "generators/mutation_engine.h"

namespace browserfuzz {

DomatoGenerator::DomatoGenerator(DomatoConfig config, uint32_t seed)
    : config_(std::move(config)), rng_(seed) {
    initialize();
}

DomatoGenerator::~DomatoGenerator() = default;

void DomatoGenerator::initialize() {
    if (initialized_) {
        return;
    }
    initialized_ = true;

    tag_registry_ = std::make_unique<TagRegistry>();
    tag_registry_->load(config_.tag_registry_path);
    id_binder_ = std::make_unique<HtmlIdBinder>(*tag_registry_);
    mutation_engine_ = std::make_unique<MutationEngine>(rng_.random_int(1, 999999));

    DomatoBridge::Config bridge_config;
    bridge_config.domato_root = config_.domato_root;
    bridge_config.python_command = config_.python_command;
    bridge_ = std::make_unique<DomatoBridge>(bridge_config);
    python_ready_ = bridge_->is_available();

    html_grammar_ = std::make_unique<GrammarEngine>();
    css_grammar_ = std::make_shared<GrammarEngine>();
    js_grammar_ = std::make_unique<GrammarEngine>();

    const auto html_rules = config_.rules_dir / "html.txt";
    const auto css_rules = config_.rules_dir / "css.txt";
    const auto js_rules = config_.rules_dir / "js.txt";

    native_ready_ = std::filesystem::exists(html_rules) &&
                    std::filesystem::exists(css_rules) &&
                    std::filesystem::exists(js_rules) &&
                    html_grammar_->parse_from_file(html_rules) == 0 &&
                    css_grammar_->parse_from_file(css_rules) == 0 &&
                    js_grammar_->parse_from_file(js_rules) == 0;

    if (native_ready_) {
        html_grammar_->add_import("cssgrammar", css_grammar_);
        js_grammar_->add_import("cssgrammar", css_grammar_);
    }
}

std::string DomatoGenerator::load_template() const {
    if (std::filesystem::exists(config_.template_path)) {
        return read_file(config_.template_path);
    }
    return read_file("data/domato/template.html");
}

std::string DomatoGenerator::build_js_function_body(const HtmlGenerationContext& ctx,
                                                    size_t num_lines) const {
    std::string js = VariablePool{}.emit_pool_init();
    js += "//beginjs\n";
    js += ctx.html_var_gen;
    if (js_grammar_) {
        js += js_grammar_->generate_code(num_lines, ctx.html_vars);
    }
    js += "\n//endjs\n";
    js += "freememory();\n";
    return js;
}

std::string DomatoGenerator::apply_template(const std::string& css,
                                            const std::string& html,
                                            const HtmlGenerationContext& ctx) const {
    std::string result = load_template();

    const auto replace_first = [](std::string& input, const std::string& from,
                                  const std::string& to) {
        const auto pos = input.find(from);
        if (pos != std::string::npos) {
            input.replace(pos, from.size(), to);
        }
    };

    replace_first(result, "<cssfuzzer>", css);
    replace_first(result, "<htmlfuzzer>", html);

    bool handler_mode = false;
    while (result.find("<jsfuzzer>") != std::string::npos) {
        const size_t lines =
            handler_mode ? config_.event_handler_js_lines : config_.main_js_lines;
        replace_first(result, "<jsfuzzer>", build_js_function_body(ctx, lines));
        handler_mode = true;
    }

    return result;
}

std::string DomatoGenerator::generate_via_python() {
    return bridge_->generate_sample();
}

std::string DomatoGenerator::generate_native() {
    HtmlGenerationContext ctx;
    std::string css;
    std::string html;
    try {
        css = css_grammar_->generate_symbol("rules");
        html = html_grammar_->generate_symbol("bodyelements");
    } catch (const std::exception&) {
        css = "/* native css fallback */ * { display: block; }";
        html = "<div><span><canvas></canvas></span></div>";
    }

    html = id_binder_->inject_ids(html, ctx);
    id_binder_->add_extra_elements(ctx, rng_, config_.extra_html_elements);
    return apply_template(css, html, ctx);
}

std::string DomatoGenerator::maybe_mutate(const std::string& sample) {
    if (!config_.enable_mutation_hybrid ||
        !rng_.random_bool(config_.mutation_hybrid_probability)) {
        return sample;
    }
    return mutation_engine_->mutate_random(sample);
}

std::string DomatoGenerator::generate() {
    std::string sample;
    if (config_.prefer_python && python_ready_) {
        try {
            sample = generate_via_python();
        } catch (const std::exception&) {
            if (native_ready_) {
                sample = generate_native();
            }
        }
    } else if (native_ready_) {
        sample = generate_native();
    } else {
        sample = generate_native();
    }
    return maybe_mutate(sample);
}

}  // namespace browserfuzz
