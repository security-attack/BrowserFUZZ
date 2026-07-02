#include <catch2/catch_test_macros.hpp>

#include "generators/css_generator.h"
#include "generators/dom_generator.h"
#include "generators/js_generator.h"

namespace {

size_t count_substring(const std::string& haystack, const std::string& needle) {
    size_t count = 0;
    size_t pos = 0;
    while ((pos = haystack.find(needle, pos)) != std::string::npos) {
        ++count;
        ++pos;
    }
    return count;
}

}  // namespace

TEST_CASE("DOM Generator creates valid HTML", "[generator]") {
    browserfuzz::DOMGenerator gen;
    const auto html = gen.generate();

    REQUIRE(html.find("<!DOCTYPE html>") != std::string::npos);
    REQUIRE(html.find("</html>") != std::string::npos);
}

TEST_CASE("DOM Generator respects max depth", "[generator]") {
    browserfuzz::DOMGenerator gen;
    gen.set_max_depth(5);
    const auto html = gen.generate();

    const size_t depth = count_substring(html, "<div");
    REQUIRE(depth <= 20);
}

TEST_CASE("JS and CSS generators produce HTML wrappers", "[generator]") {
    browserfuzz::JSGenerator js;
    browserfuzz::CSSGenerator css;

    REQUIRE(js.generate().find("<html") != std::string::npos);
    REQUIRE(css.generate().find("<html") != std::string::npos);
}
