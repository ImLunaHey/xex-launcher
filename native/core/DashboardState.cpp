#include "DashboardState.hpp"

namespace xexdashboard {

DashboardState::DashboardState()
    : section_(SECTION_HOME), selectedIndex_(0) {}

void DashboardState::SetLibrary(const std::vector<LibraryItem>& items) {
    const LibraryItem* selected = GetSelectedItem();
    const std::string preferredId = selected != 0 ? selected->id : std::string();
    library_ = items;
    RebuildVisibleItems();
    RepairSelection(preferredId);
}

void DashboardState::SetSection(Section section) {
    const LibraryItem* selected = GetSelectedItem();
    const std::string preferredId = selected != 0 ? selected->id : std::string();
    section_ = section;
    RebuildVisibleItems();
    RepairSelection(preferredId);
}

void DashboardState::MoveSelection(int delta) {
    if (visibleItems_.empty() || delta == 0) return;

    long next = static_cast<long>(selectedIndex_) + delta;
    if (next < 0) next = 0;
    const long last = static_cast<long>(visibleItems_.size() - 1);
    if (next > last) next = last;
    selectedIndex_ = static_cast<std::size_t>(next);
}

bool DashboardState::SelectById(const std::string& id) {
    for (std::size_t i = 0; i < visibleItems_.size(); ++i) {
        if (visibleItems_[i].id == id) {
            selectedIndex_ = i;
            return true;
        }
    }
    return false;
}

Section DashboardState::GetSection() const {
    return section_;
}

const std::vector<LibraryItem>& DashboardState::GetVisibleItems() const {
    return visibleItems_;
}

const LibraryItem* DashboardState::GetSelectedItem() const {
    if (visibleItems_.empty() || selectedIndex_ >= visibleItems_.size()) return 0;
    return &visibleItems_[selectedIndex_];
}

std::size_t DashboardState::GetSelectedIndex() const {
    return selectedIndex_;
}

void DashboardState::RebuildVisibleItems() {
    visibleItems_.clear();
    for (std::size_t i = 0; i < library_.size(); ++i) {
        const LibraryItem& item = library_[i];
        if (section_ == SECTION_HOME ||
            (section_ == SECTION_GAMES && item.type == ITEM_GAME) ||
            (section_ == SECTION_APPS && item.type == ITEM_APP)) {
            visibleItems_.push_back(item);
        }
    }
}

void DashboardState::RepairSelection(const std::string& preferredId) {
    selectedIndex_ = 0;
    if (preferredId.empty()) return;
    SelectById(preferredId);
}

} // namespace xexdashboard
