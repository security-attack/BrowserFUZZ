#pragma once

#include <memory>
#include <string>

namespace browserfuzz {

class GeneratorBase {
public:
    virtual ~GeneratorBase() = default;
    virtual std::string generate() = 0;
    virtual std::string name() const = 0;
};

using GeneratorPtr = std::unique_ptr<GeneratorBase>;

}  // namespace browserfuzz
