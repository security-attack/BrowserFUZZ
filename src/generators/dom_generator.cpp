#include "generators/dom_generator.h"

#include <fmt/format.h>

namespace browserfuzz {

DOMGenerator::DOMGenerator(uint32_t seed) : rng_(seed) {
    html_tags_ = {"div",  "span",    "iframe",  "canvas", "video",  "audio",
                  "svg",  "path",    "script",  "style",  "template", "slot",
                  "object", "embed", "form",    "input",  "textarea", "select",
                  "button", "label", "table",   "tr",     "td",       "thead",
                  "tbody", "tfoot",  "img",     "picture", "source",  "track",
                  "map",   "area",   "details", "summary", "dialog",  "menu",
                  "menuitem", "marquee", "blink", "keygen", "command"};

    event_handlers_ = {
        "onclick",      "ondblclick",   "onmousedown",  "onmouseup",
        "onmousemove",  "onmouseover",  "onmouseout",   "onmouseenter",
        "onmouseleave", "onload",       "onunload",     "onbeforeunload",
        "onerror",      "onabort",      "onresize",     "onscroll",
        "onfocus",      "onblur",       "onchange",     "oninput",
        "onsubmit",     "onreset",      "onkeydown",    "onkeyup",
        "onkeypress",   "ontouchstart", "ontouchmove",  "ontouchend",
        "ontouchcancel", "onanimationstart", "onanimationend",
        "onanimationiteration", "ontransitionstart", "ontransitionend",
        "ontransitioncancel", "onwheel", "oncontextmenu", "ondrag",
        "ondrop",       "ondragover"};
}

std::string DOMGenerator::generate() {
    std::string body;
    switch (rng_.random_int(0, 8)) {
        case 0:
            body = generate_deep_nesting();
            break;
        case 1:
            body = generate_circular_references();
            break;
        case 2:
            body = generate_svg_content();
            break;
        case 3:
            body = generate_canvas_operations();
            break;
        case 4:
            body = generate_iframe_chain();
            break;
        case 5:
            body = generate_web_components();
            break;
        case 6:
            body = generate_large_attribute_count();
            break;
        default:
            body = generate_html_structure();
            break;
    }

    return fmt::format(
        R"(<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<title>BrowserFUZZ DOM Test</title>
<style>body {{ margin:0; overflow:hidden; }}</style>
</head>
<body>
{}
<script>
{}
</script>
</body>
</html>)",
        body, generate_event_handlers());
}

std::string DOMGenerator::generate_html_structure() {
    return generate_nested_elements(rng_.random_int(1, static_cast<int>(max_depth_)));
}

std::string DOMGenerator::generate_event_handlers() {
    std::string js = "try {\n";
    const int handler_count = rng_.random_int(1, 5);
    for (int i = 0; i < handler_count; ++i) {
        const auto handler = rng_.pick(event_handlers_);
        js += fmt::format(
            "document.querySelectorAll('[{}]').forEach(el => {{ el.dispatchEvent(new "
            "Event('click')); }});\n",
            handler.substr(2));
    }
    js += "} catch(e) {}\n";
    return js;
}

std::string DOMGenerator::generate_nested_elements(size_t depth) {
    if (depth == 0) {
        return fmt::format(R"(<span id="leaf{}">{}</span>)", rng_.random_int(0, 9999),
                             rng_.random_string(rng_.random_int(1, 64)));
    }

    const auto tag = rng_.pick(html_tags_);
    const auto handler = rng_.pick(event_handlers_);
    const auto attr_value = rng_.random_string(rng_.random_int(1, 128));

    return fmt::format(
        R"(<{0} {1}="{2}" data-depth="{3}">{4}</{0}>)", tag, handler, attr_value, depth,
        generate_nested_elements(depth - 1));
}

std::string DOMGenerator::generate_svg_content() {
    return fmt::format(
        R"svg(<svg width="1000" height="1000" onload="this.remove()">
<path d="{}" fill="none" stroke="black"/>
<circle cx="{}" cy="{}" r="{}"/>
</svg>)svg",
        rng_.random_string(rng_.random_int(64, 512)), rng_.random_int(-99999, 99999),
        rng_.random_int(-99999, 99999), rng_.random_int(0, 999999));
}

std::string DOMGenerator::generate_canvas_operations() {
    return R"(<canvas id="c" width="1024" height="1024"></canvas>
<script>
const c = document.getElementById('c');
const ctx = c.getContext('2d');
for (let i = 0; i < 10000; i++) {
  ctx.fillRect(i % 1024, (i * 7) % 1024, 999999, 999999);
  c.width = i;
  c.height = i;
}
</script>)";
}

std::string DOMGenerator::generate_iframe_chain() {
    const int depth = rng_.random_int(1, 8);
    std::string html = R"(<iframe id="f0" srcdoc="<body>base</body>"></iframe>)";
    for (int i = 1; i <= depth; ++i) {
        html += fmt::format(
            R"(<script>
try {{
  const f = document.getElementById('f{}');
  f.contentDocument.body.innerHTML = '<iframe id=\"f{}\" src=\"about:blank\"></iframe>';
}} catch(e) {{}}
</script>)",
            i - 1, i);
    }
    return html;
}

std::string DOMGenerator::generate_web_components() {
    return R"html(<script>
class FuzzElement extends HTMLElement {
  constructor() { super(); this.attachShadow({mode:'open'}); }
  connectedCallback() {
    this.shadowRoot.innerHTML = '<slot></slot><style>:host{display:block}</style>';
    this.remove();
  }
}
customElements.define('fuzz-el', FuzzElement);
</script>
<fuzz-el><div onclick="this.remove()">test</div></fuzz-el>)html";
}

std::string DOMGenerator::generate_circular_references() {
    return R"(<div id="a"><div id="b"></div></div>
<script>
const a = document.getElementById('a');
const b = document.getElementById('b');
a.ref = b; b.ref = a;
a.onclick = () => { a.remove(); b.dispatchEvent(new Event('click')); };
a.click();
</script>)";
}

std::string DOMGenerator::generate_deep_nesting() {
    const size_t depth =
        static_cast<size_t>(rng_.random_int(100, static_cast<int>(max_depth_)));
    return generate_nested_elements(depth);
}

std::string DOMGenerator::generate_large_attribute_count() {
    const auto tag = rng_.pick(html_tags_);
    std::string attrs;
    const int count = rng_.random_int(50, 500);
    for (int i = 0; i < count; ++i) {
        attrs += fmt::format(R"( data-a{}="{}")", i, rng_.random_string(32));
    }
    return fmt::format("<{} {}>content</{}>", tag, attrs, tag);
}

std::string DOMGenerator::generate_special_chars_attributes() {
    const auto tag = rng_.pick(html_tags_);
    const std::string special = "<>&\"'`\x00\x1f";
    return fmt::format(R"html(<{} title="{}" onclick="{}">test</{}>)html", tag,
                       special, special, tag);
}

}  // namespace browserfuzz
