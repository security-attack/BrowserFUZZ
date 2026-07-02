#pragma once

#include "common/utils.h"
#include "generators/generator_base.h"

namespace browserfuzz {

class CSSGenerator : public GeneratorBase {
public:
    explicit CSSGenerator(uint32_t seed = std::random_device{}());

    std::string generate() override;
    std::string name() const override { return "CSSGenerator"; }

private:
    std::string generate_layout_stress();
    std::string generate_animation_edge_cases();
    std::string generate_transform_extremes();
    std::string generate_filter_chains();
    std::string generate_gradient_fuzzing();
    std::string generate_calc_expressions();
    std::string wrap_html(const std::string& css, const std::string& html);

    Random rng_;
    std::vector<std::string> css_properties_;
};

}  // namespace browserfuzz
