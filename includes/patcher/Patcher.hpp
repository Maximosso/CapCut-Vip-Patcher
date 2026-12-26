#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <windows.h>

#include "patcher/CapCutLocator.hpp"
#include "patcher/RemoteProcess.hpp"

namespace patcher {

struct TargetOutcome {
    std::string name;
    bool applied = false;
    bool resolved = false;
    std::string detail;
    std::uintptr_t address = 0;
};

struct PatchResult {
    bool success = false;
    std::string message;
    DWORD pid = 0;
    std::uintptr_t moduleBase = 0;
    std::size_t moduleSize = 0;
    std::vector<TargetOutcome> outcomes;
    int appliedCount = 0;
    int skippedCount = 0;
    bool markerApplied = false;
    bool markerAlreadyPatched = false;

    bool alreadyPatched() const { return success && appliedCount == 0 && markerAlreadyPatched; }
};

class Patcher {
public:
    DWORD findUiProcess() const;
    bool launch(const InstallInfo& install) const;
    DWORD waitForUiProcess(int timeoutSeconds, const std::function<void(int)>& tick) const;
    PatchResult apply(DWORD pid) const;
};

}
