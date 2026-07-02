#include "generators/domato/tag_registry.h"

#include <fstream>
#include <vector>

#include <nlohmann/json.hpp>

#include "common/utils.h"

namespace browserfuzz {

void TagRegistry::load_defaults() {
    html_tags_ = {
        {"div", "HTMLDivElement"},   {"span", "HTMLSpanElement"},
        {"a", "HTMLAnchorElement"},  {"canvas", "HTMLCanvasElement"},
        {"video", "HTMLVideoElement"}, {"audio", "HTMLAudioElement"},
        {"iframe", "HTMLIFrameElement"}, {"input", "HTMLInputElement"},
        {"form", "HTMLFormElement"}, {"table", "HTMLTableElement"},
        {"svg", "SVGSVGElement"},    {"script", "HTMLScriptElement"},
        {"select", "HTMLSelectElement"}, {"textarea", "HTMLTextAreaElement"},
        {"button", "HTMLButtonElement"}, {"img", "HTMLImageElement"},
        {"details", "HTMLDetailsElement"}, {"dialog", "HTMLDialogElement"},
    };
    svg_tags_ = {{"svg", "SVGSVGElement"}, {"path", "SVGPathElement"},
                 {"circle", "SVGCircleElement"}, {"rect", "SVGRectElement"}};
    mathml_tags_ = {{"math", "MathMLElement"}, {"mi", "MathMLElement"},
                    {"mo", "MathMLElement"}, {"mn", "MathMLElement"}};
}

void TagRegistry::load(const std::filesystem::path& json_path) {
    load_defaults();
    if (!std::filesystem::exists(json_path)) {
        return;
    }
    std::ifstream file(json_path);
    nlohmann::json root;
    file >> root;
    if (root.contains("html")) {
        for (auto& [key, value] : root["html"].items()) {
            html_tags_[key] = value.get<std::string>();
        }
    }
    if (root.contains("svg")) {
        for (auto& [key, value] : root["svg"].items()) {
            svg_tags_[key] = value.get<std::string>();
        }
    }
    if (root.contains("mathml")) {
        for (auto& [key, value] : root["mathml"].items()) {
            mathml_tags_[key] = value.get<std::string>();
        }
    }
}

std::string TagRegistry::html_type(const std::string& tag) const {
    const auto it = html_tags_.find(tag);
    return it != html_tags_.end() ? it->second : "HTMLUnknownElement";
}

std::string TagRegistry::svg_type(const std::string& tag) const {
    const auto it = svg_tags_.find(tag);
    return it != svg_tags_.end() ? it->second : "SVGElement";
}

std::string TagRegistry::mathml_type(const std::string& tag) const {
    const auto it = mathml_tags_.find(tag);
    return it != mathml_tags_.end() ? it->second : "MathMLElement";
}

bool TagRegistry::is_known_html_tag(const std::string& tag) const {
    return html_tags_.find(tag) != html_tags_.end();
}

bool TagRegistry::is_known_svg_tag(const std::string& tag) const {
    return svg_tags_.find(tag) != svg_tags_.end();
}

bool TagRegistry::is_known_mathml_tag(const std::string& tag) const {
    return mathml_tags_.find(tag) != mathml_tags_.end();
}

std::string TagRegistry::random_html_tag(Random& rng) const {
    if (html_tags_.empty()) {
        return "div";
    }
    std::vector<std::string> tags;
    tags.reserve(html_tags_.size());
    for (const auto& [tag, _] : html_tags_) {
        tags.push_back(tag);
    }
    return rng.pick(tags);
}

std::string TagRegistry::random_html_interface(Random& rng) const {
    return html_type(random_html_tag(rng));
}

}  // namespace browserfuzz
