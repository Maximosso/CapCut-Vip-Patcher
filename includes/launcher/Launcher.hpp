#pragma once

#include "patcher/CapCutLocator.hpp"

namespace launcher {

class Launcher {
public:
    int run();

private:
    patcher::CapCutLocator locator_;
};

}
