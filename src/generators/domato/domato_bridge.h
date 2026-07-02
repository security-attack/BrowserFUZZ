#pragma once

#include <filesystem>
#include <string>

namespace browserfuzz {

class DomatoBridge {
public:
    struct Config {
        std::filesystem::path domato_root{"data/domato"};
        std::string python_command{"python"};
        size_t timeout_seconds{120};
    };

    explicit DomatoBridge(Config config = {});

    bool is_available() const;
    std::string generate_sample() const;

private:
    std::filesystem::path find_python_script() const;
    std::string run_python_generator(const std::filesystem::path& output_file) const;

    Config config_;
    mutable bool availability_checked_{false};
    mutable bool available_{false};
};

}  // namespace browserfuzz
