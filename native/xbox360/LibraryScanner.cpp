#include "LibraryScanner.hpp"
#include "StorageMounts.hpp"

#include <xtl.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace xexdashboard {

namespace {

const std::size_t kMaximumItems = 96;
const char* const kHalo3TitleDirectory = "4D5307E6";
const char* const kGamesOnDemandDirectory = "00007000";

std::string Trim(const std::string& value) {
    const char* whitespace = " \t\r\n";
    const std::string::size_type first = value.find_first_not_of(whitespace);
    if (first == std::string::npos) return std::string();
    const std::string::size_type last = value.find_last_not_of(whitespace);
    return value.substr(first, last - first + 1);
}

std::string FileName(const std::string& path) {
    const std::string::size_type slash = path.find_last_of("\\/");
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

std::string ArtworkBeside(const std::string& executable) {
    const std::string::size_type slash = executable.find_last_of("\\/");
    if (slash == std::string::npos) return std::string();
    const std::string directory = executable.substr(0, slash);
    const char* names[] = { "tile.png", "cover.png", "tile.jpg", "cover.jpg" };
    for (std::size_t index = 0; index < sizeof(names) / sizeof(names[0]); ++index) {
        const std::string candidate = directory + "\\" + names[index];
        const DWORD attributes = GetFileAttributesA(candidate.c_str());
        if (attributes != 0xFFFFFFFFUL && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) return candidate;
    }
    return std::string();
}

bool IsDotDirectory(const char* name) {
    return std::strcmp(name, ".") == 0 || std::strcmp(name, "..") == 0;
}

bool IsDirectory(const std::string& path) {
    const DWORD attributes = GetFileAttributesA(path.c_str());
    return attributes != 0xFFFFFFFFUL && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

bool IsStfsContainer(const std::string& path) {
    FILE* file = std::fopen(path.c_str(), "rb");
    if (file == 0) return false;
    char signature[4];
    const std::size_t bytesRead = std::fread(signature, 1, sizeof(signature), file);
    std::fclose(file);
    if (bytesRead != sizeof(signature)) return false;
    return std::memcmp(signature, "LIVE", 4) == 0 ||
           std::memcmp(signature, "PIRS", 4) == 0 ||
           std::memcmp(signature, "CON ", 4) == 0;
}

unsigned long DefaultAccent(std::size_t index) {
    static const unsigned long colors[] = {
        0xFF7667F5UL, 0xFF14B8A6UL, 0xFFFF8A4CUL,
        0xFF3B82F6UL, 0xFFE95A9DUL, 0xFF84CC16UL
    };
    return colors[index % (sizeof(colors) / sizeof(colors[0]))];
}

} // namespace

LibraryScanner::LibraryScanner() : status_("Library not scanned") {
    LoadScanPaths("game:\\scanpaths.ini");
}

std::vector<LibraryItem> LibraryScanner::Scan() {
    std::vector<LibraryItem> items;
    LoadConfiguration("game:\\dashboard.ini", items);

    std::string halo3GodPath;
    if (FindHalo3God(halo3GodPath) && !ContainsPath(items, halo3GodPath)) {
        items.push_back(LibraryItem("halo3-god", ITEM_GAME, "Halo 3", halo3GodPath,
                                    "Finish the fight", 0xFF9FDFC7UL,
                                    "game:\\media\\halo3-art.png",
                                    "Finish the fight. Return to the campaign or jump straight back into multiplayer.",
                                    "Ready to play", "Xbox 360 / USB", "Installed", "03",
                                    "game:\\media\\hero-ambient.png"));
        OutputDebugStringA("xex-dashboard: Halo 3 GOD container added to the library\n");
    }

    for (std::size_t i = 0; i < scanPaths_.size() && items.size() < kMaximumItems; ++i) {
        ScanDirectory(scanPaths_[i].path, scanPaths_[i].type, scanPaths_[i].depth, items);
    }

    char message[96];
    _snprintf(message, sizeof(message) - 1, "%u item%s ready", static_cast<unsigned int>(items.size()), items.size() == 1 ? "" : "s");
    message[sizeof(message) - 1] = '\0';
    status_ = message;
    return items;
}

bool LibraryScanner::FindHalo3God(std::string& containerPath) const {
    containerPath.clear();
    const char* usbDevices[] = { "Usb0:", "Usb1:", "Usb2:", "Usb:" };

    for (std::size_t deviceIndex = 0;
         deviceIndex < sizeof(usbDevices) / sizeof(usbDevices[0]);
         ++deviceIndex) {
        const std::string contentRoot = std::string(usbDevices[deviceIndex]) + "\\Content";
        WIN32_FIND_DATAA profileData;
        HANDLE profiles = FindFirstFileA((contentRoot + "\\*").c_str(), &profileData);
        if (profiles == INVALID_HANDLE_VALUE) continue;

        do {
            if ((profileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
            if (IsDotDirectory(profileData.cFileName)) continue;

            // GOD layout: Content\<profile>\<title id>\00007000\<STFS file>.
            // The exact Halo 3 Title ID directory is the discovery check.
            const std::string titleRoot = contentRoot + "\\" + profileData.cFileName +
                                          "\\" + kHalo3TitleDirectory;
            const std::string godRoot = titleRoot + "\\" + kGamesOnDemandDirectory;
            if (!IsDirectory(godRoot)) continue;

            WIN32_FIND_DATAA containerData;
            HANDLE containers = FindFirstFileA((godRoot + "\\*").c_str(), &containerData);
            if (containers == INVALID_HANDLE_VALUE) continue;
            do {
                if ((containerData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) continue;
                if (IsDotDirectory(containerData.cFileName)) continue;
                const std::string candidate = godRoot + "\\" + containerData.cFileName;
                if (!IsStfsContainer(candidate)) continue;
                containerPath = candidate;
                FindClose(containers);
                FindClose(profiles);
                OutputDebugStringA("xex-dashboard: Halo 3 GOD container detected on USB\n");
                return true;
            } while (FindNextFileA(containers, &containerData));
            FindClose(containers);
        } while (FindNextFileA(profiles, &profileData));
        FindClose(profiles);
    }

    OutputDebugStringA("xex-dashboard: Halo 3 GOD container was not found on USB\n");
    return false;
}

const std::string& LibraryScanner::GetStatus() const {
    return status_;
}

const std::vector<ScanPath>& LibraryScanner::GetScanPaths() const {
    return scanPaths_;
}

std::vector<std::string> LibraryScanner::ListFolders(const std::string& directory) const {
    std::vector<std::string> folders;
    if (directory.empty()) {
        return GetMountedStorageAliases();
    }

    WIN32_FIND_DATAA data;
    const std::string pattern = directory + "\\*";
    HANDLE handle = FindFirstFileA(pattern.c_str(), &data);
    if (handle == INVALID_HANDLE_VALUE) return folders;
    do {
        if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
        if ((data.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) != 0) continue;
        if (IsDotDirectory(data.cFileName)) continue;
        folders.push_back(data.cFileName);
    } while (FindNextFileA(handle, &data));
    FindClose(handle);
    return folders;
}

bool LibraryScanner::AddScanPath(ItemType type, const std::string& path, int depth) {
    if (path.empty()) {
        status_ = "Choose a folder first";
        return false;
    }
    if (ContainsScanPath(type, path)) {
        status_ = "Folder is already in the library";
        return false;
    }
    if (depth < 0) depth = 0;
    if (depth > 8) depth = 8;
    scanPaths_.push_back(ScanPath(type, path, depth));
    if (!SaveScanPaths("game:\\scanpaths.ini")) {
        scanPaths_.pop_back();
        status_ = "Could not save library folders";
        return false;
    }
    status_ = "Library folder added";
    return true;
}

bool LibraryScanner::RemoveScanPath(std::size_t index) {
    if (index >= scanPaths_.size()) return false;
    const ScanPath removed = scanPaths_[index];
    scanPaths_.erase(scanPaths_.begin() + index);
    if (!SaveScanPaths("game:\\scanpaths.ini")) {
        scanPaths_.insert(scanPaths_.begin() + index, removed);
        status_ = "Could not save library folders";
        return false;
    }
    status_ = "Library folder removed";
    return true;
}

void LibraryScanner::LoadScanPaths(const char* path) {
    FILE* file = std::fopen(path, "rt");
    if (file == 0) {
        AddDefaultScanPaths();
        return;
    }

    char buffer[512];
    while (std::fgets(buffer, sizeof(buffer), file) != 0) {
        const std::string line = Trim(buffer);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        const std::string::size_type first = line.find('|');
        const std::string::size_type second = first == std::string::npos ? std::string::npos : line.find('|', first + 1);
        if (first == std::string::npos) continue;
        const std::string kind = Trim(line.substr(0, first));
        const std::string folder = Trim(line.substr(first + 1, second - first - 1));
        int depth = second == std::string::npos ? 4 : std::atoi(Trim(line.substr(second + 1)).c_str());
        if (folder.empty()) continue;
        if (depth < 0) depth = 0;
        if (depth > 8) depth = 8;
        const ItemType type = kind == "app" || kind == "APP" ? ITEM_APP : ITEM_GAME;
        if (!ContainsScanPath(type, folder)) scanPaths_.push_back(ScanPath(type, folder, depth));
    }
    std::fclose(file);
}

bool LibraryScanner::SaveScanPaths(const char* path) const {
    FILE* file = std::fopen(path, "wt");
    if (file == 0) return false;
    std::fputs("# type | folder | recursive depth\n", file);
    for (std::size_t index = 0; index < scanPaths_.size(); ++index) {
        std::fprintf(file, "%s | %s | %d\n",
                     scanPaths_[index].type == ITEM_APP ? "app" : "game",
                     scanPaths_[index].path.c_str(), scanPaths_[index].depth);
    }
    std::fclose(file);
    return true;
}

void LibraryScanner::AddDefaultScanPaths() {
    scanPaths_.push_back(ScanPath(ITEM_GAME, "Hdd1:\\Games", 4));
    scanPaths_.push_back(ScanPath(ITEM_GAME, "Usb0:\\Games", 4));
    scanPaths_.push_back(ScanPath(ITEM_APP, "Hdd1:\\Applications", 4));
}

void LibraryScanner::LoadConfiguration(const char* path, std::vector<LibraryItem>& items) {
    FILE* file = std::fopen(path, "rt");
    if (file == 0) return;

    char buffer[1024];
    while (std::fgets(buffer, sizeof(buffer), file) != 0 && items.size() < kMaximumItems) {
        std::string line = Trim(buffer);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;

        std::vector<std::string> fields;
        std::string::size_type start = 0;
        while (start <= line.size()) {
            const std::string::size_type separator = line.find('|', start);
            fields.push_back(Trim(line.substr(start, separator - start)));
            if (separator == std::string::npos) break;
            start = separator + 1;
        }
        if (fields.size() < 3 || fields[1].empty() || fields[2].empty()) continue;

        const ItemType type = (fields[0] == "app" || fields[0] == "APP") ? ITEM_APP : ITEM_GAME;
        const std::string subtitle = fields.size() > 3 ? fields[3] : (type == ITEM_APP ? "Application" : "Xbox 360 game");
        unsigned long accent = DefaultAccent(items.size());
        if (fields.size() > 4 && !fields[4].empty()) {
            accent = std::strtoul(fields[4].c_str(), 0, 16);
            if ((accent & 0xFF000000UL) == 0) accent |= 0xFF000000UL;
        }
        if (!ContainsPath(items, fields[2])) {
            const std::string artwork = fields.size() > 5 && !fields[5].empty()
                ? fields[5] : ArtworkBeside(fields[2]);
            items.push_back(LibraryItem(MakeId(fields[2]), type, fields[1], fields[2], subtitle, accent, artwork));
        }
    }
    std::fclose(file);
}

void LibraryScanner::ScanDirectory(const std::string& directory,
                                   ItemType type,
                                   int depth,
                                   std::vector<LibraryItem>& items) {
    if (depth < 0 || items.size() >= kMaximumItems) return;

    const std::string executable = directory + "\\default.xex";
    const DWORD attributes = GetFileAttributesA(executable.c_str());
    if (attributes != 0xFFFFFFFFUL && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        if (!ContainsPath(items, executable)) {
            const std::string title = FileName(directory);
            items.push_back(LibraryItem(MakeId(executable), type, title, executable,
                                        type == ITEM_APP ? "Application" : "Xbox 360 game",
                                        DefaultAccent(items.size()), ArtworkBeside(executable)));
        }
        return;
    }

    WIN32_FIND_DATAA data;
    const std::string pattern = directory + "\\*";
    HANDLE handle = FindFirstFileA(pattern.c_str(), &data);
    if (handle == INVALID_HANDLE_VALUE) return;

    do {
        if (items.size() >= kMaximumItems) break;
        if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
        if ((data.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) != 0) continue;
        if (IsDotDirectory(data.cFileName)) continue;
        ScanDirectory(directory + "\\" + data.cFileName, type, depth - 1, items);
    } while (FindNextFileA(handle, &data));

    FindClose(handle);
}

bool LibraryScanner::ContainsPath(const std::vector<LibraryItem>& items, const std::string& path) const {
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (_stricmp(items[i].launchPath.c_str(), path.c_str()) == 0) return true;
    }
    return false;
}

bool LibraryScanner::ContainsScanPath(ItemType type, const std::string& path) const {
    for (std::size_t index = 0; index < scanPaths_.size(); ++index) {
        if (scanPaths_[index].type == type && _stricmp(scanPaths_[index].path.c_str(), path.c_str()) == 0) return true;
    }
    return false;
}

std::string LibraryScanner::MakeId(const std::string& value) const {
    unsigned long hash = 2166136261UL;
    for (std::size_t i = 0; i < value.size(); ++i) {
        unsigned char character = static_cast<unsigned char>(value[i]);
        if (character >= 'A' && character <= 'Z') character = static_cast<unsigned char>(character + ('a' - 'A'));
        hash ^= character;
        hash *= 16777619UL;
    }
    char id[24];
    _snprintf(id, sizeof(id) - 1, "item-%08lx", hash);
    id[sizeof(id) - 1] = '\0';
    return id;
}

} // namespace xexdashboard
