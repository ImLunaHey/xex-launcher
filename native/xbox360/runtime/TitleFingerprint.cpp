#include "TitleFingerprint.hpp"

#include <cstdio>
#include <cstddef>

namespace {

const DWORD kRtlImageXexHeaderFieldOrdinal = 299;
const DWORD kXexExecutableModuleHandleOrdinal = 403;
const DWORD kXexHeaderExecutionId = 0x00040006UL;

struct RuntimeListEntry32 {
    DWORD forward;
    DWORD backward;
};

struct RuntimeString32 {
    WORD length;
    WORD maximumLength;
    DWORD buffer;
};

struct RuntimeLdrDataTableEntry {
    RuntimeListEntry32 inLoadOrderLinks;
    RuntimeListEntry32 inClosureOrderLinks;
    RuntimeListEntry32 inInitializationOrderLinks;
    DWORD ntHeadersBase;
    DWORD imageBase;
    DWORD sizeOfNtImage;
    RuntimeString32 fullDllName;
    RuntimeString32 baseDllName;
    DWORD flags;
    DWORD sizeOfFullImage;
    DWORD entryPoint;
    WORD loadCount;
    WORD moduleIndex;
    DWORD originalDllBase;
    DWORD checksum;
    DWORD moduleLoadFlags;
    DWORD timeDateStamp;
    DWORD loadedImports;
    DWORD xexHeaderBase;
    RuntimeString32 loadFileName;
};

struct RuntimeExecutionId {
    DWORD mediaId;
    DWORD version;
    DWORD baseVersion;
    DWORD titleId;
    BYTE platform;
    BYTE executableType;
    BYTE discNumber;
    BYTE discsInSet;
    DWORD saveGameId;
};

typedef char RuntimeLdrDataTableEntryMustBe64Bytes[
    sizeof(RuntimeLdrDataTableEntry) == 0x64 ? 1 : -1];
typedef char RuntimeExecutionIdMustBe18Bytes[
    sizeof(RuntimeExecutionId) == 0x18 ? 1 : -1];

typedef void* (__stdcall* RtlImageXexHeaderFieldFunction)(void* xexHeaderBase,
                                                           DWORD imageField);

bool IsReadableAddress(DWORD address) {
    // XeUnshackle can expose loader entries/handles from the 0x3A...... title
    // heap as well as traditional 0x8......./0x9....... image addresses.
    return address >= 0x00010000UL && address < 0xA0000000UL;
}

bool IsImageAddress(DWORD address) {
    return address >= 0x80000000UL && address < 0xA0000000UL;
}

bool IsValidModuleEntry(const RuntimeLdrDataTableEntry* entry) {
    if (entry == 0) return false;
    const DWORD entryAddress = static_cast<DWORD>(
        reinterpret_cast<std::size_t>(entry));
    if (!IsReadableAddress(entryAddress)) return false;
    if (!IsImageAddress(entry->imageBase) ||
        !IsReadableAddress(entry->xexHeaderBase)) return false;
    if (entry->sizeOfNtImage == 0 || entry->sizeOfNtImage > 0x20000000UL) return false;
    return true;
}

RuntimeLdrDataTableEntry* ResolveExecutableModule(FARPROC moduleExport,
                                                   HMODULE currentModule,
                                                   const char*& resolutionMode,
                                                   DWORD& exportedValue) {
    resolutionMode = "unresolved";
    exportedValue = 0;

    const DWORD currentModuleAddress = static_cast<DWORD>(
        reinterpret_cast<std::size_t>(currentModule));
    if (IsReadableAddress(currentModuleAddress)) {
        RuntimeLdrDataTableEntry* current =
            reinterpret_cast<RuntimeLdrDataTableEntry*>(currentModuleAddress);
        if (IsValidModuleEntry(current)) {
            resolutionMode = "GetModuleHandle(NULL)";
            return current;
        }
    }

    if (moduleExport == 0) return 0;

    exportedValue = *reinterpret_cast<volatile DWORD*>(moduleExport);
    if (IsReadableAddress(exportedValue)) {
        RuntimeLdrDataTableEntry* indirect =
            reinterpret_cast<RuntimeLdrDataTableEntry*>(exportedValue);
        if (IsValidModuleEntry(indirect)) {
            resolutionMode = "XexExecutableModuleHandle-indirect";
            return indirect;
        }
    }

    const DWORD directAddress = static_cast<DWORD>(
        reinterpret_cast<std::size_t>(moduleExport));
    if (IsReadableAddress(directAddress)) {
        RuntimeLdrDataTableEntry* direct =
            reinterpret_cast<RuntimeLdrDataTableEntry*>(directAddress);
        if (IsValidModuleEntry(direct)) {
            resolutionMode = "XexExecutableModuleHandle-direct";
            return direct;
        }
    }
    return 0;
}

void CopyUnicodeString(const RuntimeString32& source, char* destination,
                       std::size_t capacity) {
    if (capacity == 0) return;
    destination[0] = '\0';
    if (!IsReadableAddress(source.buffer) || source.length == 0) return;

    const WCHAR* text = reinterpret_cast<const WCHAR*>(source.buffer);
    std::size_t characterCount = source.length / sizeof(WCHAR);
    if (characterCount >= capacity) characterCount = capacity - 1;
    for (std::size_t index = 0; index < characterCount; ++index) {
        const WCHAR character = text[index];
        destination[index] = character >= 32 && character <= 126
            ? static_cast<char>(character) : '?';
    }
    destination[characterCount] = '\0';
}

void CopyAnsiString(const RuntimeString32& source, char* destination,
                    std::size_t capacity) {
    if (capacity == 0) return;
    destination[0] = '\0';
    if (!IsReadableAddress(source.buffer) || source.length == 0) return;

    const char* text = reinterpret_cast<const char*>(source.buffer);
    std::size_t characterCount = source.length;
    if (characterCount >= capacity) characterCount = capacity - 1;
    for (std::size_t index = 0; index < characterCount; ++index) {
        const unsigned char character = static_cast<unsigned char>(text[index]);
        destination[index] = character >= 32 && character <= 126
            ? static_cast<char>(character) : '?';
    }
    destination[characterCount] = '\0';
}

} // namespace

