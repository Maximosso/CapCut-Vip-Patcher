#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <windows.h>

namespace patcher {

struct ModuleInfo {
    std::uintptr_t base = 0;
    std::size_t size = 0;

    bool valid() const { return base != 0 && size != 0; }
};

struct SectionInfo {
    std::string name;
    std::uint32_t rva = 0;
    std::uint32_t vsize = 0;
    std::uint32_t characteristics = 0;

    bool executable() const { return (characteristics & 0x20000000u) != 0; }
};

class RemoteProcess {
public:
    static std::vector<DWORD> findProcessIds(const std::wstring& exeName);
    static RemoteProcess open(DWORD pid);

    RemoteProcess() = default;
    ~RemoteProcess();
    RemoteProcess(RemoteProcess&& other) noexcept;
    RemoteProcess& operator=(RemoteProcess&& other) noexcept;
    RemoteProcess(const RemoteProcess&) = delete;
    RemoteProcess& operator=(const RemoteProcess&) = delete;

    bool valid() const { return handle_ != nullptr; }
    DWORD pid() const { return pid_; }

    ModuleInfo moduleInfo(const std::wstring& moduleName) const;
    std::vector<SectionInfo> sections(std::uintptr_t base) const;
    std::vector<std::uint8_t> read(std::uintptr_t address, std::size_t size) const;
    void write(std::uintptr_t address, const std::vector<std::uint8_t>& bytes, bool executable) const;

private:
    RemoteProcess(HANDLE handle, DWORD pid);

    HANDLE handle_ = nullptr;
    DWORD pid_ = 0;
};

}
