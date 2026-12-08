#ifndef XEX_DASHBOARD_RESIDENT_RUNTIME_LOADER_HPP
#define XEX_DASHBOARD_RESIDENT_RUNTIME_LOADER_HPP

#include <string>

namespace xexdashboard {

// Loads the companion as a system DLL so DashLaunch/XeUnshackle can keep it
// resident when the foreground title changes. Failure is deliberately
// non-fatal; callers must still launch the selected game.
bool EnsureResidentRuntime(std::string& detail);

} // namespace xexdashboard

#endif
