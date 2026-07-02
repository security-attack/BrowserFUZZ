#include <catch2/catch_test_macros.hpp>

#include "generators/domato/domato_generator.h"

TEST_CASE("Domato generator produces HTML output", "[domato]") {
    browserfuzz::DomatoConfig config;
    config.prefer_python = false;
    browserfuzz::DomatoGenerator generator(config);
    const auto sample = generator.generate();

    REQUIRE(sample.find("<html") != std::string::npos);
    REQUIRE(sample.find("fuzzervars") != std::string::npos);
    REQUIRE(sample.find("eventhandler") != std::string::npos);
}

TEST_CASE("Domato native grammar backend loads rules", "[domato]") {
    browserfuzz::DomatoConfig config;
    config.prefer_python = false;
    browserfuzz::DomatoGenerator generator(config);
    REQUIRE(generator.is_native_ready());
}
