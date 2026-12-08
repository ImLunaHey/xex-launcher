#include <xtl.h>

#include <cstdio>

#include "TitleFingerprint.hpp"

extern "C" DWORD __stdcall ExCreateThread(HANDLE* threadHandle,
                                            DWORD stackSize,
                                            DWORD* threadId,
                                            void* apiThreadStartup,
                                            DWORD (WINAPI* startAddress)(void*),
                                            void* parameter,
                                            DWORD creationFlags);
extern "C" void __cdecl XapiThreadStartup(void (__cdecl* startRoutine)(void*),
                                            void* context,
                                            DWORD exitCode);

namespace {

const DWORD kHalo3TitleId = 0x4D5307E6UL;
const DWORD kPollIntervalMs = 250;
const DWORD kNotifyDelayMs = 3000;
const DWORD kHeartbeatIntervalMs = 5000;
const DWORD kXamGetCurrentTitleIdOrdinal = 463;
const DWORD kXNotifyQueueUiOrdinal = 656;

typedef DWORD (__cdecl* XamGetCurrentTitleIdFunction)();
typedef void (__cdecl* XNotifyQueueUiFunction)(int type,
                                               DWORD userIndex,
                                               ULONGLONG priority,
                                               PWCHAR text,
                                               void* context);

volatile bool gRunning = true;
volatile bool gThreadStopped = false;
HANDLE gMonitorThread = 0;
WCHAR gNotificationText[] = L"RetroAchievements runtime active";

void RuntimeLog(const char* message) {
    OutputDebugStringA(message);
    FILE* file = std::fopen("Usb:\\xex-dashboard-runtime.log", "at");
    if (file == 0) file = std::fopen("Hdd1:\\xex-dashboard-runtime.log", "at");
    if (file == 0) return;
    std::fputs(message, file);
    std::fclose(file);
}

DWORD WINAPI MonitorActiveTitle(void*) {
    RuntimeLog("xex-dashboard-runtime: resident monitor started\n");

    HMODULE xam = GetModuleHandle("xam.xex");
    XamGetCurrentTitleIdFunction getCurrentTitleId = xam == 0 ? 0 :
        reinterpret_cast<XamGetCurrentTitleIdFunction>(
            GetProcAddress(xam, reinterpret_cast<const char*>(kXamGetCurrentTitleIdOrdinal)));
    XNotifyQueueUiFunction notify = xam == 0 ? 0 :
        reinterpret_cast<XNotifyQueueUiFunction>(
            GetProcAddress(xam, reinterpret_cast<const char*>(kXNotifyQueueUiOrdinal)));

    char exportMessage[200];
    _snprintf(exportMessage, sizeof(exportMessage) - 1,
              "xex-dashboard-runtime: xam=%p titleExport=%p notifyExport=%p\n",
              xam, getCurrentTitleId, notify);
    exportMessage[sizeof(exportMessage) - 1] = '\0';
    RuntimeLog(exportMessage);

    if (getCurrentTitleId == 0 || notify == 0) {
        RuntimeLog("xex-dashboard-runtime: required XAM exports were not resolved\n");
        gThreadStopped = true;
        return 1;
    }

    bool haloActive = false;
    bool shownForThisLaunch = false;
    DWORD haloDetectedAt = 0;
    DWORD lastLoggedTitleId = 0xFFFFFFFFUL;
    DWORD lastHeartbeatAt = GetTickCount();
    unsigned int fingerprintAttempts = 0;
    bool fingerprintPending = false;

    while (gRunning) {
        const DWORD titleId = getCurrentTitleId();
        const DWORD now = GetTickCount();

        if (titleId != lastLoggedTitleId) {
            char titleMessage[120];
            _snprintf(titleMessage, sizeof(titleMessage) - 1,
                      "xex-dashboard-runtime: active title changed to 0x%08lX\n",
                      static_cast<unsigned long>(titleId));
            titleMessage[sizeof(titleMessage) - 1] = '\0';
            RuntimeLog(titleMessage);
            lastLoggedTitleId = titleId;
            fingerprintAttempts = 0;
            fingerprintPending = true;
        }

        if (fingerprintPending && fingerprintAttempts < 12) {
            ++fingerprintAttempts;
            if (LogActiveTitleFingerprint(titleId, RuntimeLog)) {
                fingerprintPending = false;
            } else if (fingerprintAttempts == 12) {
                RuntimeLog("xex-dashboard-runtime: fingerprint abandoned after 12 attempts\n");
                fingerprintPending = false;
            }
        }

        if (titleId == kHalo3TitleId) {
            if (!haloActive) {
                haloActive = true;
                shownForThisLaunch = false;
                haloDetectedAt = now;
                RuntimeLog("xex-dashboard-runtime: Halo 3 title ID detected\n");
            }

            if (!shownForThisLaunch && now - haloDetectedAt >= kNotifyDelayMs) {
                // Confirm the active title again immediately before displaying.
                if (getCurrentTitleId() == kHalo3TitleId) {
                    RuntimeLog("xex-dashboard-runtime: calling XNotifyQueueUI type=14 user=0 areas=2\n");
                    notify(14, 0, 2, gNotificationText, 0);
                    shownForThisLaunch = true;
                    RuntimeLog("xex-dashboard-runtime: activation notification queued\n");
                }
            }
        } else if (haloActive) {
            haloActive = false;
            shownForThisLaunch = false;
            haloDetectedAt = 0;
            RuntimeLog("xex-dashboard-runtime: Halo 3 is no longer active\n");
        }

        if (now - lastHeartbeatAt >= kHeartbeatIntervalMs) {
            char heartbeat[180];
            _snprintf(heartbeat, sizeof(heartbeat) - 1,
                      "xex-dashboard-runtime: heartbeat title=0x%08lX halo=%u shown=%u tick=%lu\n",
                      static_cast<unsigned long>(titleId),
                      haloActive ? 1U : 0U,
                      shownForThisLaunch ? 1U : 0U,
                      static_cast<unsigned long>(now));
            heartbeat[sizeof(heartbeat) - 1] = '\0';
            RuntimeLog(heartbeat);
            lastHeartbeatAt = now;
        }

        Sleep(kPollIntervalMs);
    }

    RuntimeLog("xex-dashboard-runtime: resident monitor stopped\n");
    gThreadStopped = true;
    return 0;
}

} // namespace

