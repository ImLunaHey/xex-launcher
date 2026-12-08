#include "Renderer.hpp"
#include "DesignSpec.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace xexdashboard {

namespace {

D3DCOLOR Mix(D3DCOLOR first, D3DCOLOR second, unsigned int amount, unsigned int total) {
    const unsigned int inverse = total - amount;
    const unsigned int r = (((first >> 16) & 0xFF) * inverse + ((second >> 16) & 0xFF) * amount) / total;
    const unsigned int g = (((first >> 8) & 0xFF) * inverse + ((second >> 8) & 0xFF) * amount) / total;
    const unsigned int b = ((first & 0xFF) * inverse + (second & 0xFF) * amount) / total;
    return D3DCOLOR_ARGB(0xFF, r, g, b);
}

} // namespace

Renderer::Renderer()
    : direct3d_(0), device_(0), width_(1280), height_(720),
      outputWidth_(1280), outputHeight_(720), renderScale_(1.0f),
      safeX_(54), safeY_(38)
#ifdef _XBOX
    , modernAssetsReady_(false), xuiRuntimeReady_(false), xuiRenderReady_(false),
      fontDc_(0), fontSmall_(0), fontBody_(0), fontHeading_(0), fontTitle_(0),
      fontDisplay_(0), fontMark_(0), fontHeroMark_(0), fontButton_(0), fontUiSemibold_(0),
      solidBrush_(0), backgroundBrush_(0), cornerTopLeftBrush_(0),
      cornerTopRightBrush_(0), cornerBottomLeftBrush_(0), cornerBottomRightBrush_(0),
      circleBrush_(0), modernFrameActive_(false)
#endif
{}

Renderer::~Renderer() {
    Shutdown();
}

