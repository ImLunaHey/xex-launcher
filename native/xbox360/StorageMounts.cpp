#include "StorageMounts.hpp"

#include <xtl.h>

#include <cstdio>
#include <cstring>

namespace {

struct RuntimeAnsiString {
    WORD length;
    WORD maximumLength;
    char* buffer;
};

extern "C" void __stdcall RtlInitAnsiString(RuntimeAnsiString* destination,
                                             const char* source);
extern "C" DWORD __stdcall ObCreateSymbolicLink(RuntimeAnsiString* linkName,
                                                  RuntimeAnsiString* deviceName);
extern "C" DWORD __stdcall ObDeleteSymbolicLink(RuntimeAnsiString* linkName);

struct MountDefinition {
    const char* alias;
    const char* device;
};

const MountDefinition kMounts[] = {
    { "Hdd1:", "\\Device\\Harddisk0\\Partition1" },
    { "Hdd:",  "\\Device\\Harddisk0\\Partition1" },
    { "Usb0:", "\\Device\\Mass0" },
    { "Usb:",  "\\Device\\Mass0" },
    { "Usb1:", "\\Device\\Mass1" },
    { "Usb2:", "\\Device\\Mass2" }
};

void LogMount(const char* message) {
    OutputDebugStringA(message);
    FILE* file = std::fopen("game:\\xex-dashboard.log", "at");
    if (file == 0) return;
    std::fputs(message, file);
    std::fclose(file);
}

bool CanEnumerate(const char* alias) {
    const std::string pattern = std::string(alias) + "\\*";
    WIN32_FIND_DATAA data;
    HANDLE handle = FindFirstFileA(pattern.c_str(), &data);
    if (handle == INVALID_HANDLE_VALUE) return false;
    FindClose(handle);
    return true;
}

bool CreateTitleAlias(const MountDefinition& mount) {
    if (CanEnumerate(mount.alias)) return true;

    char linkPath[64];
    _snprintf(linkPath, sizeof(linkPath) - 1, "\\??\\%s", mount.alias);
    linkPath[sizeof(linkPath) - 1] = '\0';

    RuntimeAnsiString linkName;
    RuntimeAnsiString deviceName;
    RtlInitAnsiString(&linkName, linkPath);
    RtlInitAnsiString(&deviceName, mount.device);

    // Only replace a link that was unusable in this title namespace.
    ObDeleteSymbolicLink(&linkName);
    const DWORD result = ObCreateSymbolicLink(&linkName, &deviceName);

    char message[180];
    const bool available = result == ERROR_SUCCESS && CanEnumerate(mount.alias);
    _snprintf(message, sizeof(message) - 1,
              "xex-dashboard: mount %s -> %s returned 0x%08lX (%s)\n",
              mount.alias, mount.device, static_cast<unsigned long>(result),
              available ? "available" : "unavailable");
    message[sizeof(message) - 1] = '\0';
    LogMount(message);
    return available;
}

void CreateSystemAlias(const MountDefinition& mount) {
    char linkPath[64];
    _snprintf(linkPath, sizeof(linkPath) - 1, "\\System??\\%s", mount.alias);
    linkPath[sizeof(linkPath) - 1] = '\0';

    RuntimeAnsiString linkName;
    RuntimeAnsiString deviceName;
    RtlInitAnsiString(&linkName, linkPath);
    RtlInitAnsiString(&deviceName, mount.device);
    const DWORD result = ObCreateSymbolicLink(&linkName, &deviceName);

    char message[180];
    _snprintf(message, sizeof(message) - 1,
              "xex-dashboard: system mount %s -> %s returned 0x%08lX\n",
              mount.alias, mount.device, static_cast<unsigned long>(result));
    message[sizeof(message) - 1] = '\0';
    LogMount(message);
}

} // namespace

namespace xexdashboard {

void MountStorageDevices() {
    for (std::size_t index = 0; index < sizeof(kMounts) / sizeof(kMounts[0]); ++index) {
        CreateTitleAlias(kMounts[index]);
        CreateSystemAlias(kMounts[index]);
    }
}

std::string ToPhysicalDevicePath(const std::string& path) {
    for (std::size_t index = 0; index < sizeof(kMounts) / sizeof(kMounts[0]); ++index) {
        const std::size_t aliasLength = std::strlen(kMounts[index].alias);
        if (path.size() < aliasLength) continue;
        if (_strnicmp(path.c_str(), kMounts[index].alias, aliasLength) != 0) continue;
        return std::string(kMounts[index].device) + path.substr(aliasLength);
    }
    return path;
}

std::vector<std::string> GetMountedStorageAliases() {
    std::vector<std::string> aliases;
    // Present one friendly name per physical device in Settings.
    const char* preferred[] = { "Hdd1:", "Usb0:", "Usb1:", "Usb2:" };
    for (std::size_t index = 0; index < sizeof(preferred) / sizeof(preferred[0]); ++index) {
        if (CanEnumerate(preferred[index])) aliases.push_back(preferred[index]);
    }
    return aliases;
}

} // namespace xexdashboard