BOOL APIENTRY DllMain(HANDLE, DWORD reason, void*) {
    if (reason == DLL_PROCESS_ATTACH) {
        gRunning = true;
        gThreadStopped = false;
        HANDLE thread = 0;
        DWORD threadId = 0;
        const DWORD createResult = ExCreateThread(&thread, 0, &threadId,
                                                   reinterpret_cast<void*>(XapiThreadStartup),
                                                   MonitorActiveTitle, 0,
                                                   0x2 | CREATE_SUSPENDED);
        char createMessage[180];
        _snprintf(createMessage, sizeof(createMessage) - 1,
                  "xex-dashboard-runtime: ExCreateThread(system) result=0x%08lX handle=%p id=0x%08lX\n",
                  static_cast<unsigned long>(createResult), thread,
                  static_cast<unsigned long>(threadId));
        createMessage[sizeof(createMessage) - 1] = '\0';
        RuntimeLog(createMessage);
        if (createResult != ERROR_SUCCESS || thread == 0) {
            RuntimeLog("xex-dashboard-runtime: monitor system-thread creation failed\n");
            gThreadStopped = true;
            return FALSE;
        }

        gMonitorThread = thread;
        const DWORD processorResult = XSetThreadProcessor(thread, 4);
        const DWORD resumeResult = ResumeThread(thread);
        char startMessage[180];
        _snprintf(startMessage, sizeof(startMessage) - 1,
                  "xex-dashboard-runtime: monitor start processorResult=0x%08lX resumeResult=0x%08lX\n",
                  static_cast<unsigned long>(processorResult),
                  static_cast<unsigned long>(resumeResult));
        startMessage[sizeof(startMessage) - 1] = '\0';
        RuntimeLog(startMessage);
    } else if (reason == DLL_PROCESS_DETACH) {
        RuntimeLog("xex-dashboard-runtime: detach requested for hot reload/unload\n");
        gRunning = false;
        DWORD waitResult = 0;
        if (gMonitorThread != 0) {
            waitResult = WaitForSingleObject(gMonitorThread, 3000);
            CloseHandle(gMonitorThread);
            gMonitorThread = 0;
        }
        char detachMessage[160];
        _snprintf(detachMessage, sizeof(detachMessage) - 1,
                  "xex-dashboard-runtime: detach wait result=0x%08lX stopped=%u\n",
                  static_cast<unsigned long>(waitResult), gThreadStopped ? 1U : 0U);
        detachMessage[sizeof(detachMessage) - 1] = '\0';
        RuntimeLog(detachMessage);
        RuntimeLog(waitResult == 0 && gThreadStopped
            ? "xex-dashboard-runtime: monitor exited; detach complete\n"
            : "xex-dashboard-runtime: monitor exit was not confirmed during detach\n");
    }
    return TRUE;
}
