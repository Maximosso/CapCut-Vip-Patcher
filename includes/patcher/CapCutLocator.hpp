#pragma once

#include <filesystem>
#include <string>

namespace patcher {

struct InstallInfo {
    std::filesystem::path appsDir;
    std::wstring version;
    std::filesystem::path appDir;
    std::filesystem::path dllPath;
    std::filesystem::path launcherPath;

    bool valid() const { return !version.empty() && !appDir.empty() && std::filesystem::exists(dllPath); }
};

class CapCutLocator {
public:
    InstallInfo locate() const;

private:
    std::filesystem::path localAppData() const;
    std::wstring readCurrentVersion(const std::filesystem::path& appsDir) const;
    std::wstring pickInstalledVersion(const std::filesystem::path& appsDir) const;
};

}
