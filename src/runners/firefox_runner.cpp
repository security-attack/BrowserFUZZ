#include "runners/firefox_runner.h"

#include "common/utils.h"

namespace browserfuzz {

FirefoxRunner::FirefoxRunner(const LaunchConfig& config)
    : BrowserRunner([&config]() {
          LaunchConfig firefox_config = config;
          firefox_config.type = BrowserType::Firefox;
          if (firefox_config.args.empty()) {
              const auto profile = create_temp_directory("firefox_profile");
              firefox_config.args = {"-headless", "-new-instance", "-no-remote",
                                     "-purgecaches", "-profile",
                                     profile.string()};
          }
          return firefox_config;
      }()) {}

}  // namespace browserfuzz
