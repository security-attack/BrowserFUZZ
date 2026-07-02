#pragma once

#include <string>
#include <vector>

#include "common/utils.h"
#include "generators/generator_base.h"

namespace browserfuzz {

class DOMGenerator : public GeneratorBase {
public:
    explicit DOMGenerator(uint32_t seed = std::random_device{}());

    std::string generate() override;
    std::string name() const override { return "DOMGenerator"; }
    void set_max_depth(size_t depth) { max_depth_ = depth; }

private:
    std::string generate_html_structure();
    std::string generate_event_handlers();
    std::string generate_nested_elements(size_t depth);
    std::string generate_svg_content();
    std::string generate_canvas_operations();
    std::string generate_iframe_chain();
    std::string generate_web_components();
    std::string generate_circular_references();
    std::string generate_deep_nesting();
    std::string generate_large_attribute_count();
    std::string generate_special_chars_attributes();

    Random rng_;
    size_t max_depth_{100};
    std::vector<std::string> html_tags_;
    std::vector<std::string> event_handlers_;
};

}  // namespace browserfuzz
