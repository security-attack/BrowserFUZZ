#include "generators/mutation_engine.h"

#include <algorithm>
#include <cstring>

namespace browserfuzz {

namespace {

constexpr std::array<int8_t, 9> kInteresting8 = {
    -128, -1, 0, 1, 16, 32, 64, 100, 127};

constexpr std::array<int16_t, 10> kInteresting16 = {
    -32768, -129, 128, 255, 256, 512, 1000, 1024, 4096, 32767};

constexpr std::array<int32_t, 12> kInteresting32 = {
    -2147483648, -32769, 32768, 65535, 65536, 2147483647,
    -1, 0, 1, 256, 0x7FFFFFFF, 0x80000000};

}  // namespace

MutationEngine::MutationEngine(uint32_t seed) : rng_(seed) {}

void MutationEngine::load_dictionary(const std::filesystem::path& path) {
    dictionary_ = load_lines(path);
}

void MutationEngine::set_secondary_seed(const std::string& secondary) {
    secondary_seed_ = secondary;
}

std::string MutationEngine::mutate(const std::string& seed_input, Strategy strategy) {
    switch (strategy) {
        case Strategy::BIT_FLIP:
            return bit_flip(seed_input);
        case Strategy::BYTE_FLIP:
            return byte_flip(seed_input);
        case Strategy::ARITHMETIC:
            return arithmetic_mutate(seed_input);
        case Strategy::INTERESTING_8:
            return interesting_value_mutate(seed_input, 1);
        case Strategy::INTERESTING_16:
            return interesting_value_mutate(seed_input, 2);
        case Strategy::INTERESTING_32:
            return interesting_value_mutate(seed_input, 4);
        case Strategy::DICTIONARY:
            return dictionary_mutate(seed_input);
        case Strategy::SPLICE:
            return splice_mutate(seed_input);
        case Strategy::HAVOC:
            return havoc_mutate(seed_input);
        case Strategy::DOM_SPECIFIC:
            return dom_specific_mutate(seed_input);
        case Strategy::JS_SPECIFIC:
            return js_specific_mutate(seed_input);
        case Strategy::CSS_SPECIFIC:
            return css_specific_mutate(seed_input);
    }
    return seed_input;
}

std::string MutationEngine::mutate_random(const std::string& seed_input) {
    const int strategy_index = rng_.random_int(0, 11);
    return mutate(seed_input, static_cast<Strategy>(strategy_index));
}

std::string MutationEngine::bit_flip(const std::string& input) {
    if (input.empty()) {
        return input;
    }
    std::string output = input;
    const size_t index = rng_.random_index(output.size());
    const int bit = rng_.random_int(0, 7);
    output[index] = static_cast<char>(output[index] ^ (1 << bit));
    return output;
}

std::string MutationEngine::byte_flip(const std::string& input) {
    if (input.empty()) {
        return input;
    }
    std::string output = input;
    output[rng_.random_index(output.size())] =
        static_cast<char>(~output[rng_.random_index(output.size())]);
    return output;
}

std::string MutationEngine::arithmetic_mutate(const std::string& input) {
    if (input.empty()) {
        return input;
    }
    std::string output = input;
    const size_t index = rng_.random_index(output.size());
    output[index] = static_cast<char>(output[index] + rng_.random_int(-35, 35));
    return output;
}

std::string MutationEngine::interesting_value_mutate(const std::string& input,
                                                     size_t width) {
    if (input.size() < width) {
        return input;
    }
    std::string output = input;
    const size_t index = rng_.random_index(output.size() - width + 1);

    if (width == 1) {
        const int8_t value = kInteresting8[rng_.random_index(kInteresting8.size())];
        output[index] = static_cast<char>(value);
    } else if (width == 2) {
        const int16_t value =
            kInteresting16[rng_.random_index(kInteresting16.size())];
        std::memcpy(&output[index], &value, sizeof(value));
    } else {
        const int32_t value =
            kInteresting32[rng_.random_index(kInteresting32.size())];
        std::memcpy(&output[index], &value, sizeof(value));
    }
    return output;
}

std::string MutationEngine::dictionary_mutate(const std::string& input) {
    if (dictionary_.empty()) {
        return input + rng_.random_string(rng_.random_int(1, 16));
    }
    const auto token = rng_.pick(dictionary_);
    if (input.empty()) {
        return token;
    }
    const size_t pos = rng_.random_index(input.size());
    return input.substr(0, pos) + token + input.substr(pos);
}

std::string MutationEngine::splice_mutate(const std::string& input) {
    if (secondary_seed_.empty() || input.empty()) {
        return input;
    }
    const size_t pos = rng_.random_index(input.size());
    const size_t len = rng_.random_index(secondary_seed_.size());
    return input.substr(0, pos) + secondary_seed_.substr(0, len) +
           input.substr(pos);
}

std::string MutationEngine::havoc_mutate(const std::string& input) {
    std::string output = input;
    const int rounds = rng_.random_int(1, 8);
    for (int i = 0; i < rounds; ++i) {
        output = mutate(output, static_cast<Strategy>(rng_.random_int(0, 7)));
    }
    return output;
}

std::string MutationEngine::dom_specific_mutate(const std::string& input) {
    const std::vector<std::string> injections = {
        R"html(<div onclick="this.remove()">)html",
        R"html( onload="this.parentNode.removeChild(this)" )html",
        R"html(<iframe src="about:blank"></iframe>)html",
        R"html(<svg><script>/*fuzz*/</script></svg>)html",
    };
    const auto injection = rng_.pick(injections);
    if (input.find("<body>") != std::string::npos) {
        std::string output = input;
        output.replace(output.find("<body>"), 6, "<body>" + injection);
        return output;
    }
    return input + injection;
}

std::string MutationEngine::js_specific_mutate(const std::string& input) {
    return input + R"(;try{eval("this");}catch(e){};)";
}

std::string MutationEngine::css_specific_mutate(const std::string& input) {
    return input + R"(<style>*{transform:rotate(999999deg);filter:blur(99px);}</style>)";
}

}  // namespace browserfuzz
