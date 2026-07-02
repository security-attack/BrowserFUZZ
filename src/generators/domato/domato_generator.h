#pragma once

#include <filesystem>
#include <memory>
#include <string>

#include "common/utils.h"
#include "generators/domato/variable_pool.h"
#include "generators/generator_base.h"

namespace browserfuzz {

struct DomatoConfig {
    std::filesystem::path domato_root{"data/domato"};
    std::filesystem::path rules_dir{"data/domato/rules"};
    std::filesystem::path template_path{"data/domato/template.html"};
    std::filesystem::path tag_registry_path{"data/domato/tag_registry.json"};
    std::string python_command{"python"};
    size_t main_js_lines{1000};
    size_t event_handler_js_lines{500};
    size_t extra_html_elements{5};
    int handler_run_limit{2};
    bool prefer_python{true};
    bool enable_mutation_hybrid{false};
    double mutation_hybrid_probability{0.25};
};

class DomatoGenerator : public GeneratorBase {
public:
    explicit DomatoGenerator(DomatoConfig config = {},
                             uint32_t seed = std::random_device{}());
    ~DomatoGenerator() override;

    std::string generate() override;
    std::string name() const override { return "DomatoGenerator"; }
    bool is_native_ready() const { return native_ready_; }
    bool is_python_ready() const { return python_ready_; }

private:
    void initialize();
    std::string generate_via_python();
    std::string generate_native();
    std::string load_template() const;
    std::string build_js_function_body(const HtmlGenerationContext& ctx,
                                       size_t num_lines) const;
    std::string apply_template(const std::string& css, const std::string& html,
                               const HtmlGenerationContext& ctx) const;
    std::string maybe_mutate(const std::string& sample);

    DomatoConfig config_;
    Random rng_;
    std::unique_ptr<class DomatoBridge> bridge_;
    std::unique_ptr<class GrammarEngine> html_grammar_;
    std::shared_ptr<class GrammarEngine> css_grammar_;
    std::unique_ptr<class GrammarEngine> js_grammar_;
    std::unique_ptr<class TagRegistry> tag_registry_;
    std::unique_ptr<class HtmlIdBinder> id_binder_;
    std::unique_ptr<class MutationEngine> mutation_engine_;
    bool native_ready_{false};
    bool python_ready_{false};
    bool initialized_{false};
};

}  // namespace browserfuzz
