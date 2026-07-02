#include "generators/domato/html_id_binder.h"

#include <array>
#include <fmt/format.h>
#include <regex>

namespace browserfuzz {

namespace {

constexpr std::array<const char*, 40> kEventHandlers = {
    "onclick",      "onload",       "onerror",      "onfocus",      "onblur",
    "onchange",     "oninput",      "onsubmit",     "onreset",      "onkeydown",
    "onkeyup",      "onmouseenter", "onmouseleave", "onmouseover",  "onmouseout",
    "onscroll",     "onresize",     "ondblclick",   "onmousedown",  "onmouseup",
    "onanimationstart", "onanimationend", "ontransitionend", "onwheel",
    "oncontextmenu", "ondrag",      "ondrop",       "onpointerdown", "onpointerup",
    "onbeforeinput", "oncopy",      "oncut",        "onpaste",      "onselect",
    "ontouchstart", "ontouchend",   "onpointermove", "onlostpointercapture",
    "onpointercancel", "oncancel"};

}  // namespace

HtmlIdBinder::HtmlIdBinder(const TagRegistry& registry) : registry_(registry) {}

std::string HtmlIdBinder::make_id_for_tag(const std::string& tag,
                                          HtmlGenerationContext& ctx) const {
    std::string varname;
    std::string type;
    if (registry_.is_known_html_tag(tag)) {
        ++ctx.html_var_ctr;
        varname = fmt::format("htmlvar{:05d}", ctx.html_var_ctr);
        type = registry_.html_type(tag);
    } else if (registry_.is_known_svg_tag(tag)) {
        ++ctx.svg_var_ctr;
        varname = fmt::format("svgvar{:05d}", ctx.svg_var_ctr);
        type = registry_.svg_type(tag);
    } else if (registry_.is_known_mathml_tag(tag)) {
        ++ctx.mathml_var_ctr;
        varname = fmt::format("mathmlvar{:05d}", ctx.mathml_var_ctr);
        type = registry_.mathml_type(tag);
    } else {
        return {};
    }

    ctx.html_vars.push_back({varname, type, tag});
    ctx.html_var_gen += fmt::format(
        "/* newvar{{{}:{}}} */ var {} = document.getElementById(\"{}\"); "
        "//{}\n",
        varname, type, varname, varname, type);
    return varname;
}

std::string HtmlIdBinder::inject_ids(std::string html,
                                     HtmlGenerationContext& ctx) const {
    static const std::regex tag_open(R"(<([a-zA-Z][a-zA-Z0-9:-]*)\s)");
    std::string result;
    result.reserve(html.size() + html.size() / 4);

    std::sregex_iterator it(html.begin(), html.end(), tag_open);
    std::sregex_iterator end;
    size_t last = 0;
    for (; it != end; ++it) {
        const auto& match = *it;
        result.append(html, last, static_cast<size_t>(match.position()) - last);
        const std::string tag = match[1].str();
        result += match[0].str();
        const auto id = make_id_for_tag(tag, ctx);
        if (!id.empty()) {
            result += fmt::format(R"html(id="{}" )html", id);
            if (ctx.html_var_ctr % 3 == 0) {
                const auto handler = kEventHandlers[ctx.html_var_ctr % kEventHandlers.size()];
                const int handler_num = (ctx.html_var_ctr % 5) + 1;
                result += handler;
                result += fmt::format(R"html(="eventhandler{}()" )html", handler_num);
            }
        }
        last = static_cast<size_t>(match.position() + match.length());
    }
    result.append(html, last);
    return result;
}

void HtmlIdBinder::add_extra_elements(HtmlGenerationContext& ctx, Random& rng,
                                      size_t count) const {
    for (size_t i = 0; i < count; ++i) {
        const auto tag = registry_.random_html_tag(rng);
        const auto type = registry_.html_type(tag);
        ++ctx.html_var_ctr;
        const auto varname = fmt::format("htmlvar{:05d}", ctx.html_var_ctr);
        ctx.html_vars.push_back({varname, type, tag});
        ctx.html_var_gen += fmt::format(
            "/* newvar{{{}:{}}} */ var {} = document.createElement(\"{}\"); "
            "//{}\n",
            varname, type, varname, tag, type);
    }
}

}  // namespace browserfuzz
