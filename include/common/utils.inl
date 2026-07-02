#include "common/utils.h"

namespace browserfuzz {

template<typename T>
T Random::pick(const std::vector<T>& items) {
    if (items.empty()) {
        throw std::runtime_error("Cannot pick from empty vector");
    }
    return items[random_index(items.size())];
}

}  // namespace browserfuzz
