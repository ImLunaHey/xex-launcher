#ifndef XEX_DASHBOARD_TITLE_FINGERPRINT_HPP
#define XEX_DASHBOARD_TITLE_FINGERPRINT_HPP

#include <xtl.h>

typedef void (*RuntimeLogFunction)(const char* message);

// Logs a version/build fingerprint for the executable currently owned by the
// foreground title. Returns false while the kernel has not published a valid
// executable module entry yet, allowing the monitor to retry after a handoff.
bool LogActiveTitleFingerprint(DWORD observedTitleId, RuntimeLogFunction log);

#endif
