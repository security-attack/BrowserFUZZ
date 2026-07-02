#pragma once

#include "runners/browser_runner.h"

namespace browserfuzz {

class FirefoxRunner : public BrowserRunner {
public:
    explicit FirefoxRunner(const LaunchConfig& config);
};

}  // namespace browserfuzz