bool LogActiveTitleFingerprint(DWORD observedTitleId, RuntimeLogFunction log) {
    if (log == 0) return false;

    HMODULE kernel = GetModuleHandle("xboxkrnl.exe");
    FARPROC moduleExport = kernel == 0 ? 0 :
        GetProcAddress(kernel,
                       reinterpret_cast<const char*>(kXexExecutableModuleHandleOrdinal));
    RtlImageXexHeaderFieldFunction headerField = kernel == 0 ? 0 :
        reinterpret_cast<RtlImageXexHeaderFieldFunction>(
            GetProcAddress(kernel,
                           reinterpret_cast<const char*>(kRtlImageXexHeaderFieldOrdinal)));

    HMODULE currentModule = GetModuleHandle(0);
    const char* resolutionMode = 0;
    DWORD exportedValue = 0;
    RuntimeLdrDataTableEntry* module =
        ResolveExecutableModule(moduleExport, currentModule, resolutionMode,
                                exportedValue);
    if (module == 0) {
        char failure[300];
        _snprintf(failure, sizeof(failure) - 1,
                  "xex-dashboard-runtime: fingerprint waiting observedTitle=0x%08lX kernel=%p currentModule=%p moduleExport=%p exportedValue=0x%08lX\n",
                  static_cast<unsigned long>(observedTitleId), kernel,
                  currentModule, moduleExport,
                  static_cast<unsigned long>(exportedValue));
        failure[sizeof(failure) - 1] = '\0';
        log(failure);
        return false;
    }

    char baseName[160];
    char fullName[300];
    CopyUnicodeString(module->baseDllName, baseName, sizeof(baseName));
    CopyUnicodeString(module->fullDllName, fullName, sizeof(fullName));
    if (baseName[0] == '\0') {
        CopyAnsiString(module->loadFileName, baseName, sizeof(baseName));
    }

    char moduleMessage[760];
    _snprintf(moduleMessage, sizeof(moduleMessage) - 1,
              "xex-dashboard-runtime: fingerprint module mode=%s entry=%p name=%s full=%s imageBase=0x%08lX entryPoint=0x%08lX ntSize=0x%08lX fullSize=0x%08lX timestamp=0x%08lX checksum=0x%08lX flags=0x%08lX loadFlags=0x%08lX\n",
              resolutionMode,
              module,
              baseName[0] == '\0' ? "<unknown>" : baseName,
              fullName[0] == '\0' ? "<unknown>" : fullName,
              static_cast<unsigned long>(module->imageBase),
              static_cast<unsigned long>(module->entryPoint),
              static_cast<unsigned long>(module->sizeOfNtImage),
              static_cast<unsigned long>(module->sizeOfFullImage),
              static_cast<unsigned long>(module->timeDateStamp),
              static_cast<unsigned long>(module->checksum),
              static_cast<unsigned long>(module->flags),
              static_cast<unsigned long>(module->moduleLoadFlags));
    moduleMessage[sizeof(moduleMessage) - 1] = '\0';
    log(moduleMessage);

    RuntimeExecutionId* executionId = headerField == 0 ? 0 :
        reinterpret_cast<RuntimeExecutionId*>(
            headerField(reinterpret_cast<void*>(module->xexHeaderBase),
                        kXexHeaderExecutionId));
    if (executionId == 0) {
        char unavailable[260];
        _snprintf(unavailable, sizeof(unavailable) - 1,
                  "xex-dashboard-runtime: fingerprint execution-id unavailable observedTitle=0x%08lX header=0x%08lX headerExport=%p\n",
                  static_cast<unsigned long>(observedTitleId),
                  static_cast<unsigned long>(module->xexHeaderBase), headerField);
        unavailable[sizeof(unavailable) - 1] = '\0';
        log(unavailable);
        return true;
    }

    char executionMessage[420];
    _snprintf(executionMessage, sizeof(executionMessage) - 1,
              "xex-dashboard-runtime: fingerprint execution observedTitle=0x%08lX titleId=0x%08lX mediaId=0x%08lX version=0x%08lX baseVersion=0x%08lX saveGameId=0x%08lX platform=%u type=%u disc=%u/%u\n",
              static_cast<unsigned long>(observedTitleId),
              static_cast<unsigned long>(executionId->titleId),
              static_cast<unsigned long>(executionId->mediaId),
              static_cast<unsigned long>(executionId->version),
              static_cast<unsigned long>(executionId->baseVersion),
              static_cast<unsigned long>(executionId->saveGameId),
              static_cast<unsigned int>(executionId->platform),
              static_cast<unsigned int>(executionId->executableType),
              static_cast<unsigned int>(executionId->discNumber),
              static_cast<unsigned int>(executionId->discsInSet));
    executionMessage[sizeof(executionMessage) - 1] = '\0';
    log(executionMessage);
    return true;
}
