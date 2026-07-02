#pragma once

#include "runners/browser_runner.h"

namespace browserfuzz {

class EdgeRunner : public BrowserRunner {
public:
    explicit EdgeRunner(const LaunchConfig& config);
};

}  // namespace browserfuzz
