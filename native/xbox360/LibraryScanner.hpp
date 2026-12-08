#ifndef XEX_DASHBOARD_LIBRARY_SCANNER_HPP
#define XEX_DASHBOARD_LIBRARY_SCANNER_HPP

#include "../core/DashboardState.hpp"

#include <string>
#include <vector>

namespace xexdashboard {

struct ScanPath {
    ScanPath(ItemType itemType = ITEM_GAME,
             const std::string& folderPath = std::string(),
             int maximumDepth = 4)
        : type(itemType), path(folderPath), depth(maximumDepth) {}

    ItemType type;
    std::string path;
    int depth;
};

class LibraryScanner {
public:
    LibraryScanner();

    std::vector<LibraryItem> Scan();
    const std::string& GetStatus() const;
    const std::vector<ScanPath>& GetScanPaths() const;
    std::vector<std::string> ListFolders(const std::string& directory) const;
    bool AddScanPath(ItemType type, const std::string& path, int depth);
    bool RemoveScanPath(std::size_t index);

private:
    bool FindHalo3God(std::string& containerPath) const;
    void LoadScanPaths(const char* path);
    bool SaveScanPaths(const char* path) const;
    void AddDefaultScanPaths();
    void LoadConfiguration(const char* path, std::vector<LibraryItem>& items);
    void ScanDirectory(const std::string& directory,
                       ItemType type,
                       int depth,
                       std::vector<LibraryItem>& items);
    bool ContainsPath(const std::vector<LibraryItem>& items, const std::string& path) const;
    bool ContainsScanPath(ItemType type, const std::string& path) const;
    std::string MakeId(const std::string& value) const;
    std::vector<ScanPath> scanPaths_;
    std::string status_;
};

} // namespace xexdashboard

#endif
