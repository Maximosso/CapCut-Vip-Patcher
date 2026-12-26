#include "patcher/RemoteProcess.hpp"

#include <cwchar>
#include <stdexcept>
#include <string>

#include <tlhelp32.h>

namespace patcher {

namespace {

constexpr DWORD kProcessAccess =
    PROCESS_VM_OPERATION | PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_QUERY_INFORMATION;

}

RemoteProcess::RemoteProcess(HANDLE handle, DWORD pid) : handle_(handle), pid_(pid) {}

RemoteProcess::~RemoteProcess() {
    if (handle_) {
        CloseHandle(handle_);
    }
}

RemoteProcess::RemoteProcess(RemoteProcess&& other) noexcept
    : handle_(other.handle_), pid_(other.pid_) {
    other.handle_ = nullptr;
    other.pid_ = 0;
}

RemoteProcess& RemoteProcess::operator=(RemoteProcess&& other) noexcept {
    if (this != &other) {
        if (handle_) {
            CloseHandle(handle_);
        }
        handle_ = other.handle_;
        pid_ = other.pid_;
        other.handle_ = nullptr;
        other.pid_ = 0;
    }
    return *this;
}

std::vector<DWORD> RemoteProcess::findProcessIds(const std::wstring& exeName) {
    std::vector<DWORD> pids;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) {
        return pids;
    }
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (Process32FirstW(snap, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, exeName.c_str()) == 0) {
                pids.push_back(entry.th32ProcessID);
            }
        } while (Process32NextW(snap, &entry));
    }
    CloseHandle(snap);
    return pids;
}

RemoteProcess RemoteProcess::open(DWORD pid) {
    HANDLE handle = OpenProcess(kProcessAccess, FALSE, pid);
    return RemoteProcess(handle, pid);
}

ModuleInfo RemoteProcess::moduleInfo(const std::wstring& moduleName) const {
    ModuleInfo info;
    if (!valid()) {
        return info;
    }
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid_);
    if (snap == INVALID_HANDLE_VALUE) {
        return info;
    }
    MODULEENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (Module32FirstW(snap, &entry)) {
        do {
            if (_wcsicmp(entry.szModule, moduleName.c_str()) == 0) {
                info.base = reinterpret_cast<std::uintptr_t>(entry.modBaseAddr);
                info.size = entry.modBaseSize;
                break;
            }
        } while (Module32NextW(snap, &entry));
    }
    CloseHandle(snap);
    return info;
}

std::vector<std::uint8_t> RemoteProcess::read(std::uintptr_t address, std::size_t size) const {
    if (!valid()) {
        throw std::runtime_error("process handle is not open");
    }
    std::vector<std::uint8_t> out(size);
    std::size_t pos = 0;
    constexpr std::size_t kChunk = 4 * 1024 * 1024;
    while (pos < size) {
        const std::size_t count = (size - pos < kChunk) ? (size - pos) : kChunk;
        SIZE_T got = 0;
        if (!ReadProcessMemory(handle_, reinterpret_cast<LPCVOID>(address + pos), out.data() + pos,
                               count, &got) ||
            got == 0) {
            throw std::runtime_error("ReadProcessMemory failed at " + std::to_string(address + pos));
        }
        pos += got;
    }
    return out;
}

void RemoteProcess::write(std::uintptr_t address, const std::vector<std::uint8_t>& bytes,
                          bool executable) const {
    if (!valid()) {
        throw std::runtime_error("process handle is not open");
    }
    DWORD oldProtect = 0;
    const DWORD newProtect = executable ? PAGE_EXECUTE_READWRITE : PAGE_READWRITE;
    if (!VirtualProtectEx(handle_, reinterpret_cast<LPVOID>(address), bytes.size(), newProtect,
                          &oldProtect)) {
        throw std::runtime_error("VirtualProtectEx failed at " + std::to_string(address));
    }
    SIZE_T written = 0;
    const BOOL ok = WriteProcessMemory(handle_, reinterpret_cast<LPVOID>(address), bytes.data(),
                                       bytes.size(), &written);
    DWORD ignored = 0;
    VirtualProtectEx(handle_, reinterpret_cast<LPVOID>(address), bytes.size(), oldProtect, &ignored);
    if (!ok || written != bytes.size()) {
        throw std::runtime_error("WriteProcessMemory failed at " + std::to_string(address));
    }
    if (executable) {
        FlushInstructionCache(handle_, reinterpret_cast<LPCVOID>(address), bytes.size());
    }
}

std::vector<SectionInfo> RemoteProcess::sections(std::uintptr_t base) const {
    std::vector<SectionInfo> result;
    const std::vector<std::uint8_t> dos = read(base, 0x40);
    if (dos[0] != 'M' || dos[1] != 'Z') {
        throw std::runtime_error("module has no MZ header");
    }
    const std::uint32_t peOffset =
        static_cast<std::uint32_t>(dos[0x3c]) | (static_cast<std::uint32_t>(dos[0x3d]) << 8) |
        (static_cast<std::uint32_t>(dos[0x3e]) << 16) | (static_cast<std::uint32_t>(dos[0x3f]) << 24);
    const std::vector<std::uint8_t> header = read(base + peOffset, 0x108);
    if (header[0] != 'P' || header[1] != 'E' || header[2] != 0 || header[3] != 0) {
        throw std::runtime_error("module has no PE header");
    }
    const std::uint16_t sectionCount =
        static_cast<std::uint16_t>(header[6] | (header[7] << 8));
    const std::uint16_t optionalSize =
        static_cast<std::uint16_t>(header[20] | (header[21] << 8));
    const std::size_t tableOffset = 24u + optionalSize;
    const std::size_t tableSize = static_cast<std::size_t>(sectionCount) * 40u;
    std::vector<std::uint8_t> table;
    if (peOffset + tableOffset + tableSize > 0x108) {
        table = read(base + peOffset + tableOffset, tableSize);
    } else {
        table.assign(header.begin() + static_cast<std::ptrdiff_t>(tableOffset),
                     header.begin() + static_cast<std::ptrdiff_t>(tableOffset + tableSize));
    }
    for (std::uint16_t i = 0; i < sectionCount; ++i) {
        const std::uint8_t* entry = table.data() + static_cast<std::size_t>(i) * 40u;
        SectionInfo info;
        for (std::size_t c = 0; c < 8 && entry[c] != 0; ++c) {
            info.name.push_back(static_cast<char>(entry[c]));
        }
        auto dwordAt = [entry](std::size_t offset) {
            return static_cast<std::uint32_t>(entry[offset]) |
                   (static_cast<std::uint32_t>(entry[offset + 1]) << 8) |
                   (static_cast<std::uint32_t>(entry[offset + 2]) << 16) |
                   (static_cast<std::uint32_t>(entry[offset + 3]) << 24);
        };
        info.vsize = dwordAt(8);
        info.rva = dwordAt(12);
        info.characteristics = dwordAt(36);
        if (info.vsize != 0 && info.rva != 0) {
            result.push_back(info);
        }
    }
    return result;
}

}
