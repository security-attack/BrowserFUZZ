#pragma once

#include <array>
#include <filesystem>
#include <string>
#include <vector>

#include "common/utils.h"

namespace browserfuzz {

class MutationEngine {
public:
    enum class Strategy {
        BIT_FLIP,
        BYTE_FLIP,
        ARITHMETIC,
        INTERESTING_8,
        INTERESTING_16,
        INTERESTING_32,
        DICTIONARY,
        SPLICE,
        HAVOC,
        DOM_SPECIFIC,
        JS_SPECIFIC,
        CSS_SPECIFIC
    };

    explicit MutationEngine(uint32_t seed = std::random_device{}());

    void load_dictionary(const std::filesystem::path& path);
    std::string mutate(const std::string& seed_input, Strategy strategy);
    std::string mutate_random(const std::string& seed_input);
    void set_secondary_seed(const std::string& secondary);

private:
    std::string bit_flip(const std::string& input);
    std::string byte_flip(const std::string& input);
    std::string arithmetic_mutate(const std::string& input);
    std::string interesting_value_mutate(const std::string& input, size_t width);
    std::string dictionary_mutate(const std::string& input);
    std::string splice_mutate(const std::string& input);
    std::string havoc_mutate(const std::string& input);
    std::string dom_specific_mutate(const std::string& input);
    std::string js_specific_mutate(const std::string& input);
    std::string css_specific_mutate(const std::string& input);

    Random rng_;
    std::vector<std::string> dictionary_;
    std::string secondary_seed_;
};

}  // namespace browserfuzz
