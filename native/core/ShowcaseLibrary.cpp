#include "ShowcaseLibrary.hpp"

namespace xexdashboard {

namespace {

LibraryItem ShowcaseItem(const char* id, ItemType type, const char* title,
                         const char* subtitle, unsigned long accent,
                         const char* artwork, const char* description,
                         const char* primaryMeta, const char* secondaryMeta,
                         const char* status, const char* mark) {
    return LibraryItem(id, type, title, std::string(), subtitle, accent, artwork,
                       description, primaryMeta, secondaryMeta, status, mark,
                       "game:\\media\\hero-ambient.png");
}

} // namespace

std::vector<LibraryItem> BuildShowcaseLibrary() {
    std::vector<LibraryItem> items;
    items.push_back(ShowcaseItem(
        "showcase-halo-3", ITEM_GAME, "Halo 3", "Finish the fight",
        0xFF9FDFC7UL, "game:\\media\\halo3-art.png",
        "Finish the fight. Return to the campaign or jump straight back into multiplayer.",
        "Last played today", "Campaign / The Covenant", "Quick resume", "03"));
    items.push_back(ShowcaseItem(
        "showcase-forza", ITEM_GAME, "Forza Horizon", "Drive your way",
        0xFFFF8B60UL, "game:\\media\\forza-art.png",
        "The festival is open. Pick a car, chase the sunset, and take on your next event.",
        "Played yesterday", "Festival / Colorado", "Disc ready", "H"));
    items.push_back(ShowcaseItem(
        "showcase-skate", ITEM_GAME, "Skate 3", "Build your team",
        0xFFFF4B45UL, "game:\\media\\skate3-art.png",
        "Drop into Port Carverton and create the ultimate skate team, one spot at a time.",
        "Played 3 days ago", "Career / Downtown", "Installed", "3"));
    items.push_back(ShowcaseItem(
        "showcase-minecraft", ITEM_GAME, "Minecraft", "Create anything",
        0xFF9DE068UL, "game:\\media\\minecraft-art.png",
        "Your worlds are waiting. Build, explore, and survive alone or with friends.",
        "Played last week", "Survival / Luna's world", "Installed", "+"));
    items.push_back(ShowcaseItem(
        "showcase-red-dead", ITEM_GAME, "Red Dead Redemption", "The dying West",
        0xFFFF7B56UL, "game:\\media\\reddead-art.png",
        "Ride across a vast frontier as John Marston hunts the remnants of his old gang.",
        "Played 2 weeks ago", "Story / Nuevo Paraiso", "Disc ready", "R"));
    items.push_back(ShowcaseItem(
        "showcase-black-ops", ITEM_GAME, "Black Ops II", "The future is black",
        0xFFFF9D3FUL, "game:\\media\\blackops-art.png",
        "Jump into campaign, zombies, or multiplayer from one streamlined launch point.",
        "Not played recently", "Multiplayer installed", "Installed", "II"));
    items.push_back(ShowcaseItem(
        "showcase-files", ITEM_APP, "File Manager", "Browse console storage",
        0xFF69B7FFUL, "game:\\media\\files-art.png",
        "Browse internal storage and USB devices, copy files, and launch executables directly.",
        "System app", "HDD1 / USB0", "System", "//"));
    items.push_back(ShowcaseItem(
        "showcase-system", ITEM_APP, "System Info", "Console at a glance",
        0xFFB896FFUL, "game:\\media\\system-art.png",
        "View temperatures, storage usage, network status, and active system patches.",
        "System app", "XeUnshackle active", "System", "i"));
    return items;
}

} // namespace xexdashboard
