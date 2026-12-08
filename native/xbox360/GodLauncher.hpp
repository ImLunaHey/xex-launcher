#ifndef XEX_DASHBOARD_GOD_LAUNCHER_HPP
#define XEX_DASHBOARD_GOD_LAUNCHER_HPP

#include <string>

#include <xtl.h>

namespace xexdashboard {

// XContentLaunchImageFromFile must not run on the thread that owns D3D.
bool BeginGodLaunch(const std::string& packagePath, std::string& detail);

// Returns true only if the XContent API unexpectedly returned. A successful
// title transition normally terminates this process before that happens.
bool PollGodLaunchReturn(DWORD& result);

} // namespace xexdashboard

#endif
