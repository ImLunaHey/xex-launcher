#ifndef XEX_DASHBOARD_SHOWCASE_LIBRARY_HPP
#define XEX_DASHBOARD_SHOWCASE_LIBRARY_HPP

#include "DashboardState.hpp"

#include <vector>

namespace xexdashboard {

// Populated visual fixture used only when game:\showcase.ini is present.
// It keeps emulator design reviews deterministic without inventing content on
// a real console whose scan legitimately returned an empty library.
std::vector<LibraryItem> BuildShowcaseLibrary();

} // namespace xexdashboard

#endif
