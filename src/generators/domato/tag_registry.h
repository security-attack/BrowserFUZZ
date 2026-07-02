#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>

namespace browserfuzz {

class TagRegistry {
public:
    void load(const std::filesystem::path& json_path);
    void load_defaults();

    std::string html_type(const std::string& tag) const;
    std::string svg_type(const std::string& tag) const;
    std::string mathml_type(const std::string& tag) const;
    bool is_known_html_tag(const std::string& tag) const;
    bool is_known_svg_tag(const std::string& tag) const;
    bool is_known_mathml_tag(const std::string& tag) const;
    std::string random_html_tag(class Random& rng) const;
    std::string random_html_interface(class Random& rng) const;

private:
    std::unordered_map<std::string, std::string> html_tags_;
    std::unordered_map<std::string, std::string> svg_tags_;
    std::unordered_map<std::string, std::string> mathml_tags_;
};

}  // namespace browserfuzz
