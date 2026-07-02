#include "common/utils.h"

#include <array>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

#include <Windows.h>
#include <wincrypt.h>

#include <fmt/format.h>

namespace browserfuzz {

Random::Random(uint32_t seed) : rng_(seed) {}

int Random::random_int(int min, int max) {
    std::uniform_int_distribution<int> dist(min, max);
    return dist(rng_);
}

size_t Random::random_index(size_t max) {
    if (max == 0) {
        return 0;
    }
    std::uniform_int_distribution<size_t> dist(0, max - 1);
    return dist(rng_);
}

bool Random::random_bool(double probability) {
    std::bernoulli_distribution dist(probability);
    return dist(rng_);
}

char Random::random_char() {
    std::uniform_int_distribution<int> dist(0, 255);
    return static_cast<char>(dist(rng_));
}

std::string Random::random_string(size_t length) {
    std::string result;
    result.reserve(length);
    for (size_t i = 0; i < length; ++i) {
        result.push_back(random_char());
    }
    return result;
}

std::string sha256_hex(const std::string& input) {
    HCRYPTPROV provider = 0;
    HCRYPTHASH hash = 0;
    if (!CryptAcquireContextW(&provider, nullptr, nullptr, PROV_RSA_AES,
                              CRYPT_VERIFYCONTEXT)) {
        throw std::runtime_error("CryptAcquireContext failed");
    }

    if (!CryptCreateHash(provider, CALG_SHA_256, 0, 0, &hash)) {
        CryptReleaseContext(provider, 0);
        throw std::runtime_error("CryptCreateHash failed");
    }

    if (!CryptHashData(hash, reinterpret_cast<const BYTE*>(input.data()),
                       static_cast<DWORD>(input.size()), 0)) {
        CryptDestroyHash(hash);
        CryptReleaseContext(provider, 0);
        throw std::runtime_error("CryptHashData failed");
    }

    DWORD hash_size = 0;
    DWORD size_len = sizeof(hash_size);
    CryptGetHashParam(hash, HP_HASHSIZE, reinterpret_cast<BYTE*>(&hash_size),
                      &size_len, 0);

    std::vector<BYTE> buffer(hash_size);
    CryptGetHashParam(hash, HP_HASHVAL, buffer.data(), &hash_size, 0);

    CryptDestroyHash(hash);
    CryptReleaseContext(provider, 0);

    std::ostringstream oss;
    for (BYTE b : buffer) {
        oss << std::hex << std::setw(2) << std::setfill('0')
            << static_cast<int>(b);
    }
    return oss.str();
}

std::string read_file(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Failed to read file: " + path.string());
    }
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

void write_file(const std::filesystem::path& path, const std::string& content) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Failed to write file: " + path.string());
    }
    file.write(content.data(), static_cast<std::streamsize>(content.size()));
}

std::vector<std::string> load_lines(const std::filesystem::path& path) {
    std::vector<std::string> lines;
    if (!std::filesystem::exists(path)) {
        return lines;
    }
    std::ifstream file(path);
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (!line.empty()) {
            lines.push_back(line);
        }
    }
    return lines;
}

std::filesystem::path create_temp_directory(const std::string& prefix) {
    auto base = std::filesystem::temp_directory_path() / prefix;
    std::filesystem::create_directories(base);
    for (int attempt = 0; attempt < 100; ++attempt) {
        auto candidate = base / std::to_string(GetTickCount64() + attempt);
        if (!std::filesystem::exists(candidate)) {
            std::filesystem::create_directories(candidate);
            return candidate;
        }
    }
    throw std::runtime_error("Failed to create temp directory");
}

std::string format_duration(std::chrono::seconds duration) {
    const auto hours = duration.count() / 3600;
    const auto minutes = (duration.count() % 3600) / 60;
    const auto seconds = duration.count() % 60;
    return fmt::format("{}h {}m {}s", hours, minutes, seconds);
}

std::string format_exit_code(DWORD code) {
    static const std::array<std::pair<DWORD, const char*>, 12> kCodes = {{
        {0xC0000005, "ACCESS_VIOLATION"},
        {0xC0000017, "OUT_OF_MEMORY"},
        {0xC000001D, "ILLEGAL_INSTRUCTION"},
        {0xC0000025, "NONCONTINUABLE_EXCEPTION"},
        {0xC0000026, "INVALID_DISPOSITION"},
        {0xC000008C, "ARRAY_BOUNDS_EXCEEDED"},
        {0xC0000094, "INT_DIVIDE_BY_ZERO"},
        {0xC0000095, "INT_OVERFLOW"},
        {0xC00000FD, "STACK_OVERFLOW"},
        {0xC0000374, "HEAP_CORRUPTION"},
        {0xC0000409, "STACK_BUFFER_OVERRUN"},
        {0xC0000006, "IN_PAGE_ERROR"},
    }};

    for (const auto& [value, name] : kCodes) {
        if (value == code) {
            return fmt::format("0x{:08X} ({})", code, name);
        }
    }
    return fmt::format("0x{:08X}", code);
}

}  // namespace browserfuzz
