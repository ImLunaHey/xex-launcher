#ifndef XEX_DASHBOARD_RENDERER_HPP
#define XEX_DASHBOARD_RENDERER_HPP

#include "../core/DashboardState.hpp"
#include "LibraryScanner.hpp"

#include <xtl.h>

#ifdef _XBOX
#include <d3dx9.h>
#include <xui.h>
#endif

#include <string>
#include <vector>

namespace xexdashboard {

enum SettingsPage {
    SETTINGS_CLOSED,
    SETTINGS_HOME,
    SETTINGS_LIBRARY,
    SETTINGS_FOLDER_PICKER
};

struct SettingsView {
    SettingsView()
        : page(SETTINGS_CLOSED), selectedIndex(0), pickerType(ITEM_GAME),
          scanPaths(0), folders(0) {}

    SettingsPage page;
    std::size_t selectedIndex;
    ItemType pickerType;
    std::string currentPath;
    const std::vector<ScanPath>* scanPaths;
    const std::vector<std::string>* folders;
};

class Renderer {
public:
    Renderer();
    ~Renderer();

    bool Initialize();
    void Shutdown();
    void Render(const DashboardState& state, const std::string& status, bool showHelp,
                const SettingsView* settings = 0);

    unsigned int GetWidth() const;
    unsigned int GetHeight() const;
    unsigned int GetOutputWidth() const;
    unsigned int GetOutputHeight() const;
    unsigned int GetRenderScalePercent() const;

private:
#ifdef _XBOX
    struct TextureEntry {
        std::string path;
        HXUIBRUSH brush;
        DWORD lastUsed;
    };

    bool InitializeModernAssets(D3DPRESENT_PARAMETERS& parameters);
    void ShutdownModernAssets();
    HXUIFONT FontForScale(int scale) const;
    std::wstring ToWide(const std::string& text) const;
    std::wstring ToLocator(const std::string& path) const;
    void DrawTexture(HXUIBRUSH brush, int x, int y, int width, int height,
                     D3DCOLOR color, float u0, float v0, float u1, float v1);
    HXUIBRUSH TextureForArtwork(const std::string& path);
#endif

    void FillRect(int x, int y, int width, int height, D3DCOLOR color);
    void OutlineRect(int x, int y, int width, int height, int thickness, D3DCOLOR color);
    void RoundedRect(int x, int y, int width, int height, int radius, D3DCOLOR color);
    void DrawAmbientOrb(int centerX, int centerY, int radiusX, int radiusY, D3DCOLOR accent);
    void DrawText(const std::string& text, int x, int y, int scale, D3DCOLOR color);
    void DrawTextWrapped(const std::string& text, int x, int y, int maximumWidth,
                         int scale, int lineHeight, int maximumLines, D3DCOLOR color);
    int TextWidth(const std::string& text, int scale) const;
    std::string Truncate(const std::string& text, std::size_t maximum) const;
    std::string ItemMark(const LibraryItem& item) const;
    std::string ItemLocation(const LibraryItem& item) const;
    const char* Glyph(char character) const;
    void DrawBackground(D3DCOLOR accent);
    void DrawNavigation(const DashboardState& state, bool settingsActive);
    void DrawHero(const LibraryItem* item);
    void DrawLibrary(const DashboardState& state);
    void DrawFooter(const std::string& status);
    void DrawControllerBadge(const char* label, int x, int y, D3DCOLOR color);
    void DrawHelpPanel();
    void DrawSettingsPanel(const SettingsView& settings, D3DCOLOR accent);
    void DrawSettingsRow(const std::string& primary, const std::string& secondary,
                         int x, int y, int width, bool selected, D3DCOLOR accent);
    int ToOutputCoordinate(int logicalCoordinate) const;

    LPDIRECT3D9 direct3d_;
    D3DDevice* device_;
    // Layout remains in the original 1280x720 logical coordinate space. The
    // output fields describe the real backbuffer and renderScale_ converts
    // every primitive into native output pixels.
    unsigned int width_;
    unsigned int height_;
    unsigned int outputWidth_;
    unsigned int outputHeight_;
    float renderScale_;
    int safeX_;
    int safeY_;
#ifdef _XBOX
    bool modernAssetsReady_;
    bool xuiRuntimeReady_;
    bool xuiRenderReady_;
    HXUIDC fontDc_;
    HXUIFONT fontSmall_;
    HXUIFONT fontBody_;
    HXUIFONT fontHeading_;
    HXUIFONT fontTitle_;
    HXUIFONT fontDisplay_;
    HXUIFONT fontMark_;
    HXUIFONT fontHeroMark_;
    HXUIFONT fontButton_;
    HXUIFONT fontUiSemibold_;
    HXUIBRUSH solidBrush_;
    HXUIBRUSH backgroundBrush_;
    HXUIBRUSH cornerTopLeftBrush_;
    HXUIBRUSH cornerTopRightBrush_;
    HXUIBRUSH cornerBottomLeftBrush_;
    HXUIBRUSH cornerBottomRightBrush_;
    HXUIBRUSH circleBrush_;
    bool modernFrameActive_;
    std::vector<TextureEntry> artworkTextures_;
#endif
};

} // namespace xexdashboard

#endif
