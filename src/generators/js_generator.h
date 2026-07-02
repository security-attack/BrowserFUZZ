#pragma once

#include "common/utils.h"
#include "generators/generator_base.h"

namespace browserfuzz {

class JSGenerator : public GeneratorBase {
public:
    explicit JSGenerator(uint32_t seed = std::random_device{}());

    std::string generate() override;
    std::string name() const override { return "JSGenerator"; }

private:
    std::string generate_type_confusion();
    std::string generate_jit_stress();
    std::string generate_heap_spray();
    std::string generate_integer_overflow();
    std::string generate_prototype_pollution();
    std::string generate_array_manipulation();
    std::string generate_object_manipulation();
    std::string generate_regex_dos();
    std::string generate_wasm_stress();
    std::string generate_async_race_conditions();
    std::string wrap_html(const std::string& script);

    Random rng_;
};

}  // namespace browserfuzz
