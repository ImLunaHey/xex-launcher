#ifndef XEX_DASHBOARD_STORAGE_MOUNTS_HPP
#define XEX_DASHBOARD_STORAGE_MOUNTS_HPP

#include <string>
#include <vector>

namespace xexdashboard {

// Ensures the friendly names used by the scanner exist in this title's DOS
// device namespace. Existing working aliases are left untouched.
void MountStorageDevices();

// Returns only aliases that can actually enumerate a root directory.
std::vector<std::string> GetMountedStorageAliases();

// Converts a friendly mounted path to its kernel device path. Paths which do
// not use one of our aliases are returned unchanged.
std::string ToPhysicalDevicePath(const std::string& path);

} // namespace xexdashboard

#endif
