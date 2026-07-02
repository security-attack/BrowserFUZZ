#pragma once

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

namespace browserfuzz {

class Random {
public:
    explicit Random(uint32_t seed = std::random_device{}());

    int random_int(int min, int max);
    size_t random_index(size_t max);
    bool random_bool(double probability = 0.5);
    char random_char();
    std::string random_string(size_t length);
    template<typename T>
    T pick(const std::vector<T>& items);

private:
    std::mt19937 rng_;
};

std::string sha256_hex(const std::string& input);
std::string read_file(const std::filesystem::path& path);
void write_file(const std::filesystem::path& path, const std::string& content);
std::vector<std::string> load_lines(const std::filesystem::path& path);
std::filesystem::path create_temp_directory(const std::string& prefix);
std::string format_duration(std::chrono::seconds duration);
std::string format_exit_code(DWORD code);

}  // namespace browserfuzz

#include "utils.inl"
