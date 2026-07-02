#include "generators/input_generator.h"

#include <fmt/format.h>

namespace browserfuzz {

InputGenerator::InputGenerator(uint32_t seed) : rng_(seed) {}

std::string InputGenerator::generate() {
    switch (rng_.random_int(0, 3)) {
        case 0:
            return wrap_html(generate_xss_vectors());
        case 1:
            return wrap_html(generate_injection_vectors());
        case 2:
            return wrap_html(generate_parser_edge_cases());
        default:
            return wrap_html(generate_form_fuzzing());
    }
}

std::string InputGenerator::wrap_html(const std::string& body) {
    return fmt::format(
        R"html(<!DOCTYPE html>
<html><head><meta charset="utf-8"></head>
<body>{}</body></html>)html",
        body);
}

std::string InputGenerator::generate_xss_vectors() {
    const std::vector<std::string> vectors = {
        "<img src=x onerror=\"alert(1)\">",
        "<svg/onload=alert(1)>",
        "<iframe src=\"javascript:alert(1)\"></iframe>",
        "<script>location='javascript:alert(1)'</script>",
        "<details open ontoggle=\"alert(1)\">",
    };
    return rng_.pick(vectors);
}

std::string InputGenerator::generate_injection_vectors() {
    const std::vector<std::string> vectors = {
        R"html(<input value="\" onfocus=\"alert(1)\" autofocus>)html",
        R"html(<a href="data:text/html,<script>1</script>">link</a>)html",
        R"html(<meta http-equiv="refresh" content="0;url=javascript:alert(1)">)html",
        "<!--><script>alert(1)</script>-->",
    };
    return rng_.pick(vectors);
}

std::string InputGenerator::generate_parser_edge_cases() {
    return fmt::format(
        R"html(<div id="p{}">{}</div>
<script>
document.getElementById('p{}').innerHTML = {};
</script>)html",
        rng_.random_int(0, 999), rng_.random_string(rng_.random_int(64, 256)),
        rng_.random_int(0, 999),
        fmt::format("\"{}\"", rng_.random_string(rng_.random_int(32, 128))));
}

std::string InputGenerator::generate_form_fuzzing() {
    return R"html(<form action="javascript:alert(1)" method="post">
<input name="q" value=""><textarea name="t"></textarea>
<select name="s"><option>1</option></select>
<button type="submit">go</button>
</form>
<script>
document.forms[0].submit();
</script>)html";
}

}  // namespace browserfuzz
