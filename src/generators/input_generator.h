#pragma once

#include "common/utils.h"
#include "generators/generator_base.h"

namespace browserfuzz {

class InputGenerator : public GeneratorBase {
public:
    explicit InputGenerator(uint32_t seed = std::random_device{}());

    std::string generate() override;
    std::string name() const override { return "InputGenerator"; }

private:
    std::string generate_xss_vectors();
    std::string generate_injection_vectors();
    std::string generate_parser_edge_cases();
    std::string generate_form_fuzzing();
    std::string wrap_html(const std::string& body);

    Random rng_;
};

}  // namespace browserfuzz
