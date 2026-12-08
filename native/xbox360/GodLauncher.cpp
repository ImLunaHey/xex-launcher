#include "GodLauncher.hpp"
#include "StorageMounts.hpp"

#include <cstdio>
#include <cstring>

namespace xexdashboard {

namespace {

char gPackagePath[512];
char gPhysicalPackagePath[512];
volatile bool gLaunchInProgress = false;
volatile bool gLaunchReturned = false;
volatile DWORD gLaunchResult = ERROR_SUCCESS;

void Log(const char* message) {
    OutputDebugStringA(message);
    FILE* file = std::fopen("game:\\xex-dashboard.log", "at");
    if (file == 0) return;
    std::fputs(message, file);
    std::fclose(file);
}

DWORD WINAPI LaunchThread(void*) {
    OutputDebugStringA("xex-dashboard: GOD launch worker calling XContentLaunchImageFromFile\n");
    DWORD result = XContentLaunchImageFromFile(gPackagePath, "default.xex");

    char attemptMessage[700];
    _snprintf(attemptMessage, sizeof(attemptMessage) - 1,
              "xex-dashboard: GOD alias attempt path=%s result=0x%08lX\n",
              gPackagePath, static_cast<unsigned long>(result));
    attemptMessage[sizeof(attemptMessage) - 1] = '\0';
    Log(attemptMessage);

    if (result == 2 && std::strcmp(gPackagePath, gPhysicalPackagePath) != 0) {
        Log("xex-dashboard: alias package path was not found; retrying physical device path\n");
        result = XContentLaunchImageFromFile(gPhysicalPackagePath, "default.xex");
        _snprintf(attemptMessage, sizeof(attemptMessage) - 1,
                  "xex-dashboard: GOD physical attempt path=%s result=0x%08lX\n",
                  gPhysicalPackagePath, static_cast<unsigned long>(result));
        attemptMessage[sizeof(attemptMessage) - 1] = '\0';
        Log(attemptMessage);
    }

    // The XDK expects a successful call to terminate the current title. Any
    // return is diagnostic information for the launcher UI/log.
    gLaunchResult = result;
    gLaunchReturned = true;

    char message[160];
    _snprintf(message, sizeof(message) - 1,
              "xex-dashboard: GOD launch API returned 0x%08lX without changing title\n",
              static_cast<unsigned long>(result));
    message[sizeof(message) - 1] = '\0';
    Log(message);
    return result;
}

} // namespace

bool BeginGodLaunch(const std::string& packagePath, std::string& detail) {
    if (gLaunchInProgress && !gLaunchReturned) {
        detail = "A GOD launch is already pending";
        return false;
    }
    if (packagePath.empty() || packagePath.size() >= sizeof(gPackagePath)) {
        detail = "The GOD package path is invalid";
        return false;
    }

    std::strncpy(gPackagePath, packagePath.c_str(), sizeof(gPackagePath) - 1);
    gPackagePath[sizeof(gPackagePath) - 1] = '\0';
    const std::string physicalPath = ToPhysicalDevicePath(packagePath);
    std::strncpy(gPhysicalPackagePath, physicalPath.c_str(), sizeof(gPhysicalPackagePath) - 1);
    gPhysicalPackagePath[sizeof(gPhysicalPackagePath) - 1] = '\0';

    char pathMessage[1200];
    _snprintf(pathMessage, sizeof(pathMessage) - 1,
              "xex-dashboard: GOD launch paths alias=%s physical=%s\n",
              gPackagePath, gPhysicalPackagePath);
    pathMessage[sizeof(pathMessage) - 1] = '\0';
    Log(pathMessage);
    gLaunchResult = ERROR_SUCCESS;
    gLaunchReturned = false;
    gLaunchInProgress = true;

    HANDLE thread = CreateThread(0, 0, LaunchThread, 0, 0, 0);
    if (thread == 0) {
        gLaunchInProgress = false;
        detail = "Could not create the GOD launch worker";
        Log("xex-dashboard: GOD launch worker creation failed\n");
        return false;
    }

    XSetThreadProcessor(thread, 3);
    CloseHandle(thread);
    detail = "GOD launch worker started";
    Log("xex-dashboard: GOD launch worker started on a non-D3D thread\n");
    return true;
}

bool PollGodLaunchReturn(DWORD& result) {
    if (!gLaunchReturned) return false;
    result = gLaunchResult;
    gLaunchReturned = false;
    gLaunchInProgress = false;
    return true;
}

} // namespace xexdashboard
