#pragma once

#include <string>

#include "generators/domato/tag_registry.h"
#include "generators/domato/variable_pool.h"

namespace browserfuzz {

class HtmlIdBinder {
public:
    explicit HtmlIdBinder(const TagRegistry& registry);

    std::string inject_ids(std::string html, HtmlGenerationContext& ctx) const;
    void add_extra_elements(HtmlGenerationContext& ctx, Random& rng,
                            size_t count = 5) const;

private:
    std::string make_id_for_tag(const std::string& tag, HtmlGenerationContext& ctx) const;

    const TagRegistry& registry_;
};

}  // namespace browserfuzz
