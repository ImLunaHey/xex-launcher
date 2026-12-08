#include "../core/DashboardState.hpp"
#include "../core/ShowcaseLibrary.hpp"
#include "GodLauncher.hpp"
#include "LibraryScanner.hpp"
#include "ResidentRuntimeLoader.hpp"
#include "Renderer.hpp"
#include "StorageMounts.hpp"

#include <xtl.h>

#include <cstdio>
#include <string>
#include <vector>

namespace xexdashboard {

namespace {

const DWORD kRepeatDelay = 310;
const DWORD kRepeatInterval = 105;

void AppendLauncherLog(const char* message) {
    OutputDebugStringA(message);
    FILE* file = std::fopen("game:\\xex-dashboard.log", "at");
    if (file == 0) return;
    std::fputs(message, file);
    std::fclose(file);
}

class Application {
public:
    Application()
        : previousButtons_(0),
          previousDirection_(0),
          nextRepeat_(0),
          godLaunchPending_(false),
          godLaunchStartedAt_(0),
          showHelp_(false),
          running_(true),
          status_("Starting xex-dashboard") {
        settings_.scanPaths = &scanner_.GetScanPaths();
        settings_.folders = &folderEntries_;
    }

    void Run() {
        MountStorageDevices();
        if (!renderer_.Initialize()) {
            OutputDebugStringA("xex-dashboard: Direct3D initialization failed\n");
            return;
        }
        char renderMessage[160];
        _snprintf(renderMessage, sizeof(renderMessage) - 1,
                  "xex-dashboard: renderer logical=%ux%u backbuffer=%ux%u scale=%u%%\n",
                  renderer_.GetWidth(), renderer_.GetHeight(),
                  renderer_.GetOutputWidth(), renderer_.GetOutputHeight(),
                  renderer_.GetRenderScalePercent());
        renderMessage[sizeof(renderMessage) - 1] = '\0';
        AppendLauncherLog(renderMessage);
        Rescan();

        while (running_) {
            if (godLaunchPending_) {
                DWORD result = ERROR_SUCCESS;
                if (PollGodLaunchReturn(result)) {
                    godLaunchPending_ = false;
                    char message[128];
                    _snprintf(message, sizeof(message) - 1,
                              "Halo 3 launch returned error 0x%08lX",
                              static_cast<unsigned long>(result));
                    message[sizeof(message) - 1] = '\0';
                    status_ = message;
                } else if (GetTickCount() - godLaunchStartedAt_ >= 15000) {
                    godLaunchPending_ = false;
                    status_ = "Halo 3 did not take over after 15 seconds; check the log";
                    AppendLauncherLog("xex-dashboard: GOD launch timed out waiting for title transition\n");
                } else {
                    // The XDK requires minimal activity while XAM mounts and
                    // transitions the package. In particular, do not render.
                    Sleep(25);
                    continue;
                }
            }
            Update();
            renderer_.Render(state_, status_, showHelp_, ActiveSettings());
            Sleep(8);
        }
    }

private:
    void Rescan() {
        status_ = "Scanning HDD and USB libraries...";
        renderer_.Render(state_, status_, showHelp_, ActiveSettings());
        std::vector<LibraryItem> items = scanner_.Scan();
        const DWORD showcaseAttributes = GetFileAttributesA("game:\\showcase.ini");
        if (items.empty() && showcaseAttributes != 0xFFFFFFFFUL &&
            (showcaseAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            items = BuildShowcaseLibrary();
            status_ = "Showcase library / emulator preview";
            AppendLauncherLog("xex-dashboard: showcase.ini detected; using visual fixture\n");
        } else {
            status_ = scanner_.GetStatus();
        }
        state_.SetLibrary(items);
    }

    void ChangeSection(int delta) {
        int section = settings_.page == SETTINGS_HOME ? 3 : static_cast<int>(state_.GetSection());
        section += delta;
        if (section < 0) section = 3;
        if (section > 3) section = 0;
        if (section == 3) {
            OpenSettingsHome();
        } else {
            settings_.page = SETTINGS_CLOSED;
            state_.SetSection(static_cast<Section>(section));
            previousDirection_ = 0;
        }
    }

    void LaunchSelected() {
        const LibraryItem* item = state_.GetSelectedItem();
        if (item == 0 || item->launchPath.empty()) {
            status_ = "Nothing selected";
            return;
        }
        char selectionMessage[760];
        _snprintf(selectionMessage, sizeof(selectionMessage) - 1,
                  "xex-dashboard: A pressed item=%s title=%s path=%s\n",
                  item->id.c_str(), item->title.c_str(), item->launchPath.c_str());
        selectionMessage[sizeof(selectionMessage) - 1] = '\0';
        AppendLauncherLog(selectionMessage);
        const bool halo3God = item->id == "halo3-god";
        const bool gameItem = item->type == ITEM_GAME;
        if (gameItem) {
            std::string runtimeStatus;
            const bool runtimeLoaded = EnsureResidentRuntime(runtimeStatus);
            status_ = runtimeLoaded ? "Runtime ready; launching " + item->title + "..."
                                    : "Runtime unavailable; launching " + item->title + " anyway...";
            OutputDebugStringA(runtimeStatus.c_str());
            OutputDebugStringA("\n");
        } else {
            status_ = "Launching " + item->title + "...";
        }
        renderer_.Render(state_, status_, showHelp_, ActiveSettings());

        if (halo3God) {
            std::string launchDetail;
            if (!BeginGodLaunch(item->launchPath, launchDetail)) {
                status_ = launchDetail;
                return;
            }
            godLaunchPending_ = true;
            godLaunchStartedAt_ = GetTickCount();
            return;
        }

        XLaunchNewImage(item->launchPath.c_str(), 0);
    }

    void ReturnToSystemDashboard() {
        status_ = "Returning to the Xbox dashboard...";
        renderer_.Render(state_, status_, showHelp_, ActiveSettings());
        XLaunchNewImage(XLAUNCH_KEYWORD_DEFAULT_APP, 0);
    }

    int ReadDirection(const XINPUT_GAMEPAD& gamepad) const {
        if ((gamepad.wButtons & XINPUT_GAMEPAD_DPAD_LEFT) != 0 || gamepad.sThumbLX < -16000) return -1;
        if ((gamepad.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) != 0 || gamepad.sThumbLX > 16000) return 1;
        return 0;
    }

    int ReadVerticalDirection(const XINPUT_GAMEPAD& gamepad) const {
        if ((gamepad.wButtons & XINPUT_GAMEPAD_DPAD_UP) != 0 || gamepad.sThumbLY > 16000) return -1;
        if ((gamepad.wButtons & XINPUT_GAMEPAD_DPAD_DOWN) != 0 || gamepad.sThumbLY < -16000) return 1;
        return 0;
    }

    const SettingsView* ActiveSettings() const {
        return settings_.page == SETTINGS_CLOSED ? 0 : &settings_;
    }

    std::size_t SettingsRowCount() const {
        if (settings_.page == SETTINGS_HOME) return 5;
        if (settings_.page == SETTINGS_LIBRARY) return scanner_.GetScanPaths().size() + 3;
        if (settings_.page == SETTINGS_FOLDER_PICKER) {
            return folderEntries_.size() + (settings_.currentPath.empty() ? 0 : 1);
        }
        return 0;
    }

    void MoveSettingsSelection(int delta) {
        const std::size_t count = SettingsRowCount();
        if (count == 0 || delta == 0) return;
        long next = static_cast<long>(settings_.selectedIndex) + delta;
        if (next < 0) next = static_cast<long>(count - 1);
        if (next >= static_cast<long>(count)) next = 0;
        settings_.selectedIndex = static_cast<std::size_t>(next);
    }

    void OpenSettingsHome() {
        showHelp_ = false;
        settings_.page = SETTINGS_HOME;
        settings_.selectedIndex = 0;
        previousDirection_ = 0;
        status_ = "Settings";
    }

    void OpenLibrarySettings() {
        settings_.page = SETTINGS_LIBRARY;
        settings_.selectedIndex = 0;
        settings_.scanPaths = &scanner_.GetScanPaths();
        previousDirection_ = 0;
        status_ = "Manage content discovery folders";
    }

    void OpenFolderPicker(ItemType type, const std::string& path) {
        settings_.page = SETTINGS_FOLDER_PICKER;
        settings_.pickerType = type;
        settings_.currentPath = path;
        folderEntries_ = scanner_.ListFolders(path);
        settings_.folders = &folderEntries_;
        settings_.selectedIndex = 0;
        previousDirection_ = 0;
        status_ = path.empty() ? "Choose a storage device" : "Choose this folder or browse deeper";
    }

    void SettingsBack() {
        if (settings_.page == SETTINGS_FOLDER_PICKER) {
            if (settings_.currentPath.empty()) {
                OpenLibrarySettings();
                return;
            }
            const std::string::size_type slash = settings_.currentPath.find_last_of('\\');
            OpenFolderPicker(settings_.pickerType,
                             slash == std::string::npos ? std::string() : settings_.currentPath.substr(0, slash));
            return;
        }
        if (settings_.page == SETTINGS_LIBRARY) {
            OpenSettingsHome();
            return;
        }
        settings_.page = SETTINGS_CLOSED;
        previousDirection_ = 0;
        status_ = scanner_.GetStatus();
    }

    void ActivateSettingsRow() {
        if (settings_.page == SETTINGS_HOME) {
            if (settings_.selectedIndex == 1) OpenLibrarySettings();
            else status_ = "This settings page is not implemented yet";
            return;
        }
        if (settings_.page == SETTINGS_LIBRARY) {
            const std::size_t pathCount = scanner_.GetScanPaths().size();
            if (settings_.selectedIndex == 0) {
                OpenFolderPicker(ITEM_GAME, std::string());
            } else if (settings_.selectedIndex == 1) {
                OpenFolderPicker(ITEM_APP, std::string());
            } else if (settings_.selectedIndex < pathCount + 2) {
                status_ = "Press X to remove this discovery folder";
            } else {
                Rescan();
                status_ = scanner_.GetStatus();
            }
            return;
        }
        if (settings_.page != SETTINGS_FOLDER_PICKER) return;

        if (!settings_.currentPath.empty() && settings_.selectedIndex == 0) {
            if (scanner_.AddScanPath(settings_.pickerType, settings_.currentPath, 4)) {
                Rescan();
                OpenLibrarySettings();
                status_ = "Folder added and library rescanned";
            } else {
                status_ = scanner_.GetStatus();
            }
            return;
        }

        const std::size_t folderIndex = settings_.selectedIndex - (settings_.currentPath.empty() ? 0 : 1);
        if (folderIndex >= folderEntries_.size()) return;
        const std::string next = settings_.currentPath.empty()
            ? folderEntries_[folderIndex]
            : settings_.currentPath + "\\" + folderEntries_[folderIndex];
        OpenFolderPicker(settings_.pickerType, next);
    }

    void RemoveSelectedScanPath() {
        if (settings_.page != SETTINGS_LIBRARY) return;
        const std::size_t pathCount = scanner_.GetScanPaths().size();
        if (settings_.selectedIndex < 2 || settings_.selectedIndex >= pathCount + 2) return;
        scanner_.RemoveScanPath(settings_.selectedIndex - 2);
        status_ = scanner_.GetStatus();
        if (settings_.selectedIndex >= SettingsRowCount()) settings_.selectedIndex = SettingsRowCount() - 1;
    }

    void Update() {
        XINPUT_STATE input;
        ZeroMemory(&input, sizeof(input));
        if (XInputGetState(0, &input) != ERROR_SUCCESS) {
            previousButtons_ = 0;
            previousDirection_ = 0;
            status_ = "Connect a controller";
            return;
        }

        const WORD buttons = input.Gamepad.wButtons;
        const WORD pressed = static_cast<WORD>(buttons & ~previousButtons_);
        const int direction = settings_.page == SETTINGS_CLOSED
            ? ReadDirection(input.Gamepad) : ReadVerticalDirection(input.Gamepad);
        const DWORD now = GetTickCount();

        if (direction != 0) {
            if (direction != previousDirection_) {
                if (settings_.page == SETTINGS_CLOSED) state_.MoveSelection(direction);
                else MoveSettingsSelection(direction);
                nextRepeat_ = now + kRepeatDelay;
            } else if (now >= nextRepeat_) {
                if (settings_.page == SETTINGS_CLOSED) state_.MoveSelection(direction);
                else MoveSettingsSelection(direction);
                nextRepeat_ = now + kRepeatInterval;
            }
        }

        if ((pressed & XINPUT_GAMEPAD_START) != 0) {
            if (settings_.page == SETTINGS_CLOSED) OpenSettingsHome();
            else settings_.page = SETTINGS_CLOSED;
        }
        if ((pressed & XINPUT_GAMEPAD_BACK) != 0 && settings_.page == SETTINGS_CLOSED) showHelp_ = !showHelp_;

        if (settings_.page != SETTINGS_CLOSED) {
            if ((pressed & XINPUT_GAMEPAD_A) != 0) ActivateSettingsRow();
            if ((pressed & XINPUT_GAMEPAD_B) != 0) SettingsBack();
            if ((pressed & XINPUT_GAMEPAD_X) != 0) RemoveSelectedScanPath();
            if ((pressed & XINPUT_GAMEPAD_Y) != 0 && settings_.page == SETTINGS_LIBRARY) Rescan();
            if (settings_.page == SETTINGS_HOME && (pressed & XINPUT_GAMEPAD_LEFT_SHOULDER) != 0) ChangeSection(-1);
            if (settings_.page == SETTINGS_HOME && (pressed & XINPUT_GAMEPAD_RIGHT_SHOULDER) != 0) ChangeSection(1);
        } else if (showHelp_) {
            if ((pressed & XINPUT_GAMEPAD_B) != 0) showHelp_ = false;
        } else {
            if ((pressed & XINPUT_GAMEPAD_A) != 0) LaunchSelected();
            if ((pressed & XINPUT_GAMEPAD_B) != 0) ReturnToSystemDashboard();
            if ((pressed & XINPUT_GAMEPAD_LEFT_SHOULDER) != 0) ChangeSection(-1);
            if ((pressed & XINPUT_GAMEPAD_RIGHT_SHOULDER) != 0) ChangeSection(1);
            if ((pressed & XINPUT_GAMEPAD_Y) != 0) Rescan();
        }

        previousButtons_ = buttons;
        previousDirection_ = direction;
    }

    Renderer renderer_;
    LibraryScanner scanner_;
    DashboardState state_;
    WORD previousButtons_;
    int previousDirection_;
    DWORD nextRepeat_;
    bool godLaunchPending_;
    DWORD godLaunchStartedAt_;
    bool showHelp_;
    bool running_;
    std::string status_;
    SettingsView settings_;
    std::vector<std::string> folderEntries_;
};

} // namespace

} // namespace xexdashboard

#ifdef XEX_DASHBOARD_HOST_SYNTAX
int XexDashboardMainForSyntax() {
#else
VOID __cdecl main() {
#endif
    xexdashboard::Application application;
    application.Run();
#ifdef XEX_DASHBOARD_HOST_SYNTAX
    return 0;
#endif
}
