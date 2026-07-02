#include "generators/js_generator.h"

#include <fmt/format.h>

namespace browserfuzz {

JSGenerator::JSGenerator(uint32_t seed) : rng_(seed) {}

std::string JSGenerator::generate() {
    switch (rng_.random_int(0, 9)) {
        case 0:
            return wrap_html(generate_type_confusion());
        case 1:
            return wrap_html(generate_jit_stress());
        case 2:
            return wrap_html(generate_heap_spray());
        case 3:
            return wrap_html(generate_integer_overflow());
        case 4:
            return wrap_html(generate_prototype_pollution());
        case 5:
            return wrap_html(generate_array_manipulation());
        case 6:
            return wrap_html(generate_regex_dos());
        case 7:
            return wrap_html(generate_wasm_stress());
        case 8:
            return wrap_html(generate_async_race_conditions());
        default:
            return wrap_html(generate_object_manipulation());
    }
}

std::string JSGenerator::wrap_html(const std::string& script) {
    return fmt::format(
        R"(<!DOCTYPE html>
<html><head><meta charset="utf-8"></head>
<body><script>
{}
</script></body></html>)",
        script);
}

std::string JSGenerator::generate_type_confusion() {
    return R"(let obj = {};
obj.__proto__ = Array.prototype;
try { obj.push(1,2,3); obj.length = 0xFFFFFFFF; } catch(e) {}
let arr = new Array(10);
arr.__proto__ = Object.prototype;
try { arr[0x7FFFFFFF] = 0x41414141; } catch(e) {})";
}

std::string JSGenerator::generate_jit_stress() {
    return R"(function hot_function(x) { return x + 1; }
for (let i = 0; i < 100000; i++) hot_function(i);
try { hot_function({}); hot_function(1.5); hot_function("test"); } catch(e) {})";
}

std::string JSGenerator::generate_heap_spray() {
    return R"(let spray = [];
for (let i = 0; i < 1000; i++) {
  spray.push(new Array(1000).fill(0x41414141));
}
spray = null;)";
}

std::string JSGenerator::generate_integer_overflow() {
    return R"(const values = [
  0, -0, 1, -1, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF,
  2147483647, 2147483648, -2147483648, -2147483649,
  4294967295, 4294967296, Number.MAX_SAFE_INTEGER,
  Number.MAX_SAFE_INTEGER + 1, Number.MAX_VALUE, Number.MIN_VALUE,
  Infinity, -Infinity, NaN
];
for (const v of values) {
  try {
    let arr = new Array(v);
    arr[v - 1] = 0x41414141;
  } catch(e) {}
})";
}

std::string JSGenerator::generate_prototype_pollution() {
    return R"(Object.prototype.polluted = "pwned";
Array.prototype[0xFFFFFF] = 42;
try {
  const o = JSON.parse('{"__proto__":{"polluted":true}}');
} catch(e) {})";
}

std::string JSGenerator::generate_array_manipulation() {
    return R"(let a = [1,2,3];
Object.defineProperty(a, 'length', {writable:true, value: 0xFFFFFFFF});
try { a.sort(); a.reverse(); a.splice(-1, 999999); } catch(e) {})";
}

std::string JSGenerator::generate_object_manipulation() {
    return R"(const o = {};
for (let i = 0; i < 10000; i++) {
  o['k' + i] = { nested: i, ref: o };
}
try { delete o.k0; Object.freeze(o); o.k1 = 1; } catch(e) {})";
}

std::string JSGenerator::generate_regex_dos() {
    return R"(try {
  const re = /^(a+)+$/;
  re.test('a'.repeat(30) + '!');
} catch(e) {})";
}

std::string JSGenerator::generate_wasm_stress() {
    return R"(const bytes = new Uint8Array([
  0x00,0x61,0x73,0x6d,0x01,0x00,0x00,0x00,
  0x01,0x04,0x01,0x60,0x00,0x00,0x03,0x02,
  0x01,0x00,0x0a,0x04,0x01,0x02,0x00,0x0b
]);
try { WebAssembly.compile(bytes); } catch(e) {}
bytes[8] = 0xFF;
try { WebAssembly.compile(bytes); } catch(e) {})";
}

std::string JSGenerator::generate_async_race_conditions() {
    return R"(Promise.race([
  fetch('data:text/html,<script>1</script>'),
  new Promise(r => setTimeout(r, 0))
]).catch(() => {});
(async () => {
  for (let i = 0; i < 100; i++) {
    await Promise.resolve(i);
    document.body.innerHTML += '<div>' + i + '</div>';
  }
})();)";
}

}  // namespace browserfuzz
