#ifndef XEX_DASHBOARD_STATE_HPP
#define XEX_DASHBOARD_STATE_HPP

#include <cstddef>
#include <string>
#include <vector>

namespace xexdashboard {

enum ItemType {
    ITEM_GAME,
    ITEM_APP
};

enum Section {
    SECTION_HOME,
    SECTION_GAMES,
    SECTION_APPS
};

struct LibraryItem {
    LibraryItem(const std::string& itemId,
                ItemType itemType,
                const std::string& itemTitle,
                const std::string& itemLaunchPath = std::string(),
                const std::string& itemSubtitle = std::string(),
                unsigned long itemAccentColor = 0xFF6C5CE7UL,
                const std::string& itemArtworkPath = std::string(),
                const std::string& itemDescription = std::string(),
                const std::string& itemPrimaryMeta = std::string(),
                const std::string& itemSecondaryMeta = std::string(),
                const std::string& itemStatus = std::string(),
                const std::string& itemMark = std::string(),
                const std::string& itemHeroArtworkPath = std::string())
        : id(itemId),
          type(itemType),
          title(itemTitle),
          launchPath(itemLaunchPath),
          subtitle(itemSubtitle),
          accentColor(itemAccentColor),
          artworkPath(itemArtworkPath),
          description(itemDescription),
          primaryMeta(itemPrimaryMeta),
          secondaryMeta(itemSecondaryMeta),
          status(itemStatus),
          mark(itemMark),
          heroArtworkPath(itemHeroArtworkPath) {}

    std::string id;
    ItemType type;
    std::string title;
    std::string launchPath;
    std::string subtitle;
    unsigned long accentColor;
    std::string artworkPath;
    std::string description;
    std::string primaryMeta;
    std::string secondaryMeta;
    std::string status;
    std::string mark;
    std::string heroArtworkPath;
};

class DashboardState {
public:
    DashboardState();

    void SetLibrary(const std::vector<LibraryItem>& items);
    void SetSection(Section section);
    void MoveSelection(int delta);
    bool SelectById(const std::string& id);

    Section GetSection() const;
    const std::vector<LibraryItem>& GetVisibleItems() const;
    const LibraryItem* GetSelectedItem() const;
    std::size_t GetSelectedIndex() const;

private:
    void RebuildVisibleItems();
    void RepairSelection(const std::string& preferredId);

    std::vector<LibraryItem> library_;
    std::vector<LibraryItem> visibleItems_;
    Section section_;
    std::size_t selectedIndex_;
};

} // namespace xexdashboard

#endif