bool Renderer::Initialize() {
    direct3d_ = Direct3DCreate9(D3D_SDK_VERSION);
    if (direct3d_ == 0) return false;

    XVIDEO_MODE videoMode;
    ZeroMemory(&videoMode, sizeof(videoMode));
    XGetVideoMode(&videoMode);
    width_ = videoMode.dwDisplayWidth >= 1280 ? 1280 : 640;
    height_ = videoMode.dwDisplayWidth >= 1280 ? 720 : 480;
    const DWORD forceAttributes = GetFileAttributesA("game:\\force-1080p.ini");
    const bool forceFullHd = forceAttributes != static_cast<DWORD>(-1) &&
                             (forceAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
    const bool displaySupportsFullHd = videoMode.dwDisplayWidth >= 1920 &&
                                       videoMode.dwDisplayHeight >= 1080;
    const bool requestFullHd = width_ >= 1280 && (displaySupportsFullHd || forceFullHd);
    outputWidth_ = requestFullHd ? 1920 : width_;
    outputHeight_ = requestFullHd ? 1080 : height_;
    renderScale_ = requestFullHd ? 1.5f : 1.0f;
    safeX_ = width_ >= 1280 ? design::kSafeX : static_cast<int>(width_ * 52 / 1000);
    safeY_ = static_cast<int>(height_ * 32 / 1000);

    D3DPRESENT_PARAMETERS parameters;
    ZeroMemory(&parameters, sizeof(parameters));
    parameters.BackBufferWidth = outputWidth_;
    parameters.BackBufferHeight = outputHeight_;
    parameters.BackBufferFormat = D3DFMT_A8R8G8B8;
    parameters.BackBufferCount = 1;
    parameters.MultiSampleType = D3DMULTISAMPLE_NONE;
    parameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
    parameters.Windowed = FALSE;
    parameters.EnableAutoDepthStencil = FALSE;
    parameters.PresentationInterval = D3DPRESENT_INTERVAL_ONE;

    HRESULT result = direct3d_->CreateDevice(
        0, D3DDEVTYPE_HAL, 0, D3DCREATE_HARDWARE_VERTEXPROCESSING,
        &parameters, &device_);

    // A display or emulator can report 1080p while rejecting a full-HD title
    // surface. Keep the launcher usable by retrying its proven 720p path.
    if ((!SUCCEEDED(result) || device_ == 0) && requestFullHd) {
        outputWidth_ = width_;
        outputHeight_ = height_;
        renderScale_ = 1.0f;
        parameters.BackBufferWidth = outputWidth_;
        parameters.BackBufferHeight = outputHeight_;
        device_ = 0;
        result = direct3d_->CreateDevice(
            0, D3DDEVTYPE_HAL, 0, D3DCREATE_HARDWARE_VERTEXPROCESSING,
            &parameters, &device_);
    }
    if (!SUCCEEDED(result) || device_ == 0) return false;

    char renderMessage[224];
    _snprintf(renderMessage, sizeof(renderMessage) - 1,
              "xex-dashboard: video mode=%lux%lu logical=%ux%u backbuffer=%ux%u scale=%u%% forced=%u\n",
              videoMode.dwDisplayWidth, videoMode.dwDisplayHeight, width_, height_,
              outputWidth_, outputHeight_, static_cast<unsigned int>(renderScale_ * 100.0f + 0.5f),
              forceFullHd ? 1U : 0U);
    renderMessage[sizeof(renderMessage) - 1] = '\0';
    OutputDebugStringA(renderMessage);
#ifdef _XBOX
    modernAssetsReady_ = InitializeModernAssets(parameters);
#endif
    return true;
}

void Renderer::Shutdown() {
#ifdef _XBOX
    ShutdownModernAssets();
#endif
    if (device_ != 0) {
        device_->Release();
        device_ = 0;
    }
    if (direct3d_ != 0) {
        direct3d_->Release();
        direct3d_ = 0;
    }
}

void Renderer::Render(const DashboardState& state, const std::string& status, bool showHelp,
                      const SettingsView* settings) {
    if (device_ == 0) return;
#ifdef _XBOX
    modernFrameActive_ = false;
    if (modernAssetsReady_ && SUCCEEDED(XuiRenderBegin(fontDc_, 0xFF05080DUL))) {
        D3DXMATRIX view;
        D3DXMatrixIdentity(&view);
        XuiRenderSetViewTransform(fontDc_, &view);
        modernFrameActive_ = true;
    }
#endif
    const LibraryItem* selected = state.GetSelectedItem();
    const D3DCOLOR accent = selected != 0 ? static_cast<D3DCOLOR>(selected->accentColor) : 0xFF7667F5UL;

    DrawBackground(accent);
    DrawNavigation(state, settings != 0 && settings->page != SETTINGS_CLOSED);
    DrawHero(selected);
    DrawLibrary(state);
    DrawFooter(status);
    if (showHelp) DrawHelpPanel();
    if (settings != 0 && settings->page != SETTINGS_CLOSED) DrawSettingsPanel(*settings, accent);
#ifdef _XBOX
    if (modernFrameActive_) {
        XuiRenderEnd(fontDc_);
        XuiRenderPresent(fontDc_, 0, 0, 0);
        modernFrameActive_ = false;
    }
#endif
    device_->Present(0, 0, 0, 0);
}

unsigned int Renderer::GetWidth() const { return width_; }
unsigned int Renderer::GetHeight() const { return height_; }
unsigned int Renderer::GetOutputWidth() const { return outputWidth_; }
unsigned int Renderer::GetOutputHeight() const { return outputHeight_; }
unsigned int Renderer::GetRenderScalePercent() const {
    return static_cast<unsigned int>(renderScale_ * 100.0f + 0.5f);
}

int Renderer::ToOutputCoordinate(int logicalCoordinate) const {
    const float scaled = static_cast<float>(logicalCoordinate) * renderScale_;
    return static_cast<int>(scaled + (scaled >= 0.0f ? 0.5f : -0.5f));
}

#ifdef _XBOX
bool Renderer::InitializeModernAssets(D3DPRESENT_PARAMETERS& parameters) {
    HRESULT result = XuiRenderInitShared(device_, &parameters, XuiD3DXTextureLoader);
    if (FAILED(result)) return false;
    xuiRenderReady_ = true;

    result = XuiRenderCreateDC(&fontDc_);
    if (FAILED(result)) {
        ShutdownModernAssets();
        return false;
    }

    XUIInitParams initParams = { 0 };
    XUI_INIT_PARAMS(initParams);
    result = XuiInit(&initParams);
    if (FAILED(result)) {
        ShutdownModernAssets();
        return false;
    }
    xuiRuntimeReady_ = true;

    TypefaceDescriptor regular = { 0 };
    regular.szTypeface = L"Inter Regular";
    regular.szLocator = L"file://game:/media/Inter-Regular.ttf";
    result = XuiRegisterTypeface(&regular, TRUE);
    if (FAILED(result)) {
        ShutdownModernAssets();
        return false;
    }

    TypefaceDescriptor semibold = { 0 };
    semibold.szTypeface = L"Inter SemiBold";
    semibold.szLocator = L"file://game:/media/Inter-SemiBold.ttf";
    result = XuiRegisterTypeface(&semibold, TRUE);
    if (FAILED(result)) {
        ShutdownModernAssets();
        return false;
    }

    // XUI font sizes are points while the browser spec is measured in CSS
    // pixels. Use the 0.75 conversion so the native typography matches at
    // 1280x720 instead of rendering roughly one third too large.
    if (FAILED(XuiCreateFont(L"Inter Regular", 8.25f * renderScale_, XUI_FONT_STYLE_NORMAL, 0, &fontSmall_)) ||
        FAILED(XuiCreateFont(L"Inter Regular", 10.5f * renderScale_, XUI_FONT_STYLE_NORMAL, 0, &fontBody_)) ||
        FAILED(XuiCreateFont(L"Inter SemiBold", 15.0f * renderScale_, XUI_FONT_STYLE_NORMAL, 0, &fontHeading_)) ||
        FAILED(XuiCreateFont(L"Inter SemiBold", 22.5f * renderScale_, XUI_FONT_STYLE_NORMAL, 0, &fontTitle_)) ||
        FAILED(XuiCreateFont(L"Inter SemiBold", 48.0f * renderScale_, XUI_FONT_STYLE_NORMAL, 0, &fontDisplay_)) ||
        FAILED(XuiCreateFont(L"Inter SemiBold", 54.0f * renderScale_, XUI_FONT_STYLE_NORMAL, 0, &fontMark_))) {
        ShutdownModernAssets();
        return false;
    }
    XuiCreateFont(L"Inter SemiBold", 154.0f * renderScale_, XUI_FONT_STYLE_NORMAL, 0, &fontHeroMark_);
    XuiCreateFont(L"Inter SemiBold", 10.5f * renderScale_, XUI_FONT_STYLE_NORMAL, 0, &fontButton_);
    XuiCreateFont(L"Inter SemiBold", 9.75f * renderScale_, XUI_FONT_STYLE_NORMAL, 0, &fontUiSemibold_);

    if (FAILED(XuiCreateSolidBrush(0xFFFFFFFFUL, &solidBrush_))) {
        ShutdownModernAssets();
        return false;
    }
    XuiCreateTextureBrush(L"file://game:/media/dashboard-background.png", &backgroundBrush_);
    XuiCreateTextureBrush(L"file://game:/media/round-corner-tl.png", &cornerTopLeftBrush_);
    XuiCreateTextureBrush(L"file://game:/media/round-corner-tr.png", &cornerTopRightBrush_);
    XuiCreateTextureBrush(L"file://game:/media/round-corner-bl.png", &cornerBottomLeftBrush_);
    XuiCreateTextureBrush(L"file://game:/media/round-corner-br.png", &cornerBottomRightBrush_);
    XuiCreateTextureBrush(L"file://game:/media/circle-mask.png", &circleBrush_);
    return true;
}

void Renderer::ShutdownModernAssets() {
    for (std::size_t index = 0; index < artworkTextures_.size(); ++index) {
        if (artworkTextures_[index].brush != 0) XuiDestroyBrush(artworkTextures_[index].brush);
    }
    artworkTextures_.clear();
    if (circleBrush_ != 0) { XuiDestroyBrush(circleBrush_); circleBrush_ = 0; }
    if (cornerBottomRightBrush_ != 0) { XuiDestroyBrush(cornerBottomRightBrush_); cornerBottomRightBrush_ = 0; }
    if (cornerBottomLeftBrush_ != 0) { XuiDestroyBrush(cornerBottomLeftBrush_); cornerBottomLeftBrush_ = 0; }
    if (cornerTopRightBrush_ != 0) { XuiDestroyBrush(cornerTopRightBrush_); cornerTopRightBrush_ = 0; }
    if (cornerTopLeftBrush_ != 0) { XuiDestroyBrush(cornerTopLeftBrush_); cornerTopLeftBrush_ = 0; }
    if (backgroundBrush_ != 0) { XuiDestroyBrush(backgroundBrush_); backgroundBrush_ = 0; }
    if (solidBrush_ != 0) { XuiDestroyBrush(solidBrush_); solidBrush_ = 0; }
    if (fontMark_ != 0) { XuiReleaseFont(fontMark_); fontMark_ = 0; }
    if (fontHeroMark_ != 0) { XuiReleaseFont(fontHeroMark_); fontHeroMark_ = 0; }
    if (fontButton_ != 0) { XuiReleaseFont(fontButton_); fontButton_ = 0; }
    if (fontUiSemibold_ != 0) { XuiReleaseFont(fontUiSemibold_); fontUiSemibold_ = 0; }
    if (fontDisplay_ != 0) { XuiReleaseFont(fontDisplay_); fontDisplay_ = 0; }
    if (fontTitle_ != 0) { XuiReleaseFont(fontTitle_); fontTitle_ = 0; }
    if (fontHeading_ != 0) { XuiReleaseFont(fontHeading_); fontHeading_ = 0; }
    if (fontBody_ != 0) { XuiReleaseFont(fontBody_); fontBody_ = 0; }
    if (fontSmall_ != 0) { XuiReleaseFont(fontSmall_); fontSmall_ = 0; }
    if (fontDc_ != 0) {
        XuiRenderDestroyDC(fontDc_);
        fontDc_ = 0;
    }
    if (xuiRenderReady_) {
        XuiRenderUninit();
        xuiRenderReady_ = false;
    }
    if (xuiRuntimeReady_) {
        XuiUninit();
        xuiRuntimeReady_ = false;
    }
    modernAssetsReady_ = false;
}

HXUIFONT Renderer::FontForScale(int scale) const {
    if (scale <= 1) return fontSmall_;
    if (scale == 2) return fontBody_;
    if (scale == 3) return fontHeading_;
    if (scale == 4) return fontTitle_;
    if (scale == 5) return fontDisplay_;
    if (scale == 6) return fontMark_;
    if (scale == 7) return fontHeroMark_ != 0 ? fontHeroMark_ : fontMark_;
    if (scale == 8) return fontButton_ != 0 ? fontButton_ : fontBody_;
    return fontUiSemibold_ != 0 ? fontUiSemibold_ : fontBody_;
}

std::wstring Renderer::ToWide(const std::string& text) const {
    std::wstring result;
    result.reserve(text.size());
    for (std::size_t index = 0; index < text.size(); ++index) {
        const unsigned char character = static_cast<unsigned char>(text[index]);
        result += static_cast<wchar_t>(character);
    }
    return result;
}

std::wstring Renderer::ToLocator(const std::string& path) const {
    std::wstring locator = L"file://";
    for (std::size_t index = 0; index < path.size(); ++index) {
        const char character = path[index];
        locator += static_cast<wchar_t>(character == '\\' ? '/' : character);
    }
    return locator;
}

void Renderer::DrawTexture(HXUIBRUSH brush, int x, int y, int width, int height,
                           D3DCOLOR color, float u0, float v0, float u1, float v1) {
    if (!modernFrameActive_ || brush == 0 || width <= 0 || height <= 0) return;
    (void)u0; (void)v0; (void)u1; (void)v1;
    const int outputX = ToOutputCoordinate(x);
    const int outputY = ToOutputCoordinate(y);
    const int outputWidth = ToOutputCoordinate(x + width) - outputX;
    const int outputHeight = ToOutputCoordinate(y + height) - outputY;
    D3DXMATRIX brushTransform;
    D3DXMatrixScaling(&brushTransform, 1.0f / static_cast<float>(outputWidth),
                      1.0f / static_cast<float>(outputHeight), 1.0f);
    XuiBrushSetXForm(brush, &brushTransform);
    XuiSelectBrush(fontDc_, brush);
    XuiSetColorFactor(fontDc_, static_cast<DWORD>(color));
    XuiSetBlendMode(fontDc_, XUI_BLEND_NORMAL);
    D3DXMATRIX transform;
    D3DXMatrixIdentity(&transform);
    transform._41 = static_cast<float>(outputX);
    transform._42 = static_cast<float>(outputY);
    XuiRenderSetTransform(fontDc_, &transform);
    XUIRect rectangle(0.0f, 0.0f, static_cast<float>(outputWidth), static_cast<float>(outputHeight));
    XuiFillRect(fontDc_, &rectangle);
}

HXUIBRUSH Renderer::TextureForArtwork(const std::string& path) {
    if (path.empty()) return 0;
    const DWORD now = GetTickCount();
    for (std::size_t index = 0; index < artworkTextures_.size(); ++index) {
        if (_stricmp(artworkTextures_[index].path.c_str(), path.c_str()) == 0) {
            artworkTextures_[index].lastUsed = now;
            return artworkTextures_[index].brush;
        }
    }

    HXUIBRUSH brush = 0;
    const std::wstring locator = ToLocator(path);
    if (FAILED(XuiCreateTextureBrush(locator.c_str(), &brush)) || brush == 0) return 0;

    if (artworkTextures_.size() >= 12) {
        std::size_t oldest = 0;
        for (std::size_t index = 1; index < artworkTextures_.size(); ++index) {
            if (artworkTextures_[index].lastUsed < artworkTextures_[oldest].lastUsed) oldest = index;
        }
        XuiDestroyBrush(artworkTextures_[oldest].brush);
        artworkTextures_.erase(artworkTextures_.begin() + oldest);
    }
    TextureEntry entry;
    entry.path = path;
    entry.brush = brush;
    entry.lastUsed = now;
    artworkTextures_.push_back(entry);
    return brush;
}
#endif

void Renderer::FillRect(int x, int y, int width, int height, D3DCOLOR color) {
    if (width <= 0 || height <= 0) return;
    const int outputX = ToOutputCoordinate(x);
    const int outputY = ToOutputCoordinate(y);
    const int outputRight = ToOutputCoordinate(x + width);
    const int outputBottom = ToOutputCoordinate(y + height);
#ifdef _XBOX
    if (modernFrameActive_ && solidBrush_ != 0) {
        XuiSelectBrush(fontDc_, solidBrush_);
        XuiSetColorFactor(fontDc_, static_cast<DWORD>(color));
        XuiSetBlendMode(fontDc_, XUI_BLEND_NORMAL);
        D3DXMATRIX transform;
        D3DXMatrixIdentity(&transform);
        transform._41 = static_cast<float>(outputX);
        transform._42 = static_cast<float>(outputY);
        XuiRenderSetTransform(fontDc_, &transform);
        XUIRect rectangle(0.0f, 0.0f,
                          static_cast<float>(outputRight - outputX),
                          static_cast<float>(outputBottom - outputY));
        XuiFillRect(fontDc_, &rectangle);
        return;
    }
#endif
    D3DRECT rectangle;
    rectangle.x1 = outputX;
    rectangle.y1 = outputY;
    rectangle.x2 = outputRight;
    rectangle.y2 = outputBottom;
    device_->Clear(1, &rectangle, D3DCLEAR_TARGET, color, 1.0f, 0);
}

void Renderer::OutlineRect(int x, int y, int width, int height, int thickness, D3DCOLOR color) {
    FillRect(x, y, width, thickness, color);
    FillRect(x, y + height - thickness, width, thickness, color);
    FillRect(x, y, thickness, height, color);
    FillRect(x + width - thickness, y, thickness, height, color);
}

void Renderer::RoundedRect(int x, int y, int width, int height, int radius, D3DCOLOR color) {
    if (radius < 1) {
        FillRect(x, y, width, height, color);
        return;
    }
    if (radius * 2 > width) radius = width / 2;
    if (radius * 2 > height) radius = height / 2;

#ifdef _XBOX
    if (modernFrameActive_ && circleBrush_ != 0 && width == height &&
        radius * 2 >= width - 1) {
        DrawTexture(circleBrush_, x, y, width, height, color,
                    0.0f, 0.0f, 1.0f, 1.0f);
        return;
    }
    if (modernFrameActive_ && cornerTopLeftBrush_ != 0 && cornerTopRightBrush_ != 0 &&
        cornerBottomLeftBrush_ != 0 && cornerBottomRightBrush_ != 0) {
        // The centre and side strips do not overlap. Each corner is a
        // supersampled alpha mask, so small controls stay smooth without the
        // dark seams caused by stacking translucent rectangles.
        // One pixel of inward overlap hides sampler seams where the mask edge
        // meets the solid strips; it never reaches the transparent outer arc.
        FillRect(x + radius - 1, y, width - radius * 2 + 2, height, color);
        FillRect(x, y + radius - 1, radius, height - radius * 2 + 2, color);
        FillRect(x + width - radius, y + radius - 1, radius,
                 height - radius * 2 + 2, color);
        DrawTexture(cornerTopLeftBrush_, x, y, radius, radius, color,
                    0.0f, 0.0f, 1.0f, 1.0f);
        DrawTexture(cornerTopRightBrush_, x + width - radius, y, radius, radius, color,
                    0.0f, 0.0f, 1.0f, 1.0f);
        DrawTexture(cornerBottomLeftBrush_, x, y + height - radius, radius, radius, color,
                    0.0f, 0.0f, 1.0f, 1.0f);
        DrawTexture(cornerBottomRightBrush_, x + width - radius, y + height - radius,
                    radius, radius, color, 0.0f, 0.0f, 1.0f, 1.0f);
        return;
    }
#endif

    // Declaration-only host builds and installations missing the optional
    // mask assets retain a safe, non-overlapping fallback.
    const int outer = radius / 2;
    const int shoulder = radius / 4;
    const int firstBand = radius / 3 > 0 ? radius / 3 : 1;
    const int secondBand = radius - firstBand;
    FillRect(x + outer, y, width - outer * 2, firstBand, color);
    FillRect(x + shoulder, y + firstBand, width - shoulder * 2, secondBand, color);
    FillRect(x, y + radius, width, height - radius * 2, color);
    FillRect(x + shoulder, y + height - radius, width - shoulder * 2, secondBand, color);
    FillRect(x + outer, y + height - firstBand, width - outer * 2, firstBand, color);
}

void Renderer::DrawAmbientOrb(int centerX, int centerY, int radiusX, int radiusY, D3DCOLOR accent) {
    const D3DCOLOR background = 0xFF0A1018UL;
    const int strips = 18;
    for (int strip = 0; strip < strips; ++strip) {
        const int distance = strip < strips / 2 ? strips / 2 - strip : strip - strips / 2;
        const int span = radiusX - (radiusX * distance * distance * 3) / (strips * strips);
        const int y1 = centerY - radiusY + strip * (radiusY * 2) / strips;
        const int y2 = centerY - radiusY + (strip + 1) * (radiusY * 2) / strips;
        const unsigned int strength = static_cast<unsigned int>(strips / 2 - distance + 2);
        FillRect(centerX - span, y1, span * 2, y2 - y1 + 1,
                 Mix(background, accent, strength, static_cast<unsigned int>(strips * 2)));
    }
}

void Renderer::DrawText(const std::string& text, int x, int y, int scale, D3DCOLOR color) {
#ifdef _XBOX
    if (modernFrameActive_) {
        HXUIFONT font = FontForScale(scale);
        if (font != 0) {
            const std::wstring wide = ToWide(text);
            D3DXMATRIX transform;
            D3DXMatrixIdentity(&transform);
            const int outputX = ToOutputCoordinate(x);
            const int outputY = ToOutputCoordinate(y);
            transform._41 = static_cast<float>(outputX);
            transform._42 = static_cast<float>(outputY);
            XuiRenderSetTransform(fontDc_, &transform);
            XuiSelectFont(fontDc_, font);
            XuiSetColorFactor(fontDc_, static_cast<DWORD>(color));
            XUIRect clip(0.0f, 0.0f,
                         static_cast<float>(outputWidth_ - outputX),
                         static_cast<float>(outputHeight_ - outputY));
            XuiDrawText(fontDc_, wide.c_str(), XUI_FONT_STYLE_NORMAL | XUI_FONT_STYLE_SINGLE_LINE, 0, &clip);
            return;
        }
    }
#endif
    int cursor = x;
    for (std::size_t index = 0; index < text.size(); ++index) {
        const char* glyph = Glyph(text[index]);
        if (glyph != 0) {
            for (int row = 0; row < 7; ++row) {
                for (int column = 0; column < 5; ++column) {
                    if (glyph[row * 5 + column] == '1') {
                        FillRect(cursor + column * scale, y + row * scale, scale, scale, color);
                    }
                }
            }
        }
        cursor += 6 * scale;
    }
}

void Renderer::DrawTextWrapped(const std::string& text, int x, int y, int maximumWidth,
                               int scale, int lineHeight, int maximumLines, D3DCOLOR color) {
    std::string line;
    std::string::size_type start = 0;
    int row = 0;
    while (start < text.size() && row < maximumLines) {
        const std::string::size_type space = text.find(' ', start);
        const std::string word = text.substr(start, space == std::string::npos ? std::string::npos : space - start);
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (!line.empty() && TextWidth(candidate, scale) > maximumWidth) {
            DrawText(line, x, y + row * lineHeight, scale, color);
            ++row;
            line = word;
        } else {
            line = candidate;
        }
        if (space == std::string::npos) {
            start = text.size();
        } else {
            start = space + 1;
        }
    }
    if (!line.empty() && row < maximumLines) DrawText(line, x, y + row * lineHeight, scale, color);
}

int Renderer::TextWidth(const std::string& text, int scale) const {
#ifdef _XBOX
    if (modernAssetsReady_) {
        HXUIFONT font = FontForScale(scale);
        if (font != 0) {
            const std::wstring wide = ToWide(text);
            XUIRect bounds(0, 0, static_cast<float>(outputWidth_), static_cast<float>(outputHeight_));
            if (SUCCEEDED(XuiMeasureText(font, wide.c_str(), -1,
                                        XUI_FONT_STYLE_NORMAL | XUI_FONT_STYLE_SINGLE_LINE,
                                        0, &bounds))) {
                const float logicalWidth = (bounds.right - bounds.left) / renderScale_;
                return static_cast<int>(logicalWidth + 0.5f);
            }
        }
    }
#endif
    return static_cast<int>(text.size()) * 6 * scale;
}

std::string Renderer::Truncate(const std::string& text, std::size_t maximum) const {
    if (text.size() <= maximum) return text;
    if (maximum < 4) return text.substr(0, maximum);
    return text.substr(0, maximum - 3) + "...";
}

std::string Renderer::ItemMark(const LibraryItem& item) const {
    std::string mark;
    bool takeNext = true;
    for (std::size_t index = 0; index < item.title.size() && mark.size() < 2; ++index) {
        char character = item.title[index];
        const bool letter = (character >= 'A' && character <= 'Z') ||
                            (character >= 'a' && character <= 'z') ||
                            (character >= '0' && character <= '9');
        if (letter && (takeNext || mark.empty())) {
            if (character >= 'a' && character <= 'z') character = static_cast<char>(character - 'a' + 'A');
            mark += character;
            takeNext = false;
        } else if (character == ' ' || character == '-' || character == '_') {
            takeNext = true;
        }
    }
    if (mark.empty()) mark = item.type == ITEM_APP ? "A" : "G";
    return mark;
}

std::string Renderer::ItemLocation(const LibraryItem& item) const {
    const std::string::size_type separator = item.launchPath.find(':');
    if (separator != std::string::npos && separator > 0 && separator < 8) {
        return item.launchPath.substr(0, separator);
    }
    return item.type == ITEM_APP ? "APP" : "LOCAL";
}

const char* Renderer::Glyph(char character) const {
    if (character >= 'a' && character <= 'z') character = static_cast<char>(character - 'a' + 'A');
    switch (character) {
        case 'A': return "01110100011000111111100011000110001";
        case 'B': return "11110100011000111110100011000111110";
        case 'C': return "01111100001000010000100001000001111";
        case 'D': return "11110100011000110001100011000111110";
        case 'E': return "11111100001000011110100001000011111";
        case 'F': return "11111100001000011110100001000010000";
        case 'G': return "01111100001000010111100011000101111";
        case 'H': return "10001100011000111111100011000110001";
        case 'I': return "11111001000010000100001000010011111";
        case 'J': return "00111000100001000010000101001001100";
        case 'K': return "10001100101010011000101001001010001";
        case 'L': return "10000100001000010000100001000011111";
        case 'M': return "10001110111010110101100011000110001";
        case 'N': return "10001110011010110011100011000110001";
        case 'O': return "01110100011000110001100011000101110";
        case 'P': return "11110100011000111110100001000010000";
        case 'Q': return "01110100011000110001101011001001101";
        case 'R': return "11110100011000111110101001001010001";
        case 'S': return "01111100001000001110000010000111110";
        case 'T': return "11111001000010000100001000010000100";
        case 'U': return "10001100011000110001100011000101110";
        case 'V': return "10001100011000110001100010101000100";
        case 'W': return "10001100011000110101101011101110001";
        case 'X': return "10001100010101000100010101000110001";
        case 'Y': return "10001100010101000100001000010000100";
        case 'Z': return "11111000010001000100010001000011111";
        case '0': return "01110100011001110101110011000101110";
        case '1': return "00100011000010000100001000010001110";
        case '2': return "01110100010000100010001000100011111";
        case '3': return "11110000010000101110000010000111110";
        case '4': return "00010001100101010010111110001000010";
        case '5': return "11111100001000011110000010000111110";
        case '6': return "01110100001000011110100011000101110";
        case '7': return "11111000010001000100010000100001000";
        case '8': return "01110100011000101110100011000101110";
        case '9': return "01110100011000101111000010000101110";
        case '-': return "00000000000000011111000000000000000";
        case '_': return "00000000000000000000000000000011111";
        case '.': return "00000000000000000000000000011000110";
        case ':': return "00000001100011000000001100011000000";
        case '/': return "00001000100001000100010001000010000";
        case '\\': return "10000010000010000010000100001000001";
        case '+': return "00000001000010011111001000010000000";
        case '(': return "00010001000100001000010000010000010";
        case ')': return "01000001000001000010000100010001000";
        case '?': return "01110100010000100010001000000000100";
        case '!': return "00100001000010000100001000000000100";
        case ' ': return "00000000000000000000000000000000000";
        default:  return "11111100010001000100000000100000100";
    }
}

void Renderer::DrawBackground(D3DCOLOR accent) {
    const D3DCOLOR top = Mix(0xFF111A25UL, accent, 1, 11);
    const D3DCOLOR bottom = 0xFF05080DUL;
    const int bands = 24;
    for (int band = 0; band < bands; ++band) {
        const int y = static_cast<int>(height_) * band / bands;
        const int nextY = static_cast<int>(height_) * (band + 1) / bands;
        FillRect(0, y, width_, nextY - y, Mix(top, bottom, band, bands - 1));
    }
#ifdef _XBOX
    if (modernFrameActive_ && backgroundBrush_ != 0) {
        DrawTexture(backgroundBrush_, 0, 0, static_cast<int>(width_), static_cast<int>(height_),
                    accent, 0.0f, 0.0f, 1.0f, 1.0f);
        // Ground the game rail without turning it into a separate opaque panel.
        FillRect(0, 389, static_cast<int>(width_), 74, 0x1802080DUL);
        FillRect(0, 463, static_cast<int>(width_), 199, 0x4202080DUL);
        return;
    }
#endif
    if (width_ >= 1280) {
        DrawAmbientOrb(1030, 176, 310, 250, accent);
        FillRect(0, 343, width_, 1, Mix(0xFF111A25UL, accent, 1, 7));
    } else {
        DrawAmbientOrb(535, 125, 150, 116, accent);
        FillRect(0, 252, width_, 1, Mix(0xFF111A25UL, accent, 1, 7));
    }
}

void Renderer::DrawNavigation(const DashboardState& state, bool settingsActive) {
    const bool hd = width_ >= 1280;
    const int logoSize = hd ? 32 : 22;
    const int logoY = hd ? 23 : safeY_;
    const int logoRadius = logoSize / 2;
    const int brandScale = hd ? 9 : 1;
    const int navScale = hd ? 9 : 1;
    const D3DCOLOR accent = state.GetSelectedItem() != 0
        ? static_cast<D3DCOLOR>(state.GetSelectedItem()->accentColor)
        : 0xFF7667F5UL;

    RoundedRect(safeX_, logoY, logoSize, logoSize, logoRadius, 0xFF9AA6AEUL);
    RoundedRect(safeX_ + 2, logoY + 2, logoSize - 4, logoSize - 4, logoRadius - 2, 0xFF0B1720UL);
    for (int row = 0; row < 17; ++row) {
        const int lean = row / 4;
        FillRect(safeX_ + 8 + lean, logoY + 8 + row, 4, 1, accent);
        FillRect(safeX_ + 18 + lean, logoY + 8 + row, 4, 1, accent);
    }
    DrawText("xex-dashboard", safeX_ + logoSize + (hd ? 12 : 8), hd ? 32 : safeY_ + 5,
             brandScale, 0xFFF2F6F8UL);

    const char* labels[] = { "Home", "Games", "Apps", "Settings" };
    const Section sections[] = { SECTION_HOME, SECTION_GAMES, SECTION_APPS };
    const int hdPositions[] = { 490, 562, 638, 704 };
    for (int i = 0; i < 4; ++i) {
        const int x = hd ? hdPositions[i] : 294 + i * 72;
        const bool active = i == 3 ? settingsActive : (!settingsActive && state.GetSection() == sections[i]);
        DrawText(labels[i], x, hd ? 31 : safeY_ + 6, navScale,
                 active ? 0xFFF5F8FAUL : 0xFF707A87UL);
        if (active) {
            const int lineWidth = TextWidth(labels[i], navScale);
            RoundedRect(x + (lineWidth - 4) / 2, hd ? 51 : safeY_ + 17, hd ? 4 : 3,
                        hd ? 4 : 3, 2, accent);
        }
    }

    if (hd) {
        RoundedRect(1022, 20, 38, 38, 19, 0xFF1A2530UL);
        RoundedRect(1034, 31, 12, 12, 6, 0xFFAFBAC3UL);
        RoundedRect(1036, 33, 8, 8, 4, 0xFF1A2530UL);
        FillRect(1045, 41, 7, 2, 0xFFAFBAC3UL);
        FillRect(1086, 30, 10, 2, 0xFF9BA6AFUL);
        FillRect(1089, 35, 4, 2, 0xFF9BA6AFUL);
        FillRect(1090, 40, 3, 3, accent);
        SYSTEMTIME time;
        GetLocalTime(&time);
        char clock[16];
        _snprintf(clock, sizeof(clock) - 1, "%02u:%02u", time.wHour, time.wMinute);
        clock[sizeof(clock) - 1] = '\0';
        DrawText(clock, 1121, 31, 9, 0xFFE2E7EBUL);
        RoundedRect(1175, 20, 38, 38, 19, Mix(accent, 0xFFF4F7FAUL, 2, 5));
        DrawText("X", 1190, 32, 9, 0xFF081018UL);
    }
}

void Renderer::DrawHero(const LibraryItem* item) {
    const bool hd = width_ >= 1280;
    const int y = hd ? design::kHeroEyebrowY : 82;
    const D3DCOLOR accent = item != 0 ? static_cast<D3DCOLOR>(item->accentColor) : 0xFF7667F5UL;

    if (hd && item != 0) {
        const int artX = design::kHeroArtX;
        const int artY = design::kHeroArtY;
        const int artWidth = design::kHeroArtWidth;
        const int artHeight = design::kHeroArtHeight;
        bool heroTextured = false;
#ifdef _XBOX
        if (modernAssetsReady_ && !item->heroArtworkPath.empty()) {
            HXUIBRUSH artwork = TextureForArtwork(item->heroArtworkPath);
            if (artwork != 0) {
                DrawTexture(artwork, artX, artY, artWidth, artHeight,
                            accent, 0.0f, 0.0f, 1.0f, 1.0f);
                heroTextured = true;
            }
        }
#endif
        const std::string heroMark = item->mark.empty() ? ItemMark(*item) : item->mark;
        DrawText(heroMark, 1300 - TextWidth(heroMark, 7), 190, 7,
                 (accent & 0x00FFFFFFUL) | 0x48000000UL);
        (void)heroTextured;
    }

    const char* eyebrow = item == 0 ? "LIBRARY" : (item->type == ITEM_APP ? "SYSTEM APPLICATION" : "READY TO PLAY");
    DrawText(eyebrow, safeX_, y, 9, accent);

    const std::string rawTitle = item != 0 ? item->title : "YOUR LIBRARY IS EMPTY";
    const int titleScale = hd ? (rawTitle.size() > 20 ? 4 : 5) : (rawTitle.size() > 18 ? 2 : 3);
    const std::size_t titleLimit = hd ? (titleScale == 5 ? 20 : 28) : (titleScale == 3 ? 20 : 28);
    DrawText(Truncate(rawTitle, titleLimit), safeX_, hd ? design::kHeroTitleY : y + 19,
             titleScale, 0xFFF4F7FAUL);

    const std::string subtitle = item != 0
        ? Truncate(item->description.empty() ? item->subtitle : item->description, hd ? 88 : 50)
                                            : "OPEN SETTINGS TO ADD A GAME OR APP FOLDER";
    if (hd) DrawTextWrapped(subtitle, safeX_, design::kHeroDescriptionY, 500, 2, 20, 2, 0xFFABB3BBUL);
    else DrawText(subtitle, safeX_, y + 50, 1, 0xFF9AA4AFUL);

    if (item == 0) return;

    const std::string primaryMeta = item->primaryMeta.empty()
        ? std::string(item->type == ITEM_APP ? "Application" : "Ready to play")
        : item->primaryMeta;
    const std::string secondaryMeta = item->secondaryMeta.empty()
        ? ItemLocation(*item) : item->secondaryMeta;
    const int metaY = hd ? design::kHeroMetaY : y + 70;
    DrawText(primaryMeta, safeX_, metaY, 1, 0xFF83909AUL);
    const int separatorX = safeX_ + TextWidth(primaryMeta, 1) + (hd ? 13 : 8);
    RoundedRect(separatorX, metaY + 5, 3, 3, 1, 0xFF59646EUL);
    DrawText(secondaryMeta, separatorX + (hd ? 16 : 10), metaY, 1, 0xFF83909AUL);

    const int buttonY = hd ? design::kHeroActionY : y + 77;
    const int buttonWidth = hd ? 126 : 104;
    const int buttonHeight = hd ? 50 : 31;
    RoundedRect(safeX_, buttonY, buttonWidth, buttonHeight, hd ? 12 : 8, 0xFFF4F7FAUL);
    RoundedRect(safeX_ + (hd ? 11 : 7), buttonY + (hd ? 12 : 6), hd ? 26 : 19, hd ? 26 : 19,
                hd ? 13 : 9, 0xFF36A968UL);
    DrawText("A", safeX_ + (hd ? 19 : 13), buttonY + (hd ? 21 : 12), 1, 0xFFFFFFFFUL);
    DrawText(item->type == ITEM_APP ? "OPEN" : "PLAY", safeX_ + (hd ? 50 : 35),
             buttonY + (hd ? 16 : 10), hd ? 8 : 1, 0xFF081018UL);

    if (hd) {
        RoundedRect(203, buttonY, 50, 50, 25, 0xFF26323DUL);
        RoundedRect(204, buttonY + 1, 48, 48, 24, 0xFF16232EUL);
        RoundedRect(219, buttonY + 23, 3, 3, 1, 0xFFD6DCE1UL);
        RoundedRect(226, buttonY + 23, 3, 3, 1, 0xFFD6DCE1UL);
        RoundedRect(233, buttonY + 23, 3, 3, 1, 0xFFD6DCE1UL);
    }

}

void Renderer::DrawLibrary(const DashboardState& state) {
    const std::vector<LibraryItem>& items = state.GetVisibleItems();
    if (items.empty()) return;
    const bool hd = width_ >= 1280;
    const std::size_t selected = state.GetSelectedIndex();
    const D3DCOLOR uiAccent = state.GetSelectedItem() != 0
        ? static_cast<D3DCOLOR>(state.GetSelectedItem()->accentColor) : 0xFF9FDFC7UL;
    const std::size_t visibleCount = hd ? design::kVisibleCards : 4;
    std::size_t first = selected > 1 ? selected - 1 : 0;
    if (first + visibleCount > items.size()) {
        first = items.size() > visibleCount ? items.size() - visibleCount : 0;
    }

    const int cardY = hd ? design::kCardY : 287;
    const int cardWidth = hd ? design::kCardWidth : 132;
    const int cardHeight = hd ? design::kCardHeight : 139;
    const int artHeight = hd ? design::kCardArtHeight : 89;
    const int gap = hd ? design::kCardGap : 10;
    const char* kicker = state.GetSection() == SECTION_HOME ? "JUMP BACK IN" :
                          (state.GetSection() == SECTION_GAMES ? "YOUR COLLECTION" : "CONSOLE TOOLS");
    const char* heading = state.GetSection() == SECTION_HOME ? "Recently played" :
                          (state.GetSection() == SECTION_GAMES ? "All games" : "Applications");
    DrawText(kicker, safeX_, hd ? design::kLibraryKickerY : 258, 1, uiAccent);
    DrawText(heading, safeX_, hd ? design::kLibraryTitleY : 272, hd ? 3 : 2, 0xFFF4F8FBUL);
    if (hd) {
        char count[32];
        _snprintf(count, sizeof(count) - 1, "%u ITEM%s",
                  static_cast<unsigned int>(items.size()), items.size() == 1 ? "" : "S");
        count[sizeof(count) - 1] = '\0';
        DrawText(count, 1213 - TextWidth(count, 1), design::kLibraryTitleY + 5,
                 1, 0xFF68737DUL);
    }

    for (std::size_t index = first; index < items.size() && index < first + visibleCount; ++index) {
        const int layoutX = (hd ? design::kCardLayoutX : safeX_) +
                            static_cast<int>(index - first) * (cardWidth + gap);
        const bool active = index == selected;
        const D3DCOLOR accent = static_cast<D3DCOLOR>(items[index].accentColor);
        const int x = active && hd ? layoutX - 4 : layoutX;
        const int y = active && hd ? design::kSelectedCardY : (active ? cardY - 4 : cardY);
        const int width = active && hd ? cardWidth + 8 : cardWidth;
        const int height = active && hd ? cardHeight + 8 : cardHeight;
        const int artworkHeight = active && hd ? artHeight + 4 : artHeight;
        if (active) {
            RoundedRect(x - 3, y - 3, width + 6, height + 6, hd ? 15 : 9,
                        0xFFF4F8FAUL);
        }
        RoundedRect(x, y, width, height, hd ? 12 : 7,
                    active ? 0xFF101820UL : 0xFF131C25UL);
        const int artInset = active ? (hd ? 2 : 2) : 0;
        bool textured = false;
#ifdef _XBOX
        if (modernAssetsReady_) {
            HXUIBRUSH artwork = TextureForArtwork(items[index].artworkPath);
            if (artwork != 0) {
                DrawTexture(artwork, x + artInset, y + artInset,
                            width - artInset * 2, artworkHeight - artInset * 2,
                            0xFFFFFFFFUL, 0.0f, 0.0f, 1.0f, 1.0f);
                textured = true;
            }
        }
#endif
        if (!textured) {
            RoundedRect(x + artInset, y + artInset, width - artInset * 2,
                        artworkHeight - artInset * 2, hd ? 10 : 7,
                        Mix(0xFF101821UL, accent, 3, 7));
        }
        if (!textured) {
            FillRect(x + (hd ? 14 : 9), y + (hd ? 14 : 9), hd ? 27 : 18, hd ? 3 : 2,
                     Mix(accent, 0xFFF5F8FAUL, 2, 5));
            const std::string mark = items[index].mark.empty() ? ItemMark(items[index]) : items[index].mark;
            const int markScale = hd ? 6 : 4;
            DrawText(mark, x + (width - TextWidth(mark, markScale)) / 2,
                     y + (hd ? 34 : 22), markScale, 0xBFFFFFFFUL);
            DrawText(Truncate(items[index].title, hd ? 18 : 15), x + (hd ? 14 : 9),
                     y + artworkHeight - (hd ? 22 : 15), hd ? 9 : 1, 0xFFFFFFFFUL);
        }
        DrawText(Truncate(items[index].title, hd ? 18 : 19), x + (hd ? 12 : 8),
                 y + artworkHeight + (hd ? 12 : 9), hd ? 9 : 1,
                 active ? 0xFFF4F7FAUL : 0xFFB1BAC3UL);
        const std::string itemStatus = items[index].status.empty()
            ? std::string(items[index].type == ITEM_APP ? "System" : "Installed")
            : items[index].status;
        DrawText(Truncate(itemStatus, hd ? 20 : 15), x + (hd ? 11 : 8),
                 y + artworkHeight + (hd ? 35 : 24), 1,
                 active ? uiAccent : 0xFF77838EUL);
    }

    if (hd && items.size() > visibleCount) {
        RoundedRect(1224, design::kCardY + 40, 28, 44, 14, 0x99131D26UL);
        DrawText(">", 1234, design::kCardY + 56, 1, 0xFFC5CDD3UL);
    }
}

void Renderer::DrawFooter(const std::string& status) {
    const bool hd = width_ >= 1280;
    const int top = hd ? design::kFooterY : static_cast<int>(height_) - 38;
    FillRect(0, top, width_, 1, 0xFF202935UL);
    FillRect(0, top + 1, width_, static_cast<int>(height_) - top - 1, 0xA003090EUL);
    if (hd) {
        DrawControllerBadge("A", 67, 682, 0xFF35A968UL);
        DrawText("Select", 94, 686, 1, 0xFF9DA5ACUL);
        DrawControllerBadge("B", 153, 682, 0xFFDB4C50UL);
        DrawText("Back", 180, 686, 1, 0xFF9DA5ACUL);
        DrawControllerBadge("X", 227, 682, 0xFF3E8FD8UL);
        DrawText("Options", 254, 686, 1, 0xFF9DA5ACUL);
        DrawControllerBadge("Y", 327, 682, 0xFFD7AB3CUL);
        DrawText("Refresh", 354, 686, 1, 0xFF9DA5ACUL);
        RoundedRect(430, 682, 38, 19, 5, 0xFF3B4651UL);
        RoundedRect(431, 683, 36, 17, 4, 0xFF18222CUL);
        DrawText("MENU", 437, 686, 1, 0xFFB5BEC5UL);
        DrawText("Settings", 478, 686, 1, 0xFF9DA5ACUL);
        if (!status.empty()) DrawText(Truncate(status, 47), 650, 686, 1, 0xFF75808AUL);
        RoundedRect(1102, 682, 45, 19, 5, 0xFF3B4651UL);
        RoundedRect(1103, 683, 43, 17, 4, 0xFF18222CUL);
        DrawText("LB RB", 1109, 686, 1, 0xFFB5BEC5UL);
        DrawText("Sections", 1157, 686, 1, 0xFF7E8790UL);
    } else {
        DrawText(Truncate(status, 26), safeX_, top + 14, 1, 0xFF77828EUL);
        int x = 360;
        DrawControllerBadge("A", x, top + 10, 0xFF36A968UL);
        DrawText("OPEN", x + 20, top + 14, 1, 0xFFB5BEC7UL);
        x += 72;
        DrawControllerBadge("B", x, top + 10, 0xFFD94C50UL);
        DrawText("DASH", x + 20, top + 14, 1, 0xFFB5BEC7UL);
        DrawText("START SETTINGS", 513, top + 14, 1, 0xFFB5BEC7UL);
    }
}

void Renderer::DrawControllerBadge(const char* label, int x, int y, D3DCOLOR color) {
    const int size = width_ >= 1280 ? 19 : 15;
#ifdef _XBOX
    if (modernFrameActive_ && circleBrush_ != 0) {
        DrawTexture(circleBrush_, x, y, size, size, color, 0.0f, 0.0f, 1.0f, 1.0f);
    } else
#endif
    {
        RoundedRect(x, y, size, size, size / 2, color);
    }
    DrawText(label, x + (size - TextWidth(label, 1)) / 2, y + (size - 7) / 2, 1, 0xFFFFFFFFUL);
}

void Renderer::DrawHelpPanel() {
    const bool hd = width_ >= 1280;
    const int panelWidth = hd ? 650 : 520;
    const int panelHeight = hd ? 386 : 330;
    const int x = (static_cast<int>(width_) - panelWidth) / 2;
    const int y = (static_cast<int>(height_) - panelHeight) / 2;
    FillRect(0, 0, width_, height_, 0xFF060A0FUL);
    RoundedRect(x - 2, y - 2, panelWidth + 4, panelHeight + 4, hd ? 18 : 12, 0xFF8494FFUL);
    RoundedRect(x, y, panelWidth, panelHeight, hd ? 16 : 10, 0xFF121A24UL);
    FillRect(x, y, hd ? 8 : 5, panelHeight, 0xFF8494FFUL);
    DrawText("QUICK GUIDE", x + (hd ? 45 : 30), y + (hd ? 36 : 27), hd ? 3 : 2, 0xFFF4F7FAUL);
    DrawText("CONTROLLER SHORTCUTS", x + (hd ? 45 : 30), y + (hd ? 75 : 55), 1, 0xFF8494FFUL);

    const int rowX = x + (hd ? 48 : 32);
    const int textX = rowX + (hd ? 62 : 48);
    const int firstY = y + (hd ? 119 : 88);
    const int rowGap = hd ? 43 : 39;
    const int textScale = hd ? 2 : 1;
    DrawText("DPAD", rowX, firstY + 4, 1, 0xFFF0F3F5UL);
    DrawText("BROWSE LIBRARY", textX, firstY, textScale, 0xFFB8C1CAUL);
    DrawControllerBadge("A", rowX, firstY + rowGap - 3, 0xFF36A968UL);
    DrawText("LAUNCH SELECTED ITEM", textX, firstY + rowGap, textScale, 0xFFB8C1CAUL);
    DrawControllerBadge("B", rowX, firstY + rowGap * 2 - 3, 0xFFD94C50UL);
    DrawText("RETURN TO SYSTEM DASH", textX, firstY + rowGap * 2, textScale, 0xFFB8C1CAUL);
    DrawText("LB RB", rowX, firstY + rowGap * 3 + 4, 1, 0xFFF0F3F5UL);
    DrawText("CHANGE SECTION", textX, firstY + rowGap * 3, textScale, 0xFFB8C1CAUL);
    DrawControllerBadge("Y", rowX, firstY + rowGap * 4 - 3, 0xFFD5A934UL);
    DrawText("RESCAN LIBRARY", textX, firstY + rowGap * 4, textScale, 0xFFB8C1CAUL);
    DrawText("PRESS BACK OR B TO CLOSE", x + (hd ? 45 : 30),
             y + panelHeight - (hd ? 35 : 27), 1, 0xFF77828EUL);
}

void Renderer::DrawSettingsRow(const std::string& primary, const std::string& secondary,
                               int x, int y, int width, bool selected, D3DCOLOR accent) {
    const bool hd = width_ >= 1280;
    const int height = hd ? 58 : 43;
    if (selected) {
        RoundedRect(x, y, width, height, hd ? 9 : 6, 0xFF27313CUL);
        FillRect(x, y + (hd ? 8 : 6), hd ? 3 : 2, height - (hd ? 16 : 12), accent);
    }
    FillRect(x, y + height - 1, width, 1, 0xFF202A35UL);
    DrawText(Truncate(primary, hd ? 26 : 22), x + (hd ? 13 : 9), y + (hd ? 19 : 13),
             hd ? 8 : 1, selected ? 0xFFF5F8FAUL : 0xFFD2D8DEUL);
    if (!secondary.empty()) {
        const std::string value = Truncate(secondary, hd ? 22 : 17);
        DrawText(value, x + width - (hd ? 13 : 9) - TextWidth(value, 2),
                 y + (hd ? 21 : 17), hd ? 2 : 1, 0xFF7F8A96UL);
    }
}

void Renderer::DrawSettingsPanel(const SettingsView& settings, D3DCOLOR accent) {
    const bool hd = width_ >= 1280;
    const int panelWidth = hd ? design::kPanelWidth : 310;
    const int x = hd ? design::kPanelX : static_cast<int>(width_) - panelWidth;
    const int padding = hd ? design::kPanelPadding : 24;
    const int contentX = x + padding;
    const int contentWidth = panelWidth - padding * 2;
    const int rowHeight = hd ? design::kPanelRowHeight : 43;

    FillRect(0, 0, x, static_cast<int>(height_), 0x72000000UL);
    if (hd) {
        FillRect(x - 30, 0, 30, static_cast<int>(height_), 0x26000000UL);
        FillRect(x - 12, 0, 12, static_cast<int>(height_), 0x38000000UL);
    }
    FillRect(x, 0, panelWidth, static_cast<int>(height_), 0xE6090F16UL);
    FillRect(x, 0, 1, static_cast<int>(height_), 0xFF2A3742UL);

    const char* eyebrow = "QUICK SETTINGS";
    std::string title = "Dashboard";
    if (settings.page == SETTINGS_LIBRARY) {
        eyebrow = "CONTENT DISCOVERY";
        title = "Library folders";
    } else if (settings.page == SETTINGS_FOLDER_PICKER) {
        eyebrow = settings.pickerType == ITEM_APP ? "ADD APPS FOLDER" : "ADD GAMES FOLDER";
        title = settings.currentPath.empty() ? "Choose storage" : settings.currentPath;
    }
    DrawText(eyebrow, contentX, hd ? design::kPanelEyebrowY : 26, hd ? 9 : 1, accent);
    DrawText(Truncate(title, hd ? 23 : 20), contentX, hd ? design::kPanelTitleY : 47,
             hd ? 4 : 2, 0xFFF5F8FAUL);
    if (hd) {
        RoundedRect(design::kPanelCloseX, design::kPanelCloseY, 38, 38, 19, 0xFF27313BUL);
        RoundedRect(design::kPanelCloseX + 1, design::kPanelCloseY + 1, 36, 36, 18, 0xFF121A23UL);
        DrawText("X", design::kPanelCloseX + 13, design::kPanelCloseY + 11, 8, 0xFFC9D0D6UL);
    } else {
        DrawControllerBadge("B", static_cast<int>(width_) - padding - 16, 29, 0xFFD94C50UL);
    }

    if (settings.page == SETTINGS_HOME) {
        const char* names[] = { "Appearance", "Library folders", "Network", "Temperature", "About xex-dashboard" };
        const char* values[] = { "Dynamic / Dark", "Manage locations", "Connected", "CPU / GPU", "Prototype" };
        int y = hd ? 126 : 91;
        for (std::size_t index = 0; index < 5; ++index) {
            DrawSettingsRow(names[index], values[index], contentX, y + static_cast<int>(index) * rowHeight,
                            contentWidth, settings.selectedIndex == index, accent);
        }
        return;
    }

    if (settings.page == SETTINGS_LIBRARY) {
        DrawText("Choose exactly where xex-dashboard looks for games", contentX, hd ? 126 : 81,
                 hd ? 2 : 1, 0xFF858E96UL);
        DrawText("and applications.", contentX, hd ? 146 : 93, hd ? 2 : 1, 0xFF858E96UL);
        const std::vector<ScanPath>* paths = settings.scanPaths;
        if (paths != 0) {
            DrawSettingsRow("+  Add games folder", "Browse storage", contentX,
                            hd ? 186 : 104, contentWidth, settings.selectedIndex == 0, accent);
            DrawSettingsRow("+  Add apps folder", "Browse storage", contentX,
                            hd ? 252 : 147, contentWidth, settings.selectedIndex == 1, accent);

            const std::size_t visiblePaths = hd ? 3 : 2;
            std::size_t firstPath = 0;
            if (settings.selectedIndex >= 2 + visiblePaths && settings.selectedIndex < paths->size() + 2) {
                firstPath = settings.selectedIndex - 2 - visiblePaths + 1;
            }
            for (std::size_t shown = 0; shown < visiblePaths && firstPath + shown < paths->size(); ++shown) {
                const std::size_t index = firstPath + shown;
                const int rowY = (hd ? 336 : 204) + static_cast<int>(shown) * rowHeight;
                const int rowX = hd ? contentX - 12 : contentX;
                const int rowWidth = hd ? contentWidth + 24 : contentWidth;
                const bool selected = settings.selectedIndex == index + 2;
                if (selected) RoundedRect(rowX, rowY, rowWidth, rowHeight, hd ? 9 : 6, 0xFF252F39UL);
                FillRect(rowX, rowY + rowHeight - 1, rowWidth, 1, 0xFF202A35UL);
                DrawText((*paths)[index].type == ITEM_APP ? "APPS" : "GAMES",
                         rowX + 12, rowY + 8, 1, accent);
                DrawText(Truncate((*paths)[index].path, 26), rowX + 12, rowY + 25, 9,
                         selected ? 0xFFF5F8FAUL : 0xFFD7DCE1UL);
                char depth[24];
                _snprintf(depth, sizeof(depth) - 1, "Depth %d   X", (*paths)[index].depth);
                depth[sizeof(depth) - 1] = '\0';
                DrawText(depth, rowX + rowWidth - 12 - TextWidth(depth, 2), rowY + 23, 2, 0xFF77818BUL);
            }
            DrawSettingsRow("Rescan library now", "Y", contentX, hd ? 530 : 306,
                            contentWidth, settings.selectedIndex == paths->size() + 2, accent);
        }
        return;
    }

    const std::vector<std::string>* folders = settings.folders;
    char count[32];
    _snprintf(count, sizeof(count) - 1, "%u FOLDER%s",
              folders == 0 ? 0U : static_cast<unsigned int>(folders->size()),
              folders != 0 && folders->size() == 1 ? "" : "S");
    count[sizeof(count) - 1] = '\0';
    DrawText(settings.currentPath.empty() ? "Mounted devices" : Truncate(settings.currentPath, 28),
             contentX, hd ? 125 : 83, hd ? 2 : 1, 0xFFB4BBC1UL);
    DrawText(count, contentX + contentWidth - TextWidth(count, 1), hd ? 127 : 83, 1, 0xFF68737FUL);
    FillRect(contentX, hd ? 153 : 100, contentWidth, 1, 0xFF202A35UL);
    int y = hd ? 172 : 104;
    const std::size_t useOffset = settings.currentPath.empty() ? 0 : 1;
    const std::size_t totalRows = (folders == 0 ? 0 : folders->size()) + useOffset;
    const std::size_t visibleRows = hd ? 8 : 7;
    const std::size_t firstRow = settings.selectedIndex >= visibleRows
        ? settings.selectedIndex - visibleRows + 1 : 0;
    for (std::size_t row = firstRow; row < totalRows && row < firstRow + visibleRows; ++row) {
        if (useOffset != 0 && row == 0) {
            DrawSettingsRow("Use this folder", "A", contentX, y, contentWidth,
                            settings.selectedIndex == row, accent);
        } else if (folders != 0) {
            const std::size_t index = row - useOffset;
            DrawSettingsRow("[ ]  " + (*folders)[index], ">", contentX, y, contentWidth,
                            settings.selectedIndex == row, accent);
        }
        y += rowHeight + (useOffset != 0 && row == 0 ? (hd ? 12 : 6) : 0);
    }
    DrawText("B  BACK     A  OPEN OR CHOOSE", contentX,
             static_cast<int>(height_) - (hd ? 36 : 25), 1, 0xFF596570UL);
}

} // namespace xexdashboard
