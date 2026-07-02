#include "runners/edge_runner.h"

namespace browserfuzz {

EdgeRunner::EdgeRunner(const LaunchConfig& config)
    : BrowserRunner([&config]() {
          LaunchConfig edge_config = config;
          edge_config.type = BrowserType::Edge;
          if (edge_config.args.empty()) {
              edge_config.args = {
                  "--no-sandbox",
                  "--disable-gpu",
                  "--disable-dev-shm-usage",
                  "--disable-extensions",
                  "--disable-background-networking",
                  "--disable-default-apps",
                  "--disable-sync",
                  "--disable-translate",
                  "--hide-scrollbars",
                  "--metrics-recording-only",
                  "--mute-audio",
                  "--no-first-run",
                  "--safebrowsing-disable-auto-update",
                  "--headless=new",
                  "--disable-blink-features=AutomationControlled",
                  R"(--js-flags=--expose-gc --max-old-space-size=512)"};
          }
          return edge_config;
      }()) {}

}  // namespace browserfuzz
