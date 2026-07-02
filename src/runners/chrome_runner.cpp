#include "runners/chrome_runner.h"

namespace browserfuzz {

ChromeRunner::ChromeRunner(const LaunchConfig& config)
    : BrowserRunner([&config]() {
          LaunchConfig chrome_config = config;
          chrome_config.type = BrowserType::Chrome;
          if (chrome_config.args.empty()) {
              chrome_config.args = {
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
          return chrome_config;
      }()) {}

}  // namespace browserfuzz
