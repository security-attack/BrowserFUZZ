#pragma once

#include "runners/browser_runner.h"

namespace browserfuzz {

class ChromeRunner : public BrowserRunner {
public:
    explicit ChromeRunner(const LaunchConfig& config);
};

}  // namespace browserfuzz
