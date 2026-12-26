#include "patcher/Patcher.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

#include "patcher/PatchCatalog.hpp"
#include "patcher/Signature.hpp"

namespace patcher {

namespace {

struct ScannedSection {
    std::string name;
    std::uint32_t rva = 0;
    std::vector<std::uint8_t> data;
};

std::string hexOffset(std::uintptr_t value) {
    std::ostringstream stream;
    stream << "0x" << std::hex << std::nouppercase << value;
    return stream.str();
}

std::vector<std::uint32_t> findBytes(const std::vector<std::uint8_t>& data,
                                     const std::vector<std::uint8_t>& needle) {
    std::vector<std::uint32_t> hits;
    if (needle.empty() || data.size() < needle.size()) {
        return hits;
    }
    auto it = data.begin();
    while (true) {
        it = std::search(it, data.end(), needle.begin(), needle.end());
        if (it == data.end()) {
            break;
        }
        hits.push_back(static_cast<std::uint32_t>(it - data.begin()));
        ++it;
    }
    return hits;
}

}

DWORD Patcher::findUiProcess() const {
    for (DWORD pid : RemoteProcess::findProcessIds(L"CapCut.exe")) {
        RemoteProcess process = RemoteProcess::open(pid);
        if (!process.valid()) {
            continue;
        }
        if (process.moduleInfo(L"VECreator.dll").valid()) {
            return pid;
        }
    }
    return 0;
}

bool Patcher::launch(const InstallInfo& install) const {
    if (install.launcherPath.empty()) {
        return false;
    }
    std::wstring commandLine = L"\"" + install.launcherPath.wstring() + L"\"";
    std::wstring workingDir = install.appsDir.wstring();
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    const BOOL ok = CreateProcessW(install.launcherPath.c_str(), commandLine.data(), nullptr,
                                   nullptr, FALSE, 0, nullptr, workingDir.c_str(), &startup, &process);
    if (!ok) {
        return false;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

DWORD Patcher::waitForUiProcess(int timeoutSeconds,
                                const std::function<void(int)>& tick) const {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeoutSeconds);
    int frame = 0;
    while (std::chrono::steady_clock::now() < deadline) {
        const DWORD pid = findUiProcess();
        if (pid != 0) {
            return pid;
        }
        if (tick) {
            tick(frame++);
        }
        Sleep(350);
    }
    return 0;
}

PatchResult Patcher::apply(DWORD pid) const {
    PatchResult result;
    result.pid = pid;
    try {
        RemoteProcess process = RemoteProcess::open(pid);
        if (!process.valid()) {
            result.message = "cannot open CapCut process";
            return result;
        }
        const ModuleInfo module = process.moduleInfo(L"VECreator.dll");
        if (!module.valid()) {
            result.message = "VECreator.dll is not loaded in the process";
            return result;
        }
        result.moduleBase = module.base;
        result.moduleSize = module.size;

        const std::vector<SectionInfo> sections = process.sections(module.base);
        std::vector<ScannedSection> execSections;
        std::vector<ScannedSection> dataSections;
        for (const SectionInfo& section : sections) {
            if (section.executable()) {
                execSections.push_back(
                    {section.name, section.rva, process.read(module.base + section.rva, section.vsize)});
            } else if (section.name == ".rdata") {
                dataSections.push_back(
                    {section.name, section.rva, process.read(module.base + section.rva, section.vsize)});
            }
        }
        if (dataSections.empty()) {
            for (const SectionInfo& section : sections) {
                if (!section.executable()) {
                    dataSections.push_back(
                        {section.name, section.rva, process.read(module.base + section.rva, section.vsize)});
                }
            }
        }

        const std::vector<PatchTarget> targets = PatchCatalog::targets();
        for (const PatchTarget& target : targets) {
            TargetOutcome outcome;
            outcome.name = target.name;
            std::uintptr_t patchAddress = 0;
            std::string unresolved = "signature not found";
            for (const std::string& signatureText : target.signatures) {
                const Signature signature = Signature::parse(signatureText);
                std::vector<std::pair<std::string, std::uint32_t>> hits;
                for (const ScannedSection& section : execSections) {
                    for (const std::size_t offset : signature.findAll(section.data)) {
                        hits.emplace_back(section.name,
                                          section.rva + static_cast<std::uint32_t>(offset));
                    }
                }
                if (hits.size() == 1) {
                    patchAddress = module.base + hits.front().second;
                    break;
                }
                if (hits.size() > 1) {
                    unresolved = "ambiguous signature";
                }
            }
            if (patchAddress == 0) {
                outcome.detail = unresolved;
                result.outcomes.push_back(outcome);
                ++result.skippedCount;
                continue;
            }
            outcome.resolved = true;
            outcome.address = patchAddress;
            process.write(patchAddress, target.patch, true);
            const std::vector<std::uint8_t> now = process.read(patchAddress, target.patch.size());
            if (now != target.patch) {
                throw std::runtime_error("verification failed for " + target.name);
            }
            outcome.applied = true;
            outcome.detail = "module+" + hexOffset(patchAddress - module.base);
            ++result.appliedCount;
            result.outcomes.push_back(outcome);
        }

        const std::string needle = PatchCatalog::markerNeedle();
        const std::string replacement = PatchCatalog::markerReplacement();
        const std::vector<std::uint8_t> needleBytes(needle.begin(), needle.end());
        const std::vector<std::uint8_t> replacementBytes(replacement.begin(), replacement.end());
        std::vector<std::pair<std::uint32_t, std::uint32_t>> needleHits;
        std::vector<std::pair<std::uint32_t, std::uint32_t>> replacementHits;
        auto scanMarker = [&](const ScannedSection& section) {
            for (const std::uint32_t offset : findBytes(section.data, needleBytes)) {
                needleHits.emplace_back(section.rva, offset);
            }
            for (const std::uint32_t offset : findBytes(section.data, replacementBytes)) {
                replacementHits.emplace_back(section.rva, offset);
            }
        };
        for (const ScannedSection& section : dataSections) {
            scanMarker(section);
        }
        if (needleHits.empty() && replacementHits.empty()) {
            for (const SectionInfo& section : sections) {
                if (section.executable()) {
                    continue;
                }
                const bool scanned = std::any_of(
                    dataSections.begin(), dataSections.end(),
                    [&section](const ScannedSection& item) { return item.name == section.name; });
                if (!scanned) {
                    scanMarker({section.name, section.rva,
                                process.read(module.base + section.rva, section.vsize)});
                }
            }
        }
        if (needleHits.size() == 1) {
            const std::uintptr_t markerAddress =
                module.base + needleHits.front().first + needleHits.front().second;
            process.write(markerAddress, replacementBytes, false);
            const std::vector<std::uint8_t> now = process.read(markerAddress, replacementBytes.size());
            if (now != replacementBytes) {
                throw std::runtime_error("resource marker verification failed");
            }
            result.markerApplied = true;
        } else if (needleHits.empty() && replacementHits.size() == 1) {
            result.markerAlreadyPatched = true;
        } else {
            result.message = "resource marker not found exactly once";
            return result;
        }

        result.success = true;
    } catch (const std::exception& error) {
        result.success = false;
        result.message = error.what();
    }
    return result;
}

}
