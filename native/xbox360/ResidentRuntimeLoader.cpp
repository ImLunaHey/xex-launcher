#include "ResidentRuntimeLoader.hpp"
#include "StorageMounts.hpp"

#include <xtl.h>

#include <cstdio>
#include <cstddef>
#include <cstring>
#include <cerrno>
#include <new>

extern "C" DWORD __stdcall XexLoadImageFromMemory(void* imageBuffer,
                                                   DWORD imageSize,
                                                   const char* imageName,
                                                   DWORD moduleTypeFlags,
                                                   DWORD minimumVersion,
                                                   HANDLE* moduleHandle);
extern "C" void __stdcall XexUnloadImage(HANDLE moduleHandle);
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

namespace xexdashboard {

namespace {

const char* const kRuntimeModuleName = "xex-dashboard-runtime.xex";
const DWORD kSystemDllModuleType = 0x0000000AUL;
const DWORD kMaximumRuntimeCandidates = 4;
const DWORD kMaximumRuntimeImageSize = 4 * 1024 * 1024;
char gRuntimeCandidates[kMaximumRuntimeCandidates][512];
DWORD gRuntimeCandidateCount = 0;
char gRuntimeSourcePath[512];
BYTE* gRuntimeImage = 0;
DWORD gRuntimeImageSize = 0;
volatile bool gLoadComplete = false;
volatile DWORD gLoadResult = 0xFFFFFFFFUL;
volatile HANDLE gLoadedModule = 0;
volatile bool gUnloadComplete = false;

void Log(const char* message) {
    OutputDebugStringA(message);
    FILE* file = std::fopen("game:\\xex-dashboard.log", "at");
    if (file == 0) return;
    std::fputs(message, file);
    std::fclose(file);
}

void AddRuntimeCandidate(const std::string& path) {
    if (path.empty() || path.size() >= sizeof(gRuntimeCandidates[0])) return;
    for (DWORD index = 0; index < gRuntimeCandidateCount; ++index) {
        if (_stricmp(gRuntimeCandidates[index], path.c_str()) == 0) return;
    }
    if (gRuntimeCandidateCount >= kMaximumRuntimeCandidates) return;
    std::strncpy(gRuntimeCandidates[gRuntimeCandidateCount], path.c_str(),
                 sizeof(gRuntimeCandidates[0]) - 1);
    gRuntimeCandidates[gRuntimeCandidateCount][sizeof(gRuntimeCandidates[0]) - 1] = '\0';
    ++gRuntimeCandidateCount;
}

void AddFriendlyCandidate(const std::string& physicalPath) {
    struct DeviceAlias {
        const char* device;
        const char* alias;
    };
    const DeviceAlias aliases[] = {
        { "\\Device\\Mass0", "Usb0:" },
        { "\\Device\\Mass1", "Usb1:" },
        { "\\Device\\Mass2", "Usb2:" },
        { "\\Device\\Harddisk0\\Partition1", "Hdd1:" }
    };
    for (std::size_t index = 0; index < sizeof(aliases) / sizeof(aliases[0]); ++index) {
        const std::size_t deviceLength = std::strlen(aliases[index].device);
        if (physicalPath.size() < deviceLength ||
            _strnicmp(physicalPath.c_str(), aliases[index].device, deviceLength) != 0) {
            continue;
        }
        AddRuntimeCandidate(std::string(aliases[index].alias) +
                            physicalPath.substr(deviceLength));
        return;
    }
}

bool ResolveRuntimePaths() {
    gRuntimeCandidateCount = 0;
    AddRuntimeCandidate(std::string("game:\\") + kRuntimeModuleName);

    HMODULE kernel = GetModuleHandle("xboxkrnl.exe");
    if (kernel == 0) return false;
    FARPROC exported = GetProcAddress(kernel, reinterpret_cast<const char*>(431));
    if (exported == 0) return false;

    // For data exports, kernels/loaders differ on whether GetProcAddress
    // yields the PCHAR value directly or the address of the PCHAR variable.
    // Prefer the direct form observed on XeUnshackle, then accept indirection.
    const char* directPath = reinterpret_cast<const char*>(exported);
    const char* executablePath = 0;
    const char* resolutionMode = 0;
    if (std::strncmp(directPath, "\\Device\\", 8) == 0 ||
        std::strncmp(directPath, "game:", 5) == 0 ||
        std::strncmp(directPath, "Usb", 3) == 0 ||
        std::strncmp(directPath, "Hdd", 3) == 0) {
        executablePath = directPath;
        resolutionMode = "direct";
    } else {
        const char* indirectPath = *reinterpret_cast<char**>(exported);
        const std::size_t address = reinterpret_cast<std::size_t>(indirectPath);
        if (address >= 0x80000000UL && address < 0xA0000000UL &&
            indirectPath[0] != '\0') {
            executablePath = indirectPath;
            resolutionMode = "indirect";
        }
    }
    if (executablePath == 0) {
        char invalidMessage[180];
        _snprintf(invalidMessage, sizeof(invalidMessage) - 1,
                  "xex-dashboard: ExLoadedImageName unresolved export=%p\n", exported);
        invalidMessage[sizeof(invalidMessage) - 1] = '\0';
        Log(invalidMessage);
        return false;
    }

    char executableMessage[640];
    _snprintf(executableMessage, sizeof(executableMessage) - 1,
              "xex-dashboard: ExLoadedImageName mode=%s export=%p path=%s\n",
              resolutionMode, exported, executablePath);
    executableMessage[sizeof(executableMessage) - 1] = '\0';
    Log(executableMessage);

    const std::string physicalExecutable = ToPhysicalDevicePath(executablePath);
    const std::string::size_type slash = physicalExecutable.find_last_of("\\/");
    if (slash == std::string::npos) return false;
    const std::string runtimePath = physicalExecutable.substr(0, slash + 1) +
                                    kRuntimeModuleName;
    AddFriendlyCandidate(runtimePath);
    AddRuntimeCandidate(runtimePath);
    return true;
}

bool ReadRuntimeImage() {
    gRuntimeImage = 0;
    gRuntimeImageSize = 0;
    gRuntimeSourcePath[0] = '\0';

    for (DWORD index = 0; index < gRuntimeCandidateCount; ++index) {
        const char* path = gRuntimeCandidates[index];
        SetLastError(ERROR_SUCCESS);
        const DWORD attributes = GetFileAttributesA(path);
        const DWORD attributeError = GetLastError();
        char probeMessage[700];
        _snprintf(probeMessage, sizeof(probeMessage) - 1,
                  "xex-dashboard: runtime probe[%lu] path=%s attributes=0x%08lX error=0x%08lX\n",
                  static_cast<unsigned long>(index), path,
                  static_cast<unsigned long>(attributes),
                  static_cast<unsigned long>(attributeError));
        probeMessage[sizeof(probeMessage) - 1] = '\0';
        Log(probeMessage);

        errno = 0;
        FILE* file = std::fopen(path, "rb");
        if (file == 0) {
            char openMessage[700];
            _snprintf(openMessage, sizeof(openMessage) - 1,
                      "xex-dashboard: runtime fopen[%lu] failed path=%s errno=%d\n",
                      static_cast<unsigned long>(index), path, errno);
            openMessage[sizeof(openMessage) - 1] = '\0';
            Log(openMessage);
            continue;
        }

        if (std::fseek(file, 0, SEEK_END) != 0) {
            Log("xex-dashboard: runtime image seek-to-end failed\n");
            std::fclose(file);
            continue;
        }
        const long fileSize = std::ftell(file);
        if (fileSize <= 0 || static_cast<DWORD>(fileSize) > kMaximumRuntimeImageSize ||
            std::fseek(file, 0, SEEK_SET) != 0) {
            char sizeMessage[180];
            _snprintf(sizeMessage, sizeof(sizeMessage) - 1,
                      "xex-dashboard: runtime image has invalid size %ld\n", fileSize);
            sizeMessage[sizeof(sizeMessage) - 1] = '\0';
            Log(sizeMessage);
            std::fclose(file);
            continue;
        }

        BYTE* image = new (std::nothrow) BYTE[static_cast<DWORD>(fileSize)];
        if (image == 0) {
            Log("xex-dashboard: runtime image allocation failed\n");
            std::fclose(file);
            return false;
        }
        const std::size_t bytesRead = std::fread(image, 1,
                                                 static_cast<std::size_t>(fileSize), file);
        std::fclose(file);
        if (bytesRead != static_cast<std::size_t>(fileSize)) {
            char readMessage[180];
            _snprintf(readMessage, sizeof(readMessage) - 1,
                      "xex-dashboard: runtime short read expected=%ld actual=%lu\n",
                      fileSize, static_cast<unsigned long>(bytesRead));
            readMessage[sizeof(readMessage) - 1] = '\0';
            Log(readMessage);
            delete[] image;
            continue;
        }

        gRuntimeImage = image;
        gRuntimeImageSize = static_cast<DWORD>(fileSize);
        std::strncpy(gRuntimeSourcePath, path, sizeof(gRuntimeSourcePath) - 1);
        gRuntimeSourcePath[sizeof(gRuntimeSourcePath) - 1] = '\0';
        char loadedMessage[700];
        _snprintf(loadedMessage, sizeof(loadedMessage) - 1,
                  "xex-dashboard: runtime image read from %s (%lu bytes)\n",
                  gRuntimeSourcePath, static_cast<unsigned long>(gRuntimeImageSize));
        loadedMessage[sizeof(loadedMessage) - 1] = '\0';
        Log(loadedMessage);
        return true;
    }
    return false;
}

DWORD WINAPI LoadOnSystemThread(void*) {
    OutputDebugStringA("xex-dashboard: resident XexLoadImageFromMemory entered on system thread\n");
    HANDLE module = 0;
    gLoadResult = XexLoadImageFromMemory(gRuntimeImage, gRuntimeImageSize,
                                         kRuntimeModuleName,
                                         kSystemDllModuleType, 0, &module);
    gLoadedModule = module;
    gLoadComplete = true;
    return gLoadResult;
}

DWORD WINAPI UnloadOnSystemThread(void* parameter) {
    OutputDebugStringA("xex-dashboard: resident XexUnloadImage entered on system thread\n");
    XexUnloadImage(reinterpret_cast<HANDLE>(parameter));
    gUnloadComplete = true;
    return ERROR_SUCCESS;
}

bool UnloadExistingRuntime(HMODULE existingModule, std::string& detail) {
    gUnloadComplete = false;
    HANDLE thread = 0;
    DWORD threadId = 0;
    const DWORD createResult = ExCreateThread(&thread, 0, &threadId,
                                               reinterpret_cast<void*>(XapiThreadStartup),
                                               UnloadOnSystemThread,
                                               reinterpret_cast<void*>(existingModule),
                                               0x2 | CREATE_SUSPENDED);
    char createMessage[220];
    _snprintf(createMessage, sizeof(createMessage) - 1,
              "xex-dashboard: hot reload unload thread result=0x%08lX handle=%p id=0x%08lX module=%p\n",
              static_cast<unsigned long>(createResult), thread,
              static_cast<unsigned long>(threadId), existingModule);
    createMessage[sizeof(createMessage) - 1] = '\0';
    Log(createMessage);
    if (createResult != ERROR_SUCCESS || thread == 0) {
        detail = "Could not start runtime hot reload; keeping existing runtime";
        Log("xex-dashboard: hot reload could not create the unload system thread; existing runtime retained\n");
        return false;
    }

    XSetThreadProcessor(thread, 4);
    ResumeThread(thread);
    CloseHandle(thread);

    const DWORD startedAt = GetTickCount();
    while (!gUnloadComplete && GetTickCount() - startedAt < 5000) Sleep(25);
    if (!gUnloadComplete) {
        detail = "Runtime hot reload timed out; keeping existing runtime";
        Log("xex-dashboard: hot reload unload timed out; existing runtime assumed active\n");
        return false;
    }

    HMODULE remainingModule = GetModuleHandle(kRuntimeModuleName);
    char verifyMessage[180];
    _snprintf(verifyMessage, sizeof(verifyMessage) - 1,
              "xex-dashboard: hot reload unload verification remaining=%p\n",
              remainingModule);
    verifyMessage[sizeof(verifyMessage) - 1] = '\0';
    Log(verifyMessage);
    if (remainingModule != 0) {
        detail = "Runtime unload was refused; keeping existing runtime";
        Log("xex-dashboard: hot reload unload did not remove the module; existing runtime retained\n");
        return false;
    }

    Log("xex-dashboard: resident runtime unloaded for hot reload\n");
    Sleep(50);
    return true;
}

} // namespace

bool EnsureResidentRuntime(std::string& detail) {
    HMODULE existingModule = GetModuleHandle(kRuntimeModuleName);
    if (existingModule != 0) Log("xex-dashboard: resident runtime detected; preparing hot reload\n");

    if (!ResolveRuntimePaths()) {
        if (existingModule != 0) {
            detail = "Replacement runtime path unavailable; keeping existing runtime";
            Log("xex-dashboard: replacement runtime path unavailable; existing runtime retained\n");
            return true;
        }
        detail = "Could not resolve the resident runtime path; launching anyway";
        Log("xex-dashboard: could not resolve the resident runtime path; launch continues\n");
        return false;
    }

    if (!ReadRuntimeImage()) {
        if (existingModule != 0) {
            detail = "Replacement runtime file unavailable; keeping existing runtime";
            Log("xex-dashboard: replacement runtime file unavailable; existing runtime retained\n");
            return true;
        }
        detail = "Resident runtime file is missing; launching anyway";
        Log("xex-dashboard: no resident runtime candidate could be read; launch continues\n");
        return false;
    }

    if (existingModule != 0 && !UnloadExistingRuntime(existingModule, detail)) {
        delete[] gRuntimeImage;
        gRuntimeImage = 0;
        gRuntimeImageSize = 0;
        return true;
    }

    gLoadComplete = false;
    gLoadResult = 0xFFFFFFFFUL;
    gLoadedModule = 0;
    HANDLE thread = 0;
    DWORD threadId = 0;
    const DWORD createResult = ExCreateThread(&thread, 0, &threadId,
                                               reinterpret_cast<void*>(XapiThreadStartup),
                                               LoadOnSystemThread, 0,
                                               0x2 | CREATE_SUSPENDED);
    char threadMessage[160];
    _snprintf(threadMessage, sizeof(threadMessage) - 1,
              "xex-dashboard: ExCreateThread(system) returned 0x%08lX handle=%p id=0x%08lX\n",
              static_cast<unsigned long>(createResult),
              thread,
              static_cast<unsigned long>(threadId));
    threadMessage[sizeof(threadMessage) - 1] = '\0';
    Log(threadMessage);
    if (createResult != ERROR_SUCCESS || thread == 0) {
        char message[160];
        _snprintf(message, sizeof(message) - 1,
                  "xex-dashboard: system-thread creation failed (0x%08lX); launch continues\n",
                  static_cast<unsigned long>(createResult));
        message[sizeof(message) - 1] = '\0';
        Log(message);
        detail = message;
        delete[] gRuntimeImage;
        gRuntimeImage = 0;
        gRuntimeImageSize = 0;
        return false;
    }

    XSetThreadProcessor(thread, 4);
    ResumeThread(thread);
    CloseHandle(thread);

    const DWORD startedAt = GetTickCount();
    while (!gLoadComplete && GetTickCount() - startedAt < 5000) Sleep(25);
    if (!gLoadComplete) {
        detail = "Resident runtime load timed out; launching anyway";
        Log("xex-dashboard: resident system-thread load timed out; launch continues\n");
        return false;
    }

    const DWORD result = gLoadResult;
    char loadMessage[160];
    _snprintf(loadMessage, sizeof(loadMessage) - 1,
              "xex-dashboard: system-thread XexLoadImageFromMemory completed result=0x%08lX module=%p\n",
              static_cast<unsigned long>(result),
              gLoadedModule);
    loadMessage[sizeof(loadMessage) - 1] = '\0';
    Log(loadMessage);
    delete[] gRuntimeImage;
    gRuntimeImage = 0;
    gRuntimeImageSize = 0;
    if (result == 0 && gLoadedModule != 0) {
        detail = "Resident runtime loaded";
        Log("xex-dashboard: resident runtime loaded as a system DLL\n");
        return true;
    }

    char message[160];
    _snprintf(message, sizeof(message) - 1,
              "xex-dashboard: resident runtime load failed (0x%08lX); launch continues\n",
              static_cast<unsigned long>(result));
    message[sizeof(message) - 1] = '\0';
    Log(message);
    detail = message;
    return false;
}

} // namespace xexdashboard
