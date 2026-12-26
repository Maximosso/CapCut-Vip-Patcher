#pragma once

#include "patcher/PatchTarget.hpp"

#include <string>
#include <vector>

namespace patcher {

class PatchCatalog {
public:
    static std::vector<PatchTarget> targets();
    static std::string markerNeedle();
    static std::string markerReplacement();
};

}
