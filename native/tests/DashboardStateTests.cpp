#include "DashboardState.hpp"

#include <cassert>
#include <iostream>
#include <vector>

using namespace xexdashboard;

int main() {
    std::vector<LibraryItem> items;
    items.push_back(LibraryItem("halo-3", ITEM_GAME, "Halo 3", "Hdd1:\\Games\\Halo 3\\default.xex", "Last played today", 0xFF42D392UL, "Hdd1:\\Games\\Halo 3\\tile.png"));
    items.push_back(LibraryItem("forza-horizon", ITEM_GAME, "Forza Horizon"));
    items.push_back(LibraryItem("file-manager", ITEM_APP, "File Manager"));

    DashboardState state;
    state.SetLibrary(items);
    assert(state.GetVisibleItems().size() == 3);
    assert(state.GetSelectedItem()->id == "halo-3");
    assert(state.GetSelectedItem()->launchPath == "Hdd1:\\Games\\Halo 3\\default.xex");
    assert(state.GetSelectedItem()->accentColor == 0xFF42D392UL);
    assert(state.GetSelectedItem()->artworkPath == "Hdd1:\\Games\\Halo 3\\tile.png");

    state.MoveSelection(1);
    assert(state.GetSelectedItem()->id == "forza-horizon");
    state.MoveSelection(100);
    assert(state.GetSelectedItem()->id == "file-manager");
    state.MoveSelection(-100);
    assert(state.GetSelectedItem()->id == "halo-3");

    state.SelectById("file-manager");
    state.SetSection(SECTION_GAMES);
    assert(state.GetVisibleItems().size() == 2);
    assert(state.GetSelectedItem()->id == "halo-3");

    state.SetSection(SECTION_APPS);
    assert(state.GetVisibleItems().size() == 1);
    assert(state.GetSelectedItem()->id == "file-manager");

    std::cout << "xex-dashboard native core tests passed\n";
    return 0;
}
