#include "patcher/CapCutLocator.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <string>
#include <vector>

#include <windows.h>

namespace patcher {

std::filesystem::path CapCutLocator::localAppData() const {
    wchar_t buffer[MAX_PATH * 4]{};
    const DWORD size = GetEnvironmentVariableW(L"LOCALAPPDATA", buffer, MAX_PATH * 4);
    if (size > 0) {
        return std::filesystem::path(buffer);
    }
    wchar_t profile[MAX_PATH * 4]{};
    const DWORD profileSize = GetEnvironmentVariableW(L"USERPROFILE", profile, MAX_PATH * 4);
    if (profileSize > 0) {
        return std::filesystem::path(profile) / L"AppData" / L"Local";
    }
    return {};
}

std::wstring CapCutLocator::readCurrentVersion(const std::filesystem::path& appsDir) const {
    std::ifstream file(appsDir / L"Configure.ini");
    if (!file) {
        return {};
    }
    std::string line;
    while (std::getline(file, line)) {
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        std::string key = line.substr(0, equals);
        key.erase(std::remove_if(key.begin(), key.end(),
                                 [](unsigned char c) { return std::isspace(c) != 0; }),
                  key.end());
        if (key != "current_version") {
            continue;
        }
        std::string value = line.substr(equals + 1);
        while (!value.empty() && (value.back() == '\r' || value.back() == '\n' || value.back() == ' ' ||
                                  value.back() == '\t')) {
            value.pop_back();
        }
        while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) {
            value.erase(value.begin());
        }
        return std::wstring(value.begin(), value.end());
    }
    return {};
}

std::wstring CapCutLocator::pickInstalledVersion(const std::filesystem::path& appsDir) const {
    std::vector<std::wstring> versions;
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(appsDir, ec)) {
        if (!entry.is_directory(ec)) {
            continue;
        }
        if (!std::filesystem::exists(entry.path() / L"VECreator.dll", ec)) {
            continue;
        }
        versions.push_back(entry.path().filename().wstring());
    }
    if (versions.empty()) {
        return {};
    }
    std::sort(versions.begin(), versions.end());
    return versions.back();
}

InstallInfo CapCutLocator::locate() const {
    InstallInfo info;
    const std::filesystem::path base = localAppData();
    if (base.empty()) {
        return info;
    }
    info.appsDir = base / L"CapCut" / L"Apps";
    std::error_code ec;
    if (!std::filesystem::is_directory(info.appsDir, ec)) {
        return info;
    }
    std::wstring version = readCurrentVersion(info.appsDir);
    if (version.empty() || !std::filesystem::exists(info.appsDir / version / L"VECreator.dll", ec)) {
        version = pickInstalledVersion(info.appsDir);
    }
    if (version.empty()) {
        return info;
    }
    info.version = version;
    info.appDir = info.appsDir / version;
    info.dllPath = info.appDir / L"VECreator.dll";
    const std::filesystem::path topLauncher = info.appsDir / L"CapCut.exe";
    if (std::filesystem::exists(topLauncher, ec)) {
        info.launcherPath = topLauncher;
    } else {
        info.launcherPath = info.appDir / L"CapCut.exe";
    }
    return info;
}

}
