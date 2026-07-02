#include "generators/css_generator.h"

#include <fmt/format.h>

namespace browserfuzz {

CSSGenerator::CSSGenerator(uint32_t seed) : rng_(seed) {
    css_properties_ = {"width",       "height",      "z-index",    "opacity",
                       "transform",   "animation",   "filter",     "background",
                       "font-size",   "box-shadow",  "margin",     "padding",
                       "border",      "flex",        "grid",       "clip-path",
                       "perspective", "will-change", "overflow",   "position"};
}

std::string CSSGenerator::generate() {
    switch (rng_.random_int(0, 5)) {
        case 0:
            return wrap_html(generate_layout_stress(), "<div id='t'>test</div>");
        case 1:
            return wrap_html(generate_animation_edge_cases(),
                             "<div class='anim'>animated</div>");
        case 2:
            return wrap_html(generate_transform_extremes(),
                             "<div class='xform'>transform</div>");
        case 3:
            return wrap_html(generate_filter_chains(), "<div class='filt'>filter</div>");
        case 4:
            return wrap_html(generate_gradient_fuzzing(),
                             "<div class='grad'>gradient</div>");
        default:
            return wrap_html(generate_calc_expressions(), "<div class='calc'>calc</div>");
    }
}

std::string CSSGenerator::wrap_html(const std::string& css, const std::string& html) {
    return fmt::format(
        R"(<!DOCTYPE html>
<html><head><meta charset="utf-8"><style>{}</style></head>
<body>{}</body></html>)",
        css, html);
}

std::string CSSGenerator::generate_layout_stress() {
    return R"(#t {
  width: 2147483647px;
  height: calc(100vh * 999999);
  z-index: 2147483647;
  display: flex;
  flex-wrap: wrap;
  overflow: scroll;
})";
}

std::string CSSGenerator::generate_animation_edge_cases() {
    return R"(@keyframes spin { from { transform: rotate(0deg); } to { transform: rotate(999999deg); } }
.anim {
  animation: spin 0.00001s infinite;
  animation-direction: alternate-reverse;
  animation-fill-mode: both;
})";
}

std::string CSSGenerator::generate_transform_extremes() {
    return R"(.xform {
  transform: rotate(999999deg) scale(999999) skew(180deg) translate(999999px, 999999px);
  transform-origin: -999999px -999999px;
})";
}

std::string CSSGenerator::generate_filter_chains() {
    return R"(.filt {
  filter: blur(999999px) brightness(999999) contrast(999999) saturate(999999);
})";
}

std::string CSSGenerator::generate_gradient_fuzzing() {
    return R"(.grad {
  background: linear-gradient(0deg, #000 0%, #fff 100%) repeat 999999;
  background-size: 999999px 999999px;
})";
}

std::string CSSGenerator::generate_calc_expressions() {
    return R"(.calc {
  font-size: calc(1px * 2147483647);
  width: calc(100% + 999999px - 50%);
  box-shadow: 0 0 0 999999px rgba(0,0,0,0.5);
})";
}

}  // namespace browserfuzz
