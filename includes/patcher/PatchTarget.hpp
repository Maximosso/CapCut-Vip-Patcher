#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace patcher {

struct PatchTarget {
    std::string name;
    std::vector<std::string> signatures;
    std::vector<std::uint8_t> patch;
};

}
