#include <catch2/catch_test_macros.hpp>

#include "analysis/deduplicator.h"

TEST_CASE("Crash deduplication works correctly", "[deduplicator]") {
    browserfuzz::Deduplicator dedup;

    browserfuzz::CrashInfo crash1{
        .stack_trace = {"chrome.dll!blink::Node::remove+0x1234",
                        "chrome.dll!blink::EventTarget::dispatch+0x5678"}};

    browserfuzz::CrashInfo crash2{
        .stack_trace = {"chrome.dll!blink::Node::remove+0xABCD",
                        "chrome.dll!blink::EventTarget::dispatch+0xEF01"}};

    dedup.add_crash(crash1, "poc1.html");
    REQUIRE(dedup.is_duplicate(crash2));
}

TEST_CASE("Different stack traces are not duplicates", "[deduplicator]") {
    browserfuzz::Deduplicator dedup;

    browserfuzz::CrashInfo crash1{
        .stack_trace = {"chrome.dll!blink::Node::remove+0x1234"}};
    browserfuzz::CrashInfo crash2{
        .stack_trace = {"firefox.exe!js::GCThing+0x9999"}};

    dedup.add_crash(crash1, "poc1.html");
    REQUIRE_FALSE(dedup.is_duplicate(crash2));
}
