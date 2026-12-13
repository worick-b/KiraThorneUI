// ============================================================================
// Worick B. UIKit — KiraThorneUI_Android.h
// Immediate-Mode Cross-Platform GUI & Rendering Toolkit (Android / GLES3 / NanoVG)
// ============================================================================
#pragma once

#include <GLES3/gl3.h>
#include <android/log.h>
#include "nanovg.h"
#include "nanovg_gl.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <functional>
#include <list>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace KiraThorneUI {

struct Color {
    uint8_t r = 255;
    uint8_t g = 255;
    uint8_t b = 255;
    uint8_t a = 255;

    constexpr Color() noexcept = default;
    constexpr Color(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255) noexcept
        : r(red), g(green), b(blue), a(alpha) {}

    [[nodiscard]] constexpr uint32_t Pack() const noexcept {
        return (static_cast<uint32_t>(a) << 24) |
               (static_cast<uint32_t>(r) << 16) |
               (static_cast<uint32_t>(g) << 8)  |
               static_cast<uint32_t>(b);
    }

    [[nodiscard]] NVGcolor ToNVG() const noexcept {
        return nvgRGBA(r, g, b, a);
    }

    [[nodiscard]] static Color Lerp(Color a, Color b, float t) noexcept {
        t = std::clamp(t, 0.0f, 1.0f);
        return Color(
            static_cast<uint8_t>(std::round(a.r + (b.r - a.r) * t)),
            static_cast<uint8_t>(std::round(a.g + (b.g - a.g) * t)),
            static_cast<uint8_t>(std::round(a.b + (b.b - a.b) * t)),
            static_cast<uint8_t>(std::round(a.a + (b.a - a.a) * t))
        );
    }
};

enum class Theme : uint8_t {
    SilverFang = 0,
    CyberPurple,
    VelvetRose,
    LightGlass,
    Count
};

struct Style {
    Color windowBg          = Color(13, 10, 12, 255);      // Obsidian Void
    Color panelBg           = Color(24, 18, 22, 175);      // Smoked Corset
    Color childBg           = Color(18, 14, 17, 160);
    Color popupBg           = Color(22, 16, 20, 248);
    Color tooltipBg         = Color(16, 12, 15, 248);
    Color modalDimBg        = Color(6, 4, 5, 210);
    Color border            = Color(196, 200, 208, 145);   // Silver Fang
    Color borderFocus       = Color(228, 232, 240, 255);   // Prata polida no foco
    Color text              = Color(244, 244, 248, 255);   // Branco frio nítido
    Color textDim           = Color(156, 148, 154, 255);   // Cinza-malva suave
    Color frameBg           = Color(34, 24, 30, 185);
    Color frameHover        = Color(52, 34, 42, 220);
    Color checkMark         = Color(214, 36, 62, 255);     // Rubi luminoso
    Color sliderGrab        = Color(184, 26, 50, 255);     // Carmesim
    Color button            = Color(148, 18, 38, 240);     // Ruby Dragon
    Color buttonGradEnd     = Color(74, 8, 18, 250);       // Vinho profundo
    Color buttonHover       = Color(184, 26, 50, 255);     // Crimson Slash
    Color buttonActive      = Color(108, 12, 26, 255);
    Color toggleActive      = Color(156, 20, 42, 245);
    Color toggleHover       = Color(192, 28, 54, 255);
    Color separator         = Color(196, 200, 208, 45);
    Color disabledBg        = Color(26, 22, 25, 150);
    Color disabledText      = Color(102, 94, 100, 255);
    Color scrollbarBg       = Color(20, 15, 18, 175);
    Color scrollbarGrab     = Color(196, 200, 208, 140);
    Color secondaryBtn      = Color(42, 32, 38, 240);
    Color secondaryBtnHover = Color(62, 46, 55, 250);
    Color success           = Color(129, 199, 132, 255);
    Color warning           = Color(235, 185, 110, 255);
    Color danger            = Color(235, 75, 95, 255);
    Color accent            = Color(196, 200, 208, 255);   // Prata metálica destaque

    int windowPadding       = 10;
    int framePaddingX       = 10;
    int framePaddingY       = 7;
    int itemSpacingX        = 8;
    int itemSpacingY        = 8;
    int rounding            = 8;
    int touchHeight         = 38;
    int animFps             = 30;
    int backdropFps         = 15;
	bool enableWindowScroll = true;
    bool enableBackdropAnim = true;
};

struct RectI {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
};

struct PointI {
    int x = -1;
    int y = -1;
};

class Context {
public:
    Style style;
    Theme currentTheme = Theme::SilverFang;
    float backdropSeed = 0.0f;
    NVGcontext* vg = nullptr;
    float dpiScale = 1.0f;
    int safeAreaTop = 0;
    int safeAreaBottom = 0;

    std::function<void()> onRequestRedraw;
    std::function<void(bool show)> onShowKeyboard;
    std::function<bool(uint32_t codepoint, int cellSize, std::vector<uint8_t>& outRgba)> onRasterizeGlyph;

    struct [[nodiscard]] PanelScope {
        Context& ctx;
        bool active = true;
        PanelScope(Context& c, std::string_view title, Color col, int customW) : ctx(c) {
            ctx.BeginPanel(title, col, customW);
        }
        ~PanelScope() { if (active) ctx.EndPanel(); }
        PanelScope(const PanelScope&) = delete;
        PanelScope& operator=(const PanelScope&) = delete;
        explicit operator bool() const noexcept { return active; }
    };

    struct [[nodiscard]] ChildScope {
        Context& ctx;
        bool active = true;
        ChildScope(Context& c, std::string_view id, int w, int h, bool border) : ctx(c) {
            ctx.BeginChild(id, w, h, border);
        }
        ~ChildScope() { if (active) ctx.EndChild(); }
        ChildScope(const ChildScope&) = delete;
        ChildScope& operator=(const ChildScope&) = delete;
        explicit operator bool() const noexcept { return active; }
    };

    struct [[nodiscard]] DisabledScope {
        Context& ctx;
        bool active = true;
        DisabledScope(Context& c, bool disabled) : ctx(c) {
            ctx.BeginDisabled(disabled);
        }
        ~DisabledScope() { if (active) ctx.EndDisabled(); }
        DisabledScope(const DisabledScope&) = delete;
        DisabledScope& operator=(const DisabledScope&) = delete;
        explicit operator bool() const noexcept { return active; }
    };

    struct [[nodiscard]] ModalScope {
        Context& ctx;
        bool open = false;
        ModalScope(Context& c, std::string_view id, int w, int h) : ctx(c) {
            open = ctx.BeginPopupModal(id, w, h);
        }
        ~ModalScope() { if (open) ctx.EndPopupModal(); }
        ModalScope(const ModalScope&) = delete;
        ModalScope& operator=(const ModalScope&) = delete;
        explicit operator bool() const noexcept { return open; }
    };
	
	struct [[nodiscard]] SideMenuScope {
        Context& ctx;
        bool open = false;
        SideMenuScope(Context& c, std::string_view id, bool& isOpen, int w) : ctx(c) {
            open = ctx.BeginSideMenu(id, isOpen, w);
        }
        ~SideMenuScope() { if (open) ctx.EndSideMenu(); }
        SideMenuScope(const SideMenuScope&) = delete;
        SideMenuScope& operator=(const SideMenuScope&) = delete;
        explicit operator bool() const noexcept { return open; }
    };

    SideMenuScope SideMenu(std::string_view id, bool& isOpen, int customW = 285) {
        return SideMenuScope(*this, id, isOpen, customW);
    }

    std::unordered_map<std::string, std::string> configStore;

    bool LoadConfig(const std::string& filePath) {
        std::ifstream in(filePath);
        if (!in.is_open()) return false;
        configStore.clear();
        std::string line;
        while (std::getline(in, line)) {
            while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
            size_t eq = line.find('=');
            if (eq != std::string::npos && eq > 0) {
                configStore.insert_or_assign(line.substr(0, eq), line.substr(eq + 1));
            }
        }
        if (auto it = configStore.find("theme"); it != configStore.end()) {
            int t = std::clamp(std::atoi(it->second.c_str()), 0, static_cast<int>(Theme::Count) - 1);
            ApplyTheme(static_cast<Theme>(t));
        }
        if (auto it = configStore.find("backdrop_anim"); it != configStore.end()) {
            style.enableBackdropAnim = (it->second != "0");
        }
        return true;
    }

    bool SaveConfig(const std::string& filePath) {
        configStore.insert_or_assign("theme", std::to_string(static_cast<int>(currentTheme)));
        configStore.insert_or_assign("backdrop_anim", style.enableBackdropAnim ? "1" : "0");
        std::ofstream out(filePath, std::ios::trunc);
        if (!out.is_open()) return false;
        for (const auto& kv : configStore) {
            out << kv.first << '=' << kv.second << '\n';
        }
        return true;
    }

    [[nodiscard]] std::string GetConfigStr(const std::string& key, std::string_view defVal = "") const {
        auto it = configStore.find(key);
        return (it != configStore.end()) ? it->second : std::string(defVal);
    }

    void SetConfigStr(const std::string& key, std::string_view val) {
        configStore.insert_or_assign(key, std::string(val));
    }

    struct [[nodiscard]] IdScope {
        Context& ctx;
        IdScope(Context& c, int id) : ctx(c) { ctx.PushID(id); }
        IdScope(Context& c, std::string_view id) : ctx(c) { ctx.PushID(id); }
        ~IdScope() { ctx.PopID(); }
        IdScope(const IdScope&) = delete;
        IdScope& operator=(const IdScope&) = delete;
        explicit operator bool() const noexcept { return true; }
    };

    PanelScope Panel(std::string_view titleUtf8 = "", Color titleColor = Color(0, 0, 0, 0), int customWidth = -1) {
        return PanelScope(*this, titleUtf8, titleColor, customWidth);
    }
    ChildScope Child(std::string_view idStr, int customW = -1, int customH = 220, bool border = true) {
        return ChildScope(*this, idStr, customW, customH, border);
    }
    DisabledScope Disabled(bool disabled = true) {
        return DisabledScope(*this, disabled);
    }
    ModalScope Modal(std::string_view id, int customW = 340, int customH = 160) {
        return ModalScope(*this, id, customW, customH);
    }
    IdScope ID(int id) { return IdScope(*this, id); }
    IdScope ID(std::string_view id) { return IdScope(*this, id); }

    void PushID(int intId) {
        uint32_t seed = idStack.empty() ? 2166136261u : idStack.back();
        seed ^= static_cast<uint32_t>(intId);
        seed *= 16777619u;
        idStack.push_back(seed);
    }

    void PushID(std::string_view strId) {
        uint32_t seed = idStack.empty() ? 2166136261u : idStack.back();
        for (unsigned char c : strId) {
            seed ^= c;
            seed *= 16777619u;
        }
        idStack.push_back(seed);
    }

    void PopID() {
        if (!idStack.empty()) idStack.pop_back();
    }

    Context() {
        interactiveRects.reserve(64);
        panelStack.reserve(4);
        modalDraws.reserve(16);
        comboOverlayDraws.reserve(8);
        clipStack.reserve(8);
        childStack.reserve(4);
        idStack.reserve(8);
    }

    ~Context() {
        Shutdown();
    }

    void ApplyTheme(Theme theme) {
        currentTheme = theme;
        style = Style{};
        if (theme == Theme::CyberPurple) {
            style.windowBg          = Color(13, 15, 22, 255);
            style.panelBg           = Color(24, 26, 38, 155);
            style.childBg           = Color(19, 21, 31, 140);
            style.popupBg           = Color(26, 28, 42, 245);
            style.tooltipBg         = Color(20, 22, 34, 248);
            style.modalDimBg        = Color(7, 8, 14, 195);
            style.border            = Color(165, 125, 225, 130);
            style.borderFocus       = Color(208, 148, 245, 255);
            style.text              = Color(244, 242, 250, 255);
            style.textDim           = Color(172, 164, 196, 255);
            style.frameBg           = Color(32, 35, 50, 165);
            style.frameHover        = Color(48, 52, 74, 205);
            style.checkMark         = Color(214, 154, 248, 255);
            style.sliderGrab        = Color(186, 104, 228, 255);
            style.button            = Color(142, 44, 205, 235);
            style.buttonGradEnd     = Color(86, 20, 148, 245);
            style.buttonHover       = Color(164, 62, 224, 250);
            style.buttonActive      = Color(102, 26, 165, 255);
            style.toggleActive      = Color(148, 48, 210, 240);
            style.toggleHover       = Color(172, 68, 232, 255);
            style.separator         = Color(186, 145, 240, 42);
            style.disabledBg        = Color(26, 24, 36, 150);
            style.disabledText      = Color(112, 106, 132, 255);
            style.scrollbarBg       = Color(20, 22, 34, 170);
            style.scrollbarGrab     = Color(176, 130, 235, 155);
            style.secondaryBtn      = Color(38, 42, 62, 240);
            style.secondaryBtnHover = Color(54, 60, 86, 250);
            style.success           = Color(129, 199, 132, 255);
            style.warning           = Color(255, 213, 79, 255);
            style.danger            = Color(239, 110, 130, 255);
            style.accent            = Color(214, 154, 248, 255);
        } else if (theme == Theme::VelvetRose) {
            style.windowBg          = Color(28, 12, 22, 255);
            style.panelBg           = Color(48, 20, 36, 165);
            style.childBg           = Color(38, 16, 29, 150);
            style.popupBg           = Color(44, 18, 34, 248);
            style.tooltipBg         = Color(36, 14, 28, 248);
            style.modalDimBg        = Color(14, 5, 10, 200);
            style.border            = Color(248, 175, 198, 170);
            style.borderFocus       = Color(255, 205, 220, 255);
            style.text              = Color(255, 244, 248, 255);
            style.textDim           = Color(218, 176, 194, 255);
            style.frameBg           = Color(64, 26, 48, 175);
            style.frameHover        = Color(92, 38, 68, 215);
            style.checkMark         = Color(255, 150, 188, 255);
            style.sliderGrab        = Color(242, 126, 168, 255);
            style.button            = Color(224, 92, 144, 240);
            style.buttonGradEnd     = Color(148, 44, 92, 250);
            style.buttonHover       = Color(242, 112, 162, 255);
            style.buttonActive      = Color(178, 58, 108, 255);
            style.toggleActive      = Color(228, 98, 148, 245);
            style.toggleHover       = Color(246, 118, 168, 255);
            style.separator         = Color(248, 175, 198, 48);
            style.disabledBg        = Color(44, 22, 34, 150);
            style.disabledText      = Color(146, 106, 124, 255);
            style.scrollbarBg       = Color(40, 16, 30, 175);
            style.scrollbarGrab     = Color(248, 165, 195, 160);
            style.secondaryBtn      = Color(74, 30, 54, 240);
            style.secondaryBtnHover = Color(102, 42, 74, 250);
            style.accent            = Color(255, 182, 206, 255);
        } else if (theme == Theme::LightGlass) {
            style.windowBg          = Color(234, 238, 244, 255);
            style.panelBg           = Color(246, 248, 252, 215);
            style.childBg           = Color(238, 242, 248, 200);
            style.popupBg           = Color(248, 250, 253, 250);
            style.tooltipBg         = Color(32, 38, 50, 245);
            style.modalDimBg        = Color(20, 26, 38, 120);
            style.border            = Color(186, 196, 212, 185);
            style.borderFocus       = Color(45, 110, 215, 255);
            style.text              = Color(28, 34, 46, 255);
            style.textDim           = Color(96, 108, 128, 255);
            style.frameBg           = Color(224, 230, 240, 210);
            style.frameHover        = Color(212, 220, 234, 235);
            style.checkMark         = Color(45, 110, 215, 255);
            style.sliderGrab        = Color(45, 110, 215, 255);
            style.button            = Color(56, 122, 226, 245);
            style.buttonGradEnd     = Color(36, 94, 196, 250);
            style.buttonHover       = Color(72, 136, 236, 255);
            style.buttonActive      = Color(30, 82, 176, 255);
            style.toggleActive      = Color(48, 118, 224, 245);
            style.toggleHover       = Color(66, 134, 238, 255);
            style.separator         = Color(175, 186, 204, 95);
            style.disabledBg        = Color(222, 228, 236, 180);
            style.disabledText      = Color(145, 155, 172, 255);
            style.scrollbarBg       = Color(222, 228, 238, 180);
            style.scrollbarGrab     = Color(162, 174, 194, 220);
            style.secondaryBtn      = Color(216, 224, 236, 240);
            style.secondaryBtnHover = Color(200, 210, 226, 250);
            style.success           = Color(34, 138, 68, 255);
            style.warning           = Color(190, 118, 12, 255);
            style.danger            = Color(204, 52, 58, 255);
            style.accent            = Color(38, 102, 204, 255);
        }
    }

    void CycleTheme() {
        int next = (static_cast<int>(currentTheme) + 1) % static_cast<int>(Theme::Count);
        ApplyTheme(static_cast<Theme>(next));
    }

    [[nodiscard]] std::string_view GetCurrentThemeName() const noexcept {
        switch (currentTheme) {
            case Theme::CyberPurple: return "Cyber Purple";
            case Theme::VelvetRose:  return "Velvet Rose";
            case Theme::LightGlass:  return "Light Glass";
            default:                 return "Silver Fang";
        }
    }

    bool ThemeSwitcherButton(int customW = 115, int customH = 34) {
        std::string label(GetCurrentThemeName());
        if (Button(label, customW, customH)) {
            CycleTheme();
            RequestRedraw(true);
            return true;
        }
        return false;
    }

    bool InitGLES3(NVGcontext* externalVg, float density = 2.5f) {
        vg = externalVg;
        dpiScale = std::max(1.0f, density);
        textWidthCacheRegular.clear();
        textWidthCacheBold.clear();
        wrapTextCache.clear();

        if (!vg) return false;

        fontRegularId = nvgCreateFont(vg, "sans", "/system/fonts/Roboto-Regular.ttf");
        if (fontRegularId < 0) {
            fontRegularId = nvgCreateFont(vg, "sans", "/system/fonts/DroidSans.ttf");
        }
        fontBoldId = nvgCreateFont(vg, "sans-bold", "/system/fonts/Roboto-Bold.ttf");
        if (fontBoldId < 0) {
            fontBoldId = fontRegularId;
        }
        auto addSysFallback = [&](const char* name, const char* path) {
            int fb = nvgCreateFont(vg, name, path);
            if (fb >= 0) {
                nvgAddFallbackFontId(vg, fontRegularId, fb);
                if (fontBoldId >= 0 && fontBoldId != fontRegularId) {
                    nvgAddFallbackFontId(vg, fontBoldId, fb);
                }
            }
        };
        addSysFallback("fallback-sym", "/system/fonts/NotoSansSymbols-Regular-Subsetted.ttf");
        addSysFallback("fallback-sym2", "/system/fonts/NotoSansSymbols-Regular-Subsetted2.ttf");
        return (fontRegularId >= 0);
    }

    bool LoadIconFontFromMemory(const uint8_t* ttfData, int dataSize) {
        if (!vg || !ttfData || dataSize <= 0 || fontRegularId < 0) return false;
        auto* ptr = const_cast<unsigned char*>(reinterpret_cast<const unsigned char*>(ttfData));
        int iconId = nvgCreateFontMem(vg, "ktui-icons", ptr, dataSize, 0);
        if (iconId < 0) return false;

        nvgAddFallbackFontId(vg, fontRegularId, iconId);
        if (fontBoldId >= 0 && fontBoldId != fontRegularId) {
            nvgAddFallbackFontId(vg, fontBoldId, iconId);
        }
        textWidthCacheRegular.clear();
        textWidthCacheBold.clear();
        wrapTextCache.clear();
        return true;
    }

    void Shutdown() {
        ReleaseGlyphAtlas();
        textWidthCacheRegular.clear();
        textWidthCacheBold.clear();
        wrapTextCache.clear();
        vg = nullptr;
    }

    void SetSafeAreaInsets(int topPx, int bottomPx) noexcept {
        safeAreaTop = std::max(0, topPx);
        safeAreaBottom = std::max(0, bottomPx);
    }

    void RequestRedraw(bool force = false) {
        if (!onRequestRedraw) return;
        uint64_t now = NowMs();
        uint64_t intervalMs = (style.animFps > 0) ? (1000ULL / static_cast<uint64_t>(style.animFps)) : 33ULL;
        if (force || (now - lastRedrawRequestMs >= intervalMs)) {
            lastRedrawRequestMs = now;
            onRequestRedraw();
        }
    }

    void OnTouchDown(int x, int y) {
        touchPos = { x, y };
        touchStartPos = { x, y };
        lastTouchDragPos = { x, y };
        touchDown = true;
        touchClicked = true;
        touchIsDraggingScroll = false;
        touchEndedAfterDrag = false;
        scrollVelocityY = 0.0f;
        inertiaChildId = 0;
        touchDownTimeMs = NowMs();
        RequestRedraw(true);
    }

    void OnTouchMove(int x, int y) {
        if (!touchDown) return;
        int dy = y - lastTouchDragPos.y;
        lastTouchDragPos = { x, y };
        touchPos = { x, y };

        float maxChildScroll = 0.0f;
        if (activeScrollChildId != 0) {
            if (auto it = childMaxScrollMap.find(activeScrollChildId); it != childMaxScrollMap.end()) {
                maxChildScroll = std::max(0.0f, it->second);
            }
        }

        if (!touchIsDraggingScroll && activeDragId == 0) {
            int totalMove = std::abs(x - touchStartPos.x) + std::abs(y - touchStartPos.y);
            bool canScrollChild = (activeScrollChildId != 0) && (maxChildScroll > 0.0f);
            bool canScrollWindow = style.enableWindowScroll && (lastMaxWinScroll > 0.0f);
            if (totalMove > S(8) && (canScrollChild || canScrollWindow)) {
                touchIsDraggingScroll = true;
            }
        }

        if (touchIsDraggingScroll) {
            float dt = std::max(0.008f, deltaTime);
            scrollVelocityY = (-static_cast<float>(dy) / dt) * 0.65f;
            if (activeScrollChildId != 0) {
                inertiaChildId = activeScrollChildId;
                float& s = childScrollMap.try_emplace(activeScrollChildId, 0.0f).first->second;
                s = std::clamp(s - static_cast<float>(dy), 0.0f, maxChildScroll);
            } else if (style.enableWindowScroll && lastMaxWinScroll > 0.0f) {
                inertiaChildId = 0;
                windowScrollY = std::clamp(windowScrollY - static_cast<float>(dy), 0.0f, lastMaxWinScroll);
            }
        }
        RequestRedraw(false);
    }

    void OnTouchUp(int x, int y) {
        touchPos = { x, y };
        touchDown = false;
        touchReleased = true;
        touchEndedAfterDrag = touchIsDraggingScroll;
        if (!touchIsDraggingScroll) {
            scrollVelocityY = 0.0f;
        }
        activeDragId = 0;
        activeScrollChildId = 0;
        touchIsDraggingScroll = false;
        RequestRedraw(true);
    }

    void OnTextCommit(std::string_view utf8Text) {
        if (focusedInputId != 0 && !utf8Text.empty()) {
            pendingTextCommits.emplace_back(utf8Text);
            RequestRedraw(true);
        }
    }

    void OnKeyBackspace() {
        if (focusedInputId != 0) {
            pendingBackspaceCount++;
            RequestRedraw(true);
        }
    }

    void OnKeyEnter() {
        if (focusedInputId != 0) {
            pendingEnterPressed = true;
            RequestRedraw(true);
        }
    }

    void BeginFrame(int width, int height) {
        clientW = width;
        clientH = height;
        if (!vg) return;

        glViewport(0, 0, width, height);
        glClearColor(style.windowBg.r / 255.0f, style.windowBg.g / 255.0f, style.windowBg.b / 255.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

        nvgBeginFrame(vg, static_cast<float>(width), static_cast<float>(height), 1.0f);
        BeginFrameState();
        DrawGlassBackdrop(width, height);
    }

    void EndFrame() {
        if (!vg) return;
        EndFrameState();
        nvgEndFrame(vg);
    }

    void BeginHUDFrame(int width, int height) {
        clientW = width;
        clientH = height;
        if (!vg) return;
        nvgBeginFrame(vg, static_cast<float>(width), static_cast<float>(height), 1.0f);
        BeginFrameState();
    }

    void EndHUDFrame() {
        if (!vg) return;
        EndFrameState();
        nvgEndFrame(vg);
    }

    [[nodiscard]] bool HasActiveAnimations() const noexcept {
        return hasActiveAnimations || hasBackdropAnimation;
    }

    [[nodiscard]] int GetNextFrameDelayMs() const noexcept {
        if (hasActiveAnimations) return (style.animFps > 0) ? (1000 / style.animFps) : 33;
        if (hasBackdropAnimation) return (style.backdropFps > 0) ? (1000 / style.backdropFps) : 66;
        return 0;
    }

    [[nodiscard]] bool WantsVsync() const noexcept {
        return sideMenuSliding || touchIsDraggingScroll ||
               (activeDragId != 0) || (std::abs(scrollVelocityY) > 12.0f);
    }

    // --- LAYOUT E CONTROLE FLUENTE ---

    [[nodiscard]] int GetAvailWidth() const noexcept { return std::max(0, regionRight - cursorX); }

    [[nodiscard]] int GetTextWidth(std::string_view textUtf8, bool bold = false) {
        int px = CalcTextWidth(StripIdSuffix(textUtf8), bold);
        return (dpiScale > 0.0f) ? static_cast<int>(std::ceil(px / dpiScale)) : px;
    }

    Context& SetCursorPos(int x, int y) noexcept {
        cursorX = x;
        cursorY = y;
        return *this;
    }

    [[nodiscard]] int GetCursorX() const noexcept { return cursorX; }
    [[nodiscard]] int GetCursorY() const noexcept { return cursorY; }
    [[nodiscard]] int GetClientWidth() const noexcept { return clientW; }
    [[nodiscard]] int GetClientHeight() const noexcept { return clientH; }
    [[nodiscard]] int GetLogicalWidth() const noexcept {
        return (dpiScale > 0.0f) ? static_cast<int>(clientW / dpiScale) : clientW;
    }
    [[nodiscard]] int GetLogicalHeight() const noexcept {
        return (dpiScale > 0.0f) ? static_cast<int>(clientH / dpiScale) : clientH;
    }

    Context& SameLineWrap(int nextItemWidth) noexcept {
        int nextX = lastItemRight + S(style.itemSpacingX);
        if (nextX + S(nextItemWidth) <= regionRight) {
            cursorX = nextX;
            cursorY = lastItemTop;
        } else {
            cursorX = regionLeft;
        }
        return *this;
    }

    Context& AlignTextToFramePadding() noexcept {
        alignTextToFrame = true;
        return *this;
    }

    Context& AlignText() noexcept {
        return AlignTextToFramePadding();
    }

    Context& SameLine(int offsetX = 0) noexcept {
        if (offsetX > 0) cursorX = regionLeft + S(offsetX);
        else cursorX = lastItemRight + S(style.itemSpacingX);
        cursorY = lastItemTop;
        return *this;
    }

    Context& SameLineRight(int offsetFromRight) noexcept {
        cursorX = std::max(regionLeft, regionRight - S(offsetFromRight));
        cursorY = lastItemTop;
        return *this;
    }

    Context& Spacing(int dp = -1) noexcept {
        cursorY += (dp < 0) ? S(style.itemSpacingY) : S(dp);
        return *this;
    }

    Context& Separator() {
        int y = cursorY + S(3);
        int l = regionLeft, r = regionRight;
        Color c = style.border;
        QueueOrDraw([=]() { DrawLine(l, y, r, y, c); });
        cursorY += S(10);
        return *this;
    }

    Context& SeparatorText(std::string_view labelUtf8, Color labelCol = Color(0, 0, 0, 0)) {
        std::string disp(StripIdSuffix(labelUtf8));
        int h = S(22);
        int y = cursorY;
        int l = regionLeft, r = regionRight;
        int midY = y + h / 2;
        int textW = CalcTextWidth(disp, true);
        int pad = S(8);
        Color col = (labelCol.a > 0) ? labelCol : style.accent;
        Color lineCol = style.border;

        QueueOrDraw([=]() {
            int line1End = l + S(12);
            if (line1End > l) DrawLine(l, midY, line1End, midY, lineCol);
            int textX = line1End + pad;
            int drawW = std::min(textW + S(4), std::max(0, r - textX));
            DrawTextInternal(textX, y, drawW, h, disp, col, true, ALIGN_LEFT);
            int line2Start = textX + drawW + pad;
            if (line2Start < r) DrawLine(line2Start, midY, r, midY, lineCol);
        });

        AdvanceCursor(r - l, h);
        return *this;
    }

    Context& Columns(int count) noexcept {
        if (count <= 1) {
            colCount = 1;
            colIndex = 0;
            regionLeft = savedRegionLeft;
            regionRight = savedRegionRight;
            cursorX = regionLeft;
            cursorY = colMaxY;
        } else {
            colCount = count;
            colIndex = 0;
            savedRegionLeft = regionLeft;
            savedRegionRight = regionRight;
            colStartY = cursorY;
            colMaxY = cursorY;
            UpdateColumnBounds();
        }
        return *this;
    }

    Context& NextColumn() noexcept {
        if (colCount <= 1) return *this;
        colMaxY = std::max(colMaxY, cursorY);
        colIndex = (colIndex + 1) % colCount;
        cursorY = colStartY;
        UpdateColumnBounds();
        return *this;
    }

    void BeginDisabled(bool disabled = true) { disabledStack.push_back(disabled); }
    void EndDisabled() { if (!disabledStack.empty()) disabledStack.pop_back(); }

    // --- CONTAINERS (PAINÉIS E ÁREA COM SCROLL POR TOQUE) ---

    void BeginPanel(std::string_view titleUtf8 = "", Color titleColor = Color(0, 0, 0, 0), int customWidth = -1) {
        PanelState ps{};
        ps.startY = cursorY;
        ps.left = cursorX;
        ps.right = (customWidth > 0) ? (cursorX + S(customWidth)) : regionRight;
        ps.savedRegionLeft = regionLeft;
        ps.savedRegionRight = regionRight;
        ps.title = std::string(StripIdSuffix(titleUtf8));
        ps.titleColor = (titleColor.a > 0) ? titleColor : style.accent;
        panelStack.push_back(std::move(ps));

        int pad = S(12);
        regionLeft = panelStack.back().left + pad;
        regionRight = panelStack.back().right - pad;
        cursorX = regionLeft;
        cursorY += pad;

        if (!panelStack.back().title.empty()) {
            int availTitleW = std::max(S(24), regionRight - regionLeft);
            int logicalTitleW = (dpiScale > 0.0f) ? static_cast<int>(availTitleW / dpiScale) : availTitleW;
            panelStack.back().titleLines = WrapTextCached(panelStack.back().title, logicalTitleW, true);
            int rows = std::max(1, static_cast<int>(panelStack.back().titleLines.size()));
            cursorY += rows * S(22) + (rows - 1) * S(2) + S(4);
        }
    }

    void EndPanel() {
        if (panelStack.empty()) return;
        PanelState ps = std::move(panelStack.back());
        panelStack.pop_back();

        int pad = S(12);
        int panelBottom = cursorY + pad - S(style.itemSpacingY);
        int w = ps.right - ps.left;
        int h = panelBottom - ps.startY;
        float r = static_cast<float>(S(style.rounding));
        Color bg = style.panelBg;
        Color bdr = style.border;

        auto drawSelf = [this, ps = std::move(ps), pad, panelBottom, w, h, r, bg, bdr]() mutable {
            DrawRoundRect(ps.left, ps.startY, w, h, S(style.rounding), bg, Color(0, 0, 0, 0));

            if (vg && w > 0 && h > 0) {
                Color topRim = (bdr.a > 0) ? bdr : Color(255, 255, 255, 75);
                Color botRim(topRim.r, topRim.g, topRim.b, static_cast<uint8_t>(topRim.a * 0.35f));
                NVGpaint glassBorder = nvgLinearGradient(
                    vg, static_cast<float>(ps.left), static_cast<float>(ps.startY),
                    static_cast<float>(ps.left), static_cast<float>(panelBottom),
                    topRim.ToNVG(),
                    botRim.ToNVG()
                );
                nvgBeginPath(vg);
                nvgRoundedRect(vg, ps.left + 0.5f, ps.startY + 0.5f, w - 1.0f, h - 1.0f, r);
                nvgStrokePaint(vg, glassBorder);
                nvgStrokeWidth(vg, std::max(1.0f, 1.0f * dpiScale * 0.5f));
                nvgStroke(vg);
            }

            if (!ps.titleLines.empty()) {
                int lineH = S(22);
                int innerGap = S(2);
                int titleY = ps.startY + S(10);
                for (size_t i = 0; i < ps.titleLines.size(); ++i) {
                    int ly = titleY + static_cast<int>(i) * (lineH + innerGap);
                    DrawTextInternal(ps.left + pad, ly, std::max(0, w - pad * 2), lineH,
                                     ps.titleLines.at(i), ps.titleColor, true, ALIGN_LEFT);
                }
                int rows = static_cast<int>(ps.titleLines.size());
                int sepY = titleY + rows * lineH + (rows - 1) * innerGap + S(2);
                DrawLine(ps.left + pad, sepY, ps.right - pad, sepY, bdr);
            }

            for (auto& fn : ps.deferredDraws) fn();
        };

        if (inModalRender) {
            modalDraws.emplace_back(std::move(drawSelf));
        } else if (!panelStack.empty()) {
            panelStack.back().deferredDraws.emplace_back(std::move(drawSelf));
        } else {
            drawSelf();
        }

        regionLeft = ps.savedRegionLeft;
        regionRight = ps.savedRegionRight;
        cursorX = regionLeft;
        cursorY = panelBottom + S(style.itemSpacingY);
    }

    void BeginChild(std::string_view idStr, int customW = -1, int customH = 220, bool border = true) {
        std::string key = "child_";
        key.append(idStr);
        int id = HashString(key);
        int w = (customW < 0) ? GetAvailWidth() : S(customW);
        int bottomSafe = S(style.windowPadding);
        int h = (customH <= 0) ? std::max(S(80), clientH - cursorY - bottomSafe) : S(customH);
        int x = cursorX, y = cursorY;

        bool touchedInside = !modalBlocking && (openComboId == 0) && IsTouchInRect(x, y, w, h);
        if (touchedInside && touchClicked && activeDragId == 0) {
            activeScrollChildId = id;
        }

        float& scrollRef = childScrollMap.try_emplace(id, 0.0f).first->second;
        float maxPrev = childMaxScrollMap.try_emplace(id, 0.0f).first->second;
        float scrollY = std::clamp(scrollRef, 0.0f, maxPrev);
        scrollRef = scrollY;

        ChildState cs{};
        cs.id = id;
        cs.x = x;
        cs.y = y;
        cs.w = w;
        cs.h = h;
        cs.border = border;
        cs.savedRegionLeft = regionLeft;
        cs.savedRegionRight = regionRight;
        cs.savedCursorX = cursorX;
        cs.savedCursorY = cursorY;
        cs.startContentY = y + S(8) - static_cast<int>(std::round(scrollY));
        childStack.push_back(cs);

        Color bgCol = style.childBg;
        Color bdrCol = border ? style.border : style.childBg;
        int rad = S(style.rounding);
        QueueOrDraw([=]() {
            DrawRoundRect(x, y, w, h, rad, bgCol, bdrCol);
        });

        int pad = S(10);
        int scrollBarSpace = S(8);
        regionLeft = x + pad;
        regionRight = x + w - pad - scrollBarSpace;
        cursorX = regionLeft;
        cursorY = cs.startContentY;

        int cx = x + 1, cy = y + 1;
        int cw = std::max(0, w - 2), ch = std::max(0, h - 2);
        PushClipLogical(cx, cy, cw, ch);
        QueueOrDraw([=]() {
            if (vg) {
                nvgSave(vg);
                nvgIntersectScissor(vg, static_cast<float>(cx), static_cast<float>(cy),
                                    static_cast<float>(cw), static_cast<float>(ch));
            }
        });
    }

    void EndChild() {
        if (childStack.empty()) return;
        ChildState cs = childStack.back();
        childStack.pop_back();

        PopClipLogical();
        QueueOrDraw([=]() {
            if (vg) nvgRestore(vg);
        });

        int contentH = (cursorY - cs.startContentY) + S(8);
        int maxScroll = std::max(0, contentH - cs.h);
        childMaxScrollMap.insert_or_assign(cs.id, static_cast<float>(maxScroll));
        float& scrollY = childScrollMap.try_emplace(cs.id, 0.0f).first->second;
        scrollY = std::clamp(scrollY, 0.0f, static_cast<float>(maxScroll));

        if (maxScroll > 0 && cs.h > S(24)) {
            int barW = S(4);
            int barX = cs.x + cs.w - barW - S(3);
            int barY = cs.y + S(6);
            int barH = cs.h - S(12);
            Color sbBg = style.scrollbarBg;
            Color sbGrab = style.scrollbarGrab;

            float visibleRatio = std::clamp(static_cast<float>(cs.h) / static_cast<float>(contentH), 0.12f, 1.0f);
            int grabH = std::max(S(22), static_cast<int>(std::round(barH * visibleRatio)));
            float scrollRatio = scrollY / static_cast<float>(maxScroll);
            int grabY = barY + static_cast<int>(std::round((barH - grabH) * scrollRatio));

            QueueOrDraw([=]() {
                DrawRoundRect(barX, barY, barW, barH, barW / 2, sbBg, sbBg);
                DrawRoundRect(barX, grabY, barW, grabH, barW / 2, sbGrab, sbGrab);
            });
        }

        regionLeft = cs.savedRegionLeft;
        regionRight = cs.savedRegionRight;
        cursorX = cs.savedCursorX;
        cursorY = cs.savedCursorY;
        AdvanceCursor(cs.w, cs.h);
    }

    // --- WIDGETS ---

    Context& Text(std::string_view textUtf8, bool bold = false) {
        return TextColored(style.text, textUtf8, bold);
    }

    Context& TextColored(Color color, std::string_view textUtf8, bool bold = false) {
        std::string disp(StripIdSuffix(textUtf8));
        int offsetY = alignTextToFrame ? S(8) : 0;
        alignTextToFrame = false;
        if (IsDisabled()) color = style.disabledText;
        else color = EnsureContrast(color);
        int h = S(22);
        int w = CalcTextWidth(disp, bold);
        int drawW = std::min(w + S(4), GetAvailWidth());
        int x = cursorX, y = cursorY + offsetY;

        float fScale = currentFontScale;
        QueueOrDraw([this, x, y, drawW, h, disp = std::move(disp), color, bold, fScale]() {
            DrawTextInternal(x, y, drawW, h, disp, color, bold, ALIGN_LEFT, fScale);
        });
        AdvanceCursor(drawW, h);
        return *this;
    }
	
	Context& TextTitle(std::string_view textUtf8, Color color = Color(0, 0, 0, 0)) {
        Color col = (color.a > 0) ? color : style.accent;
        float prevScale = currentFontScale;
        currentFontScale = 1.22f;
        TextColored(col, textUtf8, true);
        currentFontScale = prevScale;
        return *this;
    }

    Context& TextSmall(std::string_view textUtf8, Color color = Color(0, 0, 0, 0), bool bold = false) {
        Color col = (color.a > 0) ? color : style.textDim;
        float prevScale = currentFontScale;
        currentFontScale = 0.86f;
        TextColored(col, textUtf8, bold);
        currentFontScale = prevScale;
        return *this;
    }

    Context& TextWrapped(std::string_view textUtf8, Color color = Color(0, 0, 0, 0), bool bold = false) {
        std::string_view disp = StripIdSuffix(textUtf8);
        Color col = (color.a > 0) ? color : style.text;
        if (IsDisabled()) col = style.disabledText;
        else col = EnsureContrast(col);

        int availW = GetAvailWidth();
        int availLogicalW = (dpiScale > 0.0f) ? static_cast<int>(availW / dpiScale) : availW;
        const auto& lines = WrapTextCached(disp, availLogicalW, bold);

        int lineH = S(22);
        int innerGap = S(2);
        int startX = cursorX;
        int startY = cursorY;

        for (size_t i = 0; i < lines.size(); ++i) {
            int ly = startY + static_cast<int>(i) * (lineH + innerGap);
            std::string lineStr = lines.at(i);
            if (!lineStr.empty()) {
                QueueOrDraw([this, startX, ly, availW, lineH, lineStr = std::move(lineStr), col, bold]() {
                    DrawTextInternal(startX, ly, availW, lineH, lineStr, col, bold, ALIGN_LEFT);
                });
            }
        }

        int totalH = lines.empty()
            ? lineH
            : static_cast<int>(lines.size()) * lineH + static_cast<int>(lines.size() - 1) * innerGap;
        AdvanceCursor(availW, totalH);
        return *this;
    }

    Context& Badge(std::string_view textUtf8, Color accentColor = Color(0, 0, 0, 0)) {
        if (accentColor.a == 0) accentColor = style.accent;
        accentColor = EnsureContrast(accentColor);
        std::string disp(StripIdSuffix(textUtf8));
        int padX = S(10);
        int h = S(24);
        int textW = CalcTextWidth(disp, true);
        int w = std::min(textW + padX * 2, GetAvailWidth());
        int x = cursorX, y = cursorY;

        Color bgCol = Color::Lerp(style.panelBg, accentColor, 0.20f);
        Color borderCol = Color::Lerp(style.panelBg, accentColor, 0.68f);

        QueueOrDraw([this, x, y, w, h, padX, bgCol, borderCol, disp = std::move(disp), accentColor]() {
            DrawRoundRect(x, y, w, h, h / 2, bgCol, borderCol);
            DrawTextInternal(x + padX, y, std::max(0, w - padX * 2), h, disp, accentColor, true, ALIGN_CENTER);
        });
        AdvanceCursor(w, h);
        return *this;
    }

    Context& KeyValue(std::string_view keyUtf8, std::string_view valUtf8, Color valColor = Color(0, 0, 0, 0)) {
        std::string dispKey(StripIdSuffix(keyUtf8));
        dispKey.append(": ");
        std::string_view dispVal = StripIdSuffix(valUtf8);
        int lineH = S(22);
        int innerGap = S(2);
        int x = cursorX, y = cursorY;
        int availW = GetAvailWidth();
        int keyW = std::min(CalcTextWidth(dispKey, false), availW);
        int valW = std::max(0, availW - keyW);

        Color kCol = IsDisabled() ? style.disabledText : style.textDim;
        Color vCol = IsDisabled() ? style.disabledText : ((valColor.a > 0) ? valColor : style.text);
        if (!IsDisabled()) vCol = EnsureContrast(vCol);

        int valLogicalW = (dpiScale > 0.0f) ? static_cast<int>(valW / dpiScale) : valW;
        if (valLogicalW < 40) valLogicalW = (dpiScale > 0.0f) ? static_cast<int>(availW / dpiScale) : availW;

        std::vector<std::string> valLines = WrapTextCached(dispVal, valLogicalW, true);
        bool putOnNextLine = (valW < S(40)) && !dispVal.empty();
        int totalRows = std::max(1, static_cast<int>(valLines.size()) + (putOnNextLine ? 1 : 0));

        QueueOrDraw([this, x, y, keyW, valW, availW, lineH, innerGap, dispKey = std::move(dispKey), kCol, vCol, putOnNextLine, valLines = std::move(valLines)]() {
            DrawTextInternal(x, y, keyW, lineH, dispKey, kCol, false, ALIGN_LEFT);
            for (size_t i = 0; i < valLines.size(); ++i) {
                int vx = (i == 0 && !putOnNextLine) ? (x + keyW) : x;
                int vw = (i == 0 && !putOnNextLine) ? valW : availW;
                int vy = y + static_cast<int>(i + (putOnNextLine ? 1 : 0)) * (lineH + innerGap);
                if (!valLines.at(i).empty() && vw > 0) {
                    DrawTextInternal(vx, vy, vw, lineH, valLines.at(i), vCol, true, ALIGN_LEFT);
                }
            }
        });

        int totalH = totalRows * lineH + (totalRows - 1) * innerGap;
        AdvanceCursor(availW, totalH);
        return *this;
    }

    Context& InputTextReadOnly(std::string_view textUtf8, int customWidth = -1) {
        int availW = GetAvailWidth();
        int w = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        int h = S(style.touchHeight);
        int x = cursorX, y = cursorY;
        std::string textCopy(textUtf8);

        QueueOrDraw([this, x, y, w, h, textCopy = std::move(textCopy)]() {
            DrawRoundRect(x, y, w, h, S(style.rounding), style.frameBg, style.border);
            DrawTextInternal(x + S(10), y, std::max(0, w - S(20)), h, textCopy,
                             textCopy.empty() ? style.textDim : style.text, false, ALIGN_LEFT);
        });
        AdvanceCursor(w, h);
        return *this;
    }

    bool InputText(std::string_view idStr, std::string& bufferUtf8, std::string_view placeholderUtf8 = "",
                   int customWidth = -1, bool isPassword = false) {
        std::string key = "inp_";
        key.append(idStr);
        int id = HashString(key);
        int availW = GetAvailWidth();
        int w = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        int h = S(style.touchHeight);
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool touched = RegisterInteractive(x, y, w, h, disabled);

        if (touchReleased && !touchIsDraggingScroll && !disabled && !modalBlocking && openComboId == 0) {
            if (touched) {
                focusedInputId = id;
                cursorBlinkStart = NowMs();
                if (onShowKeyboard) onShowKeyboard(true);
            } else if (focusedInputId == id) {
                focusedInputId = 0;
                if (onShowKeyboard) onShowKeyboard(false);
            }
        }

        bool focused = (focusedInputId == id) && !disabled;
        bool changed = false;

        if (focused) {
            inputRenderedThisFrame = true;
            hasActiveAnimations = true;
            for (const auto& txt : pendingTextCommits) {
                cursorBlinkStart = NowMs();
                bufferUtf8 += txt;
                changed = true;
            }
            for (int b = 0; b < pendingBackspaceCount; ++b) {
                cursorBlinkStart = NowMs();
                if (!bufferUtf8.empty()) {
                    PopLastUtf8Char(bufferUtf8);
                    changed = true;
                }
            }
            if (pendingEnterPressed) {
                focusedInputId = 0;
                focused = false;
                if (onShowKeyboard) onShowKeyboard(false);
            }
        }

        std::string displayStr = bufferUtf8;
        if (isPassword && !bufferUtf8.empty()) {
            size_t chars = CountUtf8Chars(bufferUtf8);
            displayStr = std::string(chars, '*');
        }

        float focusT = Animate(id * 2, focused ? 1.0f : 0.0f, 16.0f);
        Color bgCol = disabled ? style.disabledBg : Color::Lerp(style.frameBg, style.frameHover, focusT);
        Color borderCol = focused ? style.borderFocus : style.border;
        std::string placeholderCopy(placeholderUtf8);

        QueueOrDraw([this, x, y, w, h, bgCol, borderCol, focused, disabled,
                     displayStr = std::move(displayStr), placeholderCopy = std::move(placeholderCopy)]() {
            DrawRoundRect(x, y, w, h, S(style.rounding), bgCol, borderCol);
            int padX = S(10);
            int innerW = std::max(0, w - padX * 2);

            PushClip(x + padX, y + 2, innerW, h - 4);
            int textW = CalcTextWidth(displayStr, false);
            int scrollTextX = (focused && textW > innerW - S(4)) ? (textW - (innerW - S(4))) : 0;

            if (displayStr.empty() && !placeholderCopy.empty()) {
                DrawTextInternal(x + padX, y, innerW, h, placeholderCopy, style.textDim, false, ALIGN_LEFT);
            } else if (!displayStr.empty()) {
                DrawTextInternal(x + padX - scrollTextX, y, innerW + scrollTextX + S(20), h, displayStr,
                                 disabled ? style.disabledText : style.text, false, ALIGN_LEFT);
            }

            if (focused) {
                uint64_t elapsed = NowMs() - cursorBlinkStart;
                if ((elapsed / 500) % 2 == 0) {
                    int cx = x + padX + textW - scrollTextX;
                    DrawLine(cx, y + S(7), cx, y + h - S(7), style.text);
                }
            }
            PopClip();
        });

        AdvanceCursor(w, h);
        return changed;
    }

    bool InputTextMultiline(std::string_view idStr, std::string& bufferUtf8, int customWidth = -1,
                            int customHeight = 180, bool readOnly = false) {
        std::string key = "ml_";
        key.append(idStr);
        int id = HashString(key);
        int availW = GetAvailWidth();
        int w = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        int bottomSafe = S(style.windowPadding);
        int h = (customHeight <= 0) ? std::max(S(100), clientH - cursorY - bottomSafe) : S(customHeight);
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool insideBox = !disabled && !modalBlocking && (openComboId == 0) &&
                         IsInsideActiveClip(x, y, w, h) && IsTouchInRect(x, y, w, h);
        if (insideBox) {
            interactiveRects.push_back({ x, y, x + w, y + h });
            if (touchClicked && activeDragId == 0) {
                activeScrollChildId = id;
            }
        }
        bool touched = insideBox;

        if (touchReleased && !touchIsDraggingScroll && !disabled && !readOnly && !modalBlocking && openComboId == 0) {
            if (touched) {
                focusedInputId = id;
                cursorBlinkStart = NowMs();
                if (onShowKeyboard) onShowKeyboard(true);
            } else if (focusedInputId == id) {
                focusedInputId = 0;
                if (onShowKeyboard) onShowKeyboard(false);
            }
        }

        bool focused = (focusedInputId == id) && !disabled && !readOnly;
        bool changed = false;

        if (focused) {
            inputRenderedThisFrame = true;
            hasActiveAnimations = true;
            for (const auto& txt : pendingTextCommits) {
                cursorBlinkStart = NowMs();
                bufferUtf8 += txt;
                changed = true;
            }
            for (int b = 0; b < pendingBackspaceCount; ++b) {
                cursorBlinkStart = NowMs();
                if (!bufferUtf8.empty()) {
                    PopLastUtf8Char(bufferUtf8);
                    changed = true;
                }
            }
            if (pendingEnterPressed) {
                cursorBlinkStart = NowMs();
                bufferUtf8.push_back('\n');
                changed = true;
            }
        }

        int pad = S(10);
        int scrollBarSpace = S(8);
        int innerW = std::max(S(24), w - pad * 2 - scrollBarSpace);
        int innerLogicalW = (dpiScale > 0.0f) ? static_cast<int>(innerW / dpiScale) : innerW;
        std::vector<std::string> lines = WrapTextCached(bufferUtf8, innerLogicalW, false);

        int lineH = S(22);
        int totalContentH = static_cast<int>(lines.size()) * lineH + pad * 2;
        int maxScroll = std::max(0, totalContentH - h);
        childMaxScrollMap.insert_or_assign(id, static_cast<float>(maxScroll));

        float& scrollY = childScrollMap.try_emplace(id, 0.0f).first->second;
        if (changed) scrollY = static_cast<float>(maxScroll);

        int sbHitW = S(16);
        if (maxScroll > 0 && !disabled && !modalBlocking && openComboId == 0 &&
            touchDown && IsTouchInRect(x + w - sbHitW, y, sbHitW, h)) {
            activeDragId = id;
            activeScrollChildId = 0;
            float ratio = std::clamp(
                static_cast<float>(touchPos.y - (y + S(6))) / std::max(1.0f, static_cast<float>(h - S(12))),
                0.0f, 1.0f
            );
            scrollY = ratio * static_cast<float>(maxScroll);
        }

        scrollY = std::clamp(scrollY, 0.0f, static_cast<float>(maxScroll));
        float finalScrollY = scrollY;

        Color borderCol = focused ? style.borderFocus : style.border;
        Color bgCol = disabled ? style.disabledBg : style.frameBg;

        QueueOrDraw([this, x, y, w, h, bgCol, borderCol, pad, innerW, lineH, finalScrollY,
                     disabled, focused, maxScroll, totalContentH, lines = std::move(lines)]() {
            DrawRoundRect(x, y, w, h, S(style.rounding), bgCol, borderCol);
            PushClip(x + 2, y + 2, std::max(0, w - 4), std::max(0, h - 4));

            int drawY = y + pad - static_cast<int>(std::round(finalScrollY));
            Color txtCol = disabled ? style.disabledText : style.text;

            for (size_t i = 0; i < lines.size(); ++i) {
                int ly = drawY + static_cast<int>(i) * lineH;
                if (ly + lineH >= y && ly <= y + h && !lines.at(i).empty()) {
                    DrawTextInternal(x + pad, ly, innerW, lineH, lines.at(i), txtCol, false, ALIGN_LEFT);
                }
            }

            if (focused) {
                uint64_t elapsed = NowMs() - cursorBlinkStart;
                if ((elapsed / 500) % 2 == 0) {
                    const std::string& lastLine = lines.empty() ? std::string() : lines.back();
                    int lastLineY = drawY + std::max(0, static_cast<int>(lines.size()) - 1) * lineH;
                    int cx = x + pad + CalcTextWidth(lastLine, false);
                    DrawLine(cx, lastLineY + S(2), cx, lastLineY + lineH - S(2), style.text);
                }
            }

            if (maxScroll > 0 && h > S(24)) {
                int barW = S(4);
                int barX = x + w - barW - S(3);
                int barY = y + S(6);
                int barH = h - S(12);
                float visibleRatio = std::clamp(static_cast<float>(h) / static_cast<float>(totalContentH), 0.12f, 1.0f);
                int grabH = std::max(S(20), static_cast<int>(std::round(barH * visibleRatio)));
                float scrollRatio = finalScrollY / static_cast<float>(maxScroll);
                int grabY = barY + static_cast<int>(std::round((barH - grabH) * scrollRatio));
                DrawRoundRect(barX, barY, barW, barH, barW / 2, style.scrollbarBg, style.scrollbarBg);
                DrawRoundRect(barX, grabY, barW, grabH, barW / 2, style.scrollbarGrab, style.scrollbarGrab);
            }

            PopClip();
        });

        AdvanceCursor(w, h);
        return changed;
    }

    bool Checkbox(std::string_view labelUtf8, bool& value) {
        std::string tag = "chk_";
        tag.append(labelUtf8);
        int id = MakeWidgetId(tag);
        std::string disp(StripIdSuffix(labelUtf8));
        int boxSz = S(22);
        int h = S(30);
        int textW = CalcTextWidth(disp, false);
        int totalW = std::min(boxSz + S(10) + textW + S(4), GetAvailWidth());
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool touched = RegisterInteractive(x, y, totalW, h, disabled);
        bool clicked = touched && touchReleased && !touchIsDraggingScroll;
        if (clicked) value = !value;

        float pressT = Animate(id * 2, (touched && touchDown) ? 1.0f : 0.0f, 18.0f);
        float checkT = Animate(id * 2 + 1, value ? 1.0f : 0.0f, 18.0f);

        Color bgCol = disabled ? style.disabledBg : Color::Lerp(style.frameBg, style.frameHover, pressT);
        Color txtCol = disabled ? style.disabledText : style.text;
        Color baseChk = disabled ? style.disabledText : style.checkMark;
        Color chkCol = Color::Lerp(bgCol, baseChk, checkT);

        QueueOrDraw([this, x, y, h, boxSz, totalW, bgCol, checkT, chkCol, txtCol, disp = std::move(disp)]() {
            int boxY = y + (h - boxSz) / 2;
            DrawRoundRect(x, boxY, boxSz, boxSz, S(5), bgCol, style.border);
            if (checkT > 0.02f) {
                DrawCheckmarkNVG(x, boxY, boxSz, chkCol);
            }
            DrawTextInternal(x + boxSz + S(10), y, std::max(0, totalW - boxSz - S(10)), h, disp, txtCol, false, ALIGN_LEFT);
        });

        AdvanceCursor(totalW, h);
        return clicked;
    }

    bool ToggleSwitch(std::string_view labelUtf8, bool& value) {
        std::string tag = "tgl_";
        tag.append(labelUtf8);
        int id = MakeWidgetId(tag);
        std::string disp(StripIdSuffix(labelUtf8));
        int swW = S(44);
        int swH = S(24);
        int h = S(30);
        int textW = disp.empty() ? 0 : (CalcTextWidth(disp, false) + S(10));
        int totalW = std::min(swW + textW + S(4), GetAvailWidth());
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool touched = RegisterInteractive(x, y, totalW, h, disabled);
        bool clicked = touched && touchReleased && !touchIsDraggingScroll;
        if (clicked) value = !value;

        float pressT = Animate(id * 2, (touched && touchDown) ? 1.0f : 0.0f, 18.0f);
        float switchT = Animate(id * 2 + 1, value ? 1.0f : 0.0f, 18.0f);

        Color offBg = Color::Lerp(style.frameBg, style.frameHover, pressT);
        Color onBg  = Color::Lerp(style.toggleActive, style.toggleHover, pressT);
        Color trackCol = disabled ? style.disabledBg : Color::Lerp(offBg, onBg, switchT);
        Color knobOnCol = (currentTheme == Theme::LightGlass) ? Color(255, 255, 255, 255) : style.text;
        Color knobCol   = disabled ? style.disabledText : Color::Lerp(style.textDim, knobOnCol, switchT);
        Color txtCol   = disabled ? style.disabledText : style.text;

        QueueOrDraw([this, x, y, h, swW, swH, totalW, disabled, switchT, trackCol, knobCol, txtCol, disp = std::move(disp)]() {
            int swY = y + (h - swH) / 2;
            DrawRoundRect(x, swY, swW, swH, swH / 2, trackCol, disabled ? style.border : trackCol);

            int pad = S(3);
            int knobSz = swH - pad * 2;
            int maxTravel = swW - knobSz - pad * 2;
            int knobX = x + pad + static_cast<int>(std::round(maxTravel * switchT));
            int knobY = swY + pad;
            DrawRoundRect(knobX, knobY, knobSz, knobSz, knobSz / 2, knobCol, knobCol);

            if (!disp.empty() && totalW > swW + S(10)) {
                DrawTextInternal(x + swW + S(10), y, totalW - swW - S(10), h, disp, txtCol, false, ALIGN_LEFT);
            }
        });

        AdvanceCursor(totalW, h);
        return clicked;
    }

    bool Button(std::string_view labelUtf8, int customW = 0, int customH = 0,
                Color customBg = Color(0, 0, 0, 0), Color customHover = Color(0, 0, 0, 0)) {
        std::string tag = "btn_";
        tag.append(labelUtf8);
        int id = MakeWidgetId(tag);
        std::string disp(StripIdSuffix(labelUtf8));
        int availW = GetAvailWidth();
        int w = (customW > 0) ? std::min(S(customW), availW)
                              : std::min(CalcTextWidth(disp, true) + S(style.framePaddingX * 2), availW);
        if (customW == -1) w = availW;
        int h = (customH > 0) ? S(customH) : S(style.touchHeight);
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool touched = RegisterInteractive(x, y, w, h, disabled);
        bool pressed = touched && touchDown && !touchIsDraggingScroll;
        bool clicked = touched && touchReleased && !touchIsDraggingScroll;
		if (clicked) {
            touchReleased = false;
        }
		
        float pressT = Animate(id * 2, pressed ? 1.0f : 0.0f, 22.0f);

        Color cNormal = (customBg.a > 0) ? customBg : style.button;
        Color cHover  = (customHover.a > 0) ? customHover : style.buttonHover;
        Color activeCol = Color::Lerp(cNormal, cHover, pressT);
        Color bgCol   = disabled ? style.disabledBg : activeCol;

        float luma    = 0.299f * bgCol.r + 0.587f * bgCol.g + 0.114f * bgCol.b;
        Color autoTxt = (luma < 145.0f) ? Color(246, 243, 244, 255) : Color(26, 32, 44, 255);
        Color txtCol  = disabled ? style.disabledText : autoTxt;

        QueueOrDraw([this, x, y, w, h, disabled, customBg, pressT, bgCol, txtCol, disp = std::move(disp)]() {
            if (!disabled && customBg.a == 0) {
                Color endCol = Color::Lerp(style.buttonGradEnd, style.buttonHover, pressT);
                DrawMeshRect(x, y, w, h, S(style.rounding), bgCol, endCol, bgCol);
            } else {
                DrawRoundRect(x, y, w, h, S(style.rounding), bgCol, disabled ? style.border : bgCol);
            }
            int pad = S(4);
            PushClip(x + pad, y, std::max(0, w - pad * 2), h);
            DrawTextInternal(x + pad, y, std::max(0, w - pad * 2), h, disp, txtCol, true, ALIGN_CENTER);
            PopClip();
        });

        AdvanceCursor(w, h);
        return clicked;
    }

    bool ToggleButton(std::string_view labelUtf8, bool active, int customW = 0, int customH = 0) {
        if (active) {
            return Button(labelUtf8, customW, customH, style.toggleActive, style.toggleHover);
        }
        return Button(labelUtf8, customW, customH);
    }

    bool IconButton(int customW, int customH, std::function<void(NVGcontext* vg, int x, int y, int w, int h)> onDrawIcon,
                    Color customBg = Color(0, 0, 0, 0), Color customHover = Color(0, 0, 0, 0)) {
        int id = MakeWidgetId("iconbtn");
        int w = S(customW);
        int h = S(customH);
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool touched = RegisterInteractive(x, y, w, h, disabled);
        bool pressed = touched && touchDown && !touchIsDraggingScroll;
        bool clicked = touched && touchReleased && !touchIsDraggingScroll;

        float pressT = Animate(id * 2, pressed ? 1.0f : 0.0f, 22.0f);

        Color cNormal = (customBg.a > 0) ? customBg : style.button;
        Color cHover  = (customHover.a > 0) ? customHover : style.buttonHover;
        Color activeCol = Color::Lerp(cNormal, cHover, pressT);
        Color bgCol   = disabled ? style.disabledBg : activeCol;

        QueueOrDraw([this, x, y, w, h, disabled, bgCol, onDrawIcon = std::move(onDrawIcon)]() {
            DrawRoundRect(x, y, w, h, S(style.rounding), bgCol, disabled ? style.border : bgCol);
            if (onDrawIcon && vg) onDrawIcon(vg, x, y, w, h);
        });

        AdvanceCursor(w, h);
        return clicked;
    }

    int ButtonRow(const std::vector<std::string>& labels, int customHeight = 0) {
        if (labels.empty()) return -1;
        int count = static_cast<int>(labels.size());
        int totalW = GetAvailWidth();
        int spacing = S(style.itemSpacingX);
        int btnW = std::max(S(32), (totalW - spacing * (count - 1)) / count);
        int startX = cursorX;
        int startY = cursorY;
        int clickedIndex = -1;

        for (int i = 0; i < count; ++i) {
            cursorX = startX + i * (btnW + spacing);
            cursorY = startY;
            int curW = (i == count - 1) ? std::max(btnW, (startX + totalW) - cursorX) : btnW;
            int logicalW = (dpiScale > 0.0f) ? static_cast<int>(std::round(curW / dpiScale)) : curW;
            if (Button(labels.at(static_cast<size_t>(i)), logicalW, customHeight)) {
                clickedIndex = i;
            }
        }
        return clickedIndex;
    }

    bool TabBar(int& currentTab, const std::vector<std::string>& labels, int customHeight = 38) {
        if (labels.empty()) return false;
        int count = static_cast<int>(labels.size());
        int totalW = GetAvailWidth();
        int h = S(customHeight);
        int x = cursorX, y = cursorY;
        int spacing = S(4);
        int tabW = std::max(S(32), (totalW - spacing * (count - 1)) / count);
        bool disabled = IsDisabled();
        bool changed = false;

        for (int i = 0; i < count; ++i) {
            int id = MakeWidgetId("tab_" + std::to_string(i));
            std::string disp(StripIdSuffix(labels.at(static_cast<size_t>(i))));
            int tx = x + i * (tabW + spacing);
            int curW = (i == count - 1) ? std::max(tabW, (x + totalW) - tx) : tabW;
            bool isSelected = (currentTab == i);

            bool touched = RegisterInteractive(tx, y, curW, h, disabled);
            if (touched && touchReleased && !touchIsDraggingScroll && currentTab != i) {
                currentTab = i;
                changed = true;
            }

            float pressT = Animate(id * 2, (touched && touchDown) ? 1.0f : 0.0f, 18.0f);
            float activeT = Animate(id * 2 + 1, isSelected ? 1.0f : 0.0f, 18.0f);

            Color baseBg = Color::Lerp(style.frameBg, style.frameHover, pressT);
            Color activeBg = Color::Lerp(style.toggleActive, style.toggleHover, pressT);
            Color bgCol = disabled ? style.disabledBg : Color::Lerp(baseBg, activeBg, activeT);
            Color selectedTxt = (currentTheme == Theme::LightGlass) ? Color(255, 255, 255, 255) : style.text;
            Color txtCol = disabled ? style.disabledText : (isSelected ? selectedTxt : Color::Lerp(style.textDim, style.text, pressT));

            QueueOrDraw([this, tx, y, curW, h, disabled, isSelected, bgCol, txtCol, disp = std::move(disp)]() {
                if (!disabled && isSelected) {
                    DrawMeshRect(tx, y, curW, h, S(style.rounding), bgCol, style.buttonGradEnd, style.borderFocus);
                } else {
                    DrawRoundRect(tx, y, curW, h, S(style.rounding), bgCol, style.border);
                }
                int pad = S(4);
                PushClip(tx + pad, y, std::max(0, curW - pad * 2), h);
                DrawTextInternal(tx + pad, y, std::max(0, curW - pad * 2), h, disp, txtCol, isSelected, ALIGN_CENTER);
                PopClip();
            });
        }

        AdvanceCursor(totalW, h);
        return changed;
    }

    bool SegmentedControl(int& currentIndex, const std::vector<std::string>& options, int customWidth = -1, int customHeight = 36) {
        if (options.empty()) return false;
        int count = static_cast<int>(options.size());
        int availW = GetAvailWidth();
        int totalW = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        int h = S(customHeight);
        int x = cursorX, y = cursorY;
        int segW = std::max(S(28), totalW / count);
        bool disabled = IsDisabled();
        bool changed = false;

        QueueOrDraw([=]() {
            DrawRoundRect(x, y, totalW, h, S(style.rounding), style.frameBg, style.border);
        });

        for (int i = 0; i < count; ++i) {
            int id = MakeWidgetId("seg_" + std::to_string(i));
            std::string disp(StripIdSuffix(options.at(static_cast<size_t>(i))));
            int sx = x + i * segW;
            int curW = (i == count - 1) ? std::max(segW, (x + totalW) - sx) : segW;
            bool isSelected = (currentIndex == i);

            bool touched = RegisterInteractive(sx, y, curW, h, disabled);
            if (touched && touchReleased && !touchIsDraggingScroll && currentIndex != i) {
                currentIndex = i;
                changed = true;
            }

            float pressT = Animate(id * 2, (touched && touchDown) ? 1.0f : 0.0f, 18.0f);
            float activeT = Animate(id * 2 + 1, isSelected ? 1.0f : 0.0f, 18.0f);

            Color activeBg = Color::Lerp(style.toggleActive, style.toggleHover, pressT);
            Color pressBg  = Color(style.frameHover.r, style.frameHover.g, style.frameHover.b, static_cast<uint8_t>(pressT * 180));
            Color segCol   = disabled ? style.disabledBg : Color::Lerp(pressBg, activeBg, activeT);
            Color selectedTxt = (currentTheme == Theme::LightGlass) ? Color(255, 255, 255, 255) : style.text;
            Color txtCol = disabled ? style.disabledText : (isSelected ? selectedTxt : Color::Lerp(style.textDim, style.text, pressT));

            QueueOrDraw([this, sx, y, curW, h, disabled, isSelected, activeT, pressT, segCol, txtCol, disp = std::move(disp)]() {
                if (activeT > 0.02f || pressT > 0.02f) {
                    int pad = S(3);
                    int rx = sx + pad, ry = y + pad;
                    int rw = std::max(0, curW - pad * 2), rh = std::max(0, h - pad * 2);
                    int rr = std::max(2, S(style.rounding) - 2);
                    if (!disabled && isSelected) {
                        DrawMeshRect(rx, ry, rw, rh, rr, segCol, style.buttonGradEnd, Color(0, 0, 0, 0));
                    } else {
                        DrawRoundRect(rx, ry, rw, rh, rr, segCol, segCol);
                    }
                }
                int pad = S(4);
                PushClip(sx + pad, y, std::max(0, curW - pad * 2), h);
                DrawTextInternal(sx + pad, y, std::max(0, curW - pad * 2), h, disp, txtCol, isSelected, ALIGN_CENTER);
                PopClip();
            });
        }

        AdvanceCursor(totalW, h);
        return changed;
    }

    bool SelectableRow(std::string_view titleUtf8, std::string_view subtitleUtf8 = "", bool selected = false, int customHeight = 46) {
        std::string tag = "row_";
        tag.append(titleUtf8);
        int id = MakeWidgetId(tag);
        std::string dispTitle(StripIdSuffix(titleUtf8));
        std::string dispSub(StripIdSuffix(subtitleUtf8));
        int w = GetAvailWidth();
        int h = S(customHeight);
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool touched = RegisterInteractive(x, y, w, h, disabled);
        bool clicked = touched && touchReleased && !touchIsDraggingScroll && !touchEndedAfterDrag;

        float pressT = Animate(id * 2, (touched && touchDown && !touchIsDraggingScroll) ? 1.0f : 0.0f, 18.0f);
        float selT   = Animate(id * 2 + 1, selected ? 1.0f : 0.0f, 18.0f);

        Color baseCol = Color::Lerp(style.panelBg, style.frameHover, pressT);
        Color selCol  = Color::Lerp(style.toggleActive, style.toggleHover, pressT);
        Color bgCol   = disabled ? style.disabledBg : Color::Lerp(baseCol, selCol, selT * 0.45f);
        Color bdrCol  = selected ? style.borderFocus : style.border;

        QueueOrDraw([this, x, y, w, h, bgCol, bdrCol, disabled, dispTitle = std::move(dispTitle), dispSub = std::move(dispSub)]() {
            DrawRoundRect(x, y, w, h, S(style.rounding), bgCol, bdrCol);
            int padX = S(12);
            int subW = dispSub.empty() ? 0 : (CalcTextWidth(dispSub, false) + S(12));
            int titleW = std::max(0, w - padX * 2 - subW);
            DrawTextInternal(x + padX, y, titleW, h, dispTitle, disabled ? style.disabledText : style.text, true, ALIGN_LEFT);
            if (subW > 0) {
                DrawTextInternal(x + w - padX - subW, y, subW, h, dispSub, style.textDim, false, ALIGN_RIGHT);
            }
        });

        AdvanceCursor(w, h);
        return clicked;
    }
	
	bool CollapsingHeader(std::string_view labelUtf8, bool defaultOpen = false) {
        std::string key = "hdr_";
        key.append(labelUtf8);
        int id = HashString(key);
        auto it = collapsingStateMap.find(id);
        if (it == collapsingStateMap.end()) {
            it = collapsingStateMap.emplace(id, defaultOpen).first;
        }
        bool& isOpen = it->second;

        std::string disp(StripIdSuffix(labelUtf8));
        int w = GetAvailWidth();
        int h = S(36);
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool touched = RegisterInteractive(x, y, w, h, disabled);
        if (touched && touchReleased && !touchIsDraggingScroll) {
            isOpen = !isOpen;
        }

        float pressT = Animate(id * 2, (touched && touchDown && !touchIsDraggingScroll) ? 1.0f : 0.0f, 18.0f);
        float openT  = Animate(id * 2 + 1, isOpen ? 1.0f : 0.0f, 18.0f);
        Color bgCol  = disabled ? style.disabledBg : Color::Lerp(style.panelBg, style.frameHover, std::max(pressT, openT * 0.35f));
        Color bdrCol = isOpen ? style.borderFocus : style.border;

        QueueOrDraw([this, x, y, w, h, bgCol, bdrCol, disabled, isOpen, disp = std::move(disp)]() {
            DrawRoundRect(x, y, w, h, S(style.rounding), bgCol, bdrCol);
            int arrowW = S(26);
            DrawComboArrowNVG(x + S(4), y, arrowW, h, isOpen, disabled ? style.disabledText : style.accent);
            DrawTextInternal(x + arrowW + S(4), y, std::max(0, w - arrowW - S(12)), h, disp,
                             disabled ? style.disabledText : style.text, true, ALIGN_LEFT);
        });

        AdvanceCursor(w, h);
        return isOpen;
    }

    bool Combo(std::string_view idStr, int& currentIndex, const std::vector<std::string>& items, int customWidth = -1) {
        std::string key = "cmb_";
        key.append(idStr);
        int id = HashString(key);
        int availW = GetAvailWidth();
        int w = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        int h = S(style.touchHeight);
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool isOpen = (openComboId == id);
        bool canInteract = !disabled && !modalBlocking && (openComboId == 0 || isOpen);

        if (canInteract && IsInsideActiveClip(x, y, w, h)) {
            interactiveRects.push_back({ x, y, x + w, y + h });
        }

        bool touched = canInteract && IsTouchInRect(x, y, w, h) && IsInsideActiveClip(x, y, w, h);
        if (touched && touchReleased && !touchIsDraggingScroll) {
            openComboId = isOpen ? 0 : id;
            isOpen = (openComboId == id);
            touchReleased = false;
        }

        float pressT = Animate(id * 2, ((touched && touchDown) || isOpen) ? 1.0f : 0.0f, 18.0f);
        Color bgCol = disabled ? style.disabledBg : Color::Lerp(style.frameBg, style.frameHover, pressT);
        Color borderCol = isOpen ? style.borderFocus : style.border;

        std::string preview = (!items.empty() && currentIndex >= 0 && currentIndex < static_cast<int>(items.size()))
                              ? std::string(StripIdSuffix(items.at(static_cast<size_t>(currentIndex))))
                              : "Select...";

        QueueOrDraw([this, x, y, w, h, bgCol, borderCol, isOpen, disabled, preview = std::move(preview)]() {
            DrawRoundRect(x, y, w, h, S(style.rounding), bgCol, borderCol);
            int arrowW = S(28);
            int textW = std::max(0, w - arrowW - S(10));
            PushClip(x + S(10), y, textW, h);
            DrawTextInternal(x + S(10), y, textW, h, preview,
                             disabled ? style.disabledText : style.text, false, ALIGN_LEFT);
            PopClip();
            DrawComboArrowNVG(x + w - arrowW, y, arrowW, h, isOpen,
                              disabled ? style.disabledText : style.textDim);
        });

        bool selectionChanged = false;
        if (isOpen && !items.empty()) {
            int itemH = S(36);
            int dropH = static_cast<int>(items.size()) * itemH + S(8);
            int dropY = y + h + S(4);
            int bottomSafe = std::max(S(6), safeAreaBottom);
            int topSafe = std::max(S(6), safeAreaTop);
            if (dropY + dropH > clientH - bottomSafe && y - dropH - S(4) >= topSafe) {
                dropY = y - dropH - S(4);
            }

            interactiveRects.push_back({ x, dropY, x + w, dropY + dropH });

            int touchedOption = -1;
            for (int i = 0; i < static_cast<int>(items.size()); ++i) {
                int optY = dropY + S(4) + i * itemH;
                if (IsTouchInRect(x + S(4), optY, w - S(8), itemH)) {
                    touchedOption = i;
                    if (touchReleased && !touchIsDraggingScroll) {
                        if (currentIndex != i) {
                            currentIndex = i;
                            selectionChanged = true;
                        }
                        openComboId = 0;
                        touchReleased = false;
                    }
                }
            }

            if (touchReleased && !touchIsDraggingScroll && !IsTouchInRect(x, dropY, w, dropH) && !touched) {
                openComboId = 0;
            }

            std::vector<std::string> itemsCopy = items;
            int selectedIdx = currentIndex;
            comboOverlayDraws.push_back([this, x, dropY, w, dropH, itemH, touchedOption, selectedIdx, itemsCopy = std::move(itemsCopy)]() {
                DrawRoundRect(x + S(2), dropY + S(4), w, dropH, S(style.rounding), Color(10, 10, 14, 210), Color(10, 10, 14, 210));
                DrawRoundRect(x, dropY, w, dropH, S(style.rounding), style.popupBg, style.borderFocus);
                for (int i = 0; i < static_cast<int>(itemsCopy.size()); ++i) {
                    int optY = dropY + S(4) + i * itemH;
                    if (i == touchedOption && touchDown) {
                        DrawRoundRect(x + S(4), optY, w - S(8), itemH, S(6), style.buttonHover, style.buttonHover);
                    } else if (i == selectedIdx) {
                        DrawRoundRect(x + S(4), optY, w - S(8), itemH, S(6), style.frameHover, style.frameHover);
                    }
                    std::string optLabel(StripIdSuffix(itemsCopy.at(static_cast<size_t>(i))));
                    DrawTextInternal(x + S(12), optY, std::max(0, w - S(24)), itemH, optLabel, style.text, i == selectedIdx, ALIGN_LEFT);
                }
            });
        }

        AdvanceCursor(w, h);
        return selectionChanged;
    }

    bool SliderFloat(float& value, float minVal, float maxVal, int customWidth = -1, int customHeight = 28,
                     std::string_view overlayUtf8 = "", bool* outIsDragging = nullptr) {
        int id = MakeWidgetId("sldf");
        int availW = GetAvailWidth();
        int w = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        int h = S(customHeight);
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool touched = RegisterInteractive(x, y, w, h, disabled);
        if (touched && touchClicked) {
            activeDragId = id;
            activeScrollChildId = 0;
            touchIsDraggingScroll = false;
        }
        if (!touchDown && activeDragId == id) {
            activeDragId = 0;
        }

        bool dragging = (activeDragId == id);
        if (outIsDragging) *outIsDragging = dragging;

        bool changed = false;
        if (dragging && w > 0 && maxVal > minVal) {
            float t = std::clamp(static_cast<float>(touchPos.x - x) / static_cast<float>(w), 0.0f, 1.0f);
            float newVal = minVal + t * (maxVal - minVal);
            if (std::abs(newVal - value) > 0.0001f) {
                value = newVal;
                changed = true;
            }
        }

        float norm = (maxVal > minVal) ? std::clamp((value - minVal) / (maxVal - minVal), 0.0f, 1.0f) : 0.0f;
        float dragT = Animate(id * 2, dragging ? 1.0f : 0.0f, 18.0f);

        Color trackCol = disabled ? style.disabledBg : Color::Lerp(style.frameBg, style.frameHover, dragT);
        Color fillCol  = disabled ? style.disabledText : style.sliderGrab;
        Color knobCol  = disabled ? style.disabledText : Color::Lerp(fillCol, style.text, 0.55f);
        Color overlayCol = (currentTheme == Theme::LightGlass && norm > 0.45f)
                         ? Color(248, 250, 253, 255)
                         : style.text;
        std::string overlayCopy(overlayUtf8);

        QueueOrDraw([this, x, y, w, h, norm, trackCol, fillCol, knobCol, overlayCol, overlayCopy = std::move(overlayCopy)]() {
            int trackH = std::max(S(16), h);
            int trackY = y + (h - trackH) / 2;
            int radius = trackH / 2;
            DrawRoundRect(x, trackY, w, trackH, radius, trackCol, style.border);

            int pad = S(3);
            int grabSz = std::max(S(10), trackH - pad * 2);
            int rawFillW = static_cast<int>(std::round(w * norm));
            int grabX = std::clamp(x + rawFillW - grabSz / 2, x + pad, x + std::max(pad, w - grabSz - pad));
            int grabY = trackY + (trackH - grabSz) / 2;

            int fillW = (norm <= 0.001f) ? 0 : std::min(w, (grabX - x) + grabSz + pad);
            if (fillW > 0) {
                DrawRoundRect(x, trackY, fillW, trackH, radius, fillCol, fillCol);
            }

            DrawRoundRect(grabX, grabY, grabSz, grabSz, grabSz / 2, knobCol, fillCol);

            if (!overlayCopy.empty()) {
                DrawTextInternal(x, y, w, h, overlayCopy, overlayCol, true, ALIGN_CENTER);
            }
        });

        AdvanceCursor(w, h);
        return changed;
    }

    bool SliderInt(int& value, int minVal, int maxVal, int customWidth = -1, int customHeight = 26,
                   std::string_view suffixUtf8 = "") {
        float fVal = static_cast<float>(value);
        std::string overlay = std::to_string(value);
        overlay.append(suffixUtf8);
        bool changed = SliderFloat(fVal, static_cast<float>(minVal), static_cast<float>(maxVal),
                                   customWidth, customHeight, overlay, nullptr);
        int rounded = static_cast<int>(std::round(fVal));
        if (rounded != value) {
            value = std::clamp(rounded, minVal, maxVal);
            return true;
        }
        return changed;
    }

    Context& ProgressBar(float fraction, int customWidth = -1, int customHeight = 18,
                         Color fillCol = Color(0, 0, 0, 0), std::string_view overlayUtf8 = "") {
        fraction = std::clamp(fraction, 0.0f, 1.0f);
        int availW = GetAvailWidth();
        int w = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        int h = S(customHeight);
        int x = cursorX, y = cursorY;
        Color barCol = (fillCol.a > 0) ? fillCol : style.button;
        Color overlayCol = (currentTheme == Theme::LightGlass && fraction > 0.45f)
                         ? Color(248, 250, 253, 255)
                         : style.text;
        std::string overlayCopy(overlayUtf8);

        QueueOrDraw([this, x, y, w, h, fraction, barCol, overlayCol, overlayCopy = std::move(overlayCopy)]() {
            DrawRoundRect(x, y, w, h, S(4), style.frameBg, style.border);
            int fillW = static_cast<int>(std::round((w - 2) * fraction));
            if (fillW > 0) {
                DrawRoundRect(x + 1, y + 1, fillW, h - 2, S(4), barCol, barCol);
            }
            if (!overlayCopy.empty()) {
                DrawTextInternal(x, y, w, h, overlayCopy, overlayCol, true, ALIGN_CENTER);
            }
        });

        AdvanceCursor(w, h);
        return *this;
    }

    Context& Spinner(int diameter = 24, Color color = Color(0, 0, 0, 0)) {
        hasActiveAnimations = true;
        int sz = S(diameter);
        int x = cursorX, y = cursorY;
        Color col = (color.a > 0) ? color : style.accent;
        float angle = (NowMs() % 1000) * 0.0062831853f;

        QueueOrDraw([=]() {
            float cx = x + sz * 0.5f;
            float cy = y + sz * 0.5f;
            float r = sz * 0.38f;
            const int dots = 8;
            for (int i = 0; i < dots; ++i) {
                float a = angle - i * 0.65f;
                float alphaRatio = 1.0f - (static_cast<float>(i) / static_cast<float>(dots));
                Color dotCol(col.r, col.g, col.b, static_cast<uint8_t>(col.a * alphaRatio));
                int dotR = std::max(2, sz / 9);
                int dx = static_cast<int>(std::round(cx + std::cos(a) * r)) - dotR;
                int dy = static_cast<int>(std::round(cy + std::sin(a) * r)) - dotR;
                DrawRoundRect(dx, dy, dotR * 2, dotR * 2, dotR, dotCol, dotCol);
            }
        });

        AdvanceCursor(sz, sz);
        return *this;
    }

    void Toast(std::string_view textUtf8, Color accentColor = Color(0, 0, 0, 0), uint64_t durationMs = 2500) {
        if (textUtf8.empty()) return;
        toastText = std::string(textUtf8);
        toastColor = (accentColor.a > 0) ? accentColor : style.accent;
        toastStartTime = NowMs();
        toastDurationMs = durationMs;
        hasActiveAnimations = true;
        RequestRedraw(true);
    }

    [[nodiscard]] bool IsLastItemTouched() const noexcept {
        return !modalBlocking && openComboId == 0 &&
               IsTouchInRect(lastItemLeft, lastItemTop, lastItemRight - lastItemLeft, lastItemBottom - lastItemTop);
    }

    [[nodiscard]] float GetLastItemTouchRatioX() const noexcept {
        int w = lastItemRight - lastItemLeft;
        if (w <= 0) return 0.0f;
        return std::clamp(static_cast<float>(touchPos.x - lastItemLeft) / static_cast<float>(w), 0.0f, 1.0f);
    }

    Context& SetTooltip(std::string_view textUtf8) {
        if (textUtf8.empty() || !touchDown || touchIsDraggingScroll || !IsLastItemTouched()) return *this;
        uint64_t heldMs = NowMs() - touchDownTimeMs;
        if (heldMs >= 450) {
            pendingTooltipText = std::string(textUtf8);
            pendingTooltipPos = { touchPos.x - S(40), touchPos.y - S(44) };
        } else {
            hasActiveAnimations = true;
        }
        return *this;
    }

    Context& Tooltip(std::string_view textUtf8) {
        return SetTooltip(textUtf8);
    }

    // --- POPUP MODAL ---

    void OpenPopup(std::string_view id) {
        activePopupId = std::string(id);
        openComboId = 0;
        focusedInputId = 0;
        if (onShowKeyboard) onShowKeyboard(false);
        RequestRedraw(true);
    }

    void CloseCurrentPopup() {
        activePopupId.clear();
        focusedInputId = 0;
        if (onShowKeyboard) onShowKeyboard(false);
        RequestRedraw(true);
    }

    bool BeginPopupModal(std::string_view id, int customW = 340, int customH = 160) {
        if (activePopupId != id) return false;

        savedModalState = { regionLeft, regionRight, cursorX, cursorY, modalBlocking };

        int modalW = std::min(clientW - S(28), S(customW));
        int modalH = std::min(clientH - S(28), S(customH));
        int mx = (clientW - modalW) / 2;
        int my = (clientH - modalH) / 2;

        interactiveRects.clear();
        modalBlocking = false;
        inModalRender = true;

        modalDraws.clear();
        modalDraws.push_back([=]() {
            DrawDimOverlay(style.modalDimBg);
            DrawRoundRect(mx + S(3), my + S(4), modalW, modalH, S(style.rounding), Color(10, 10, 14, 220), Color(10, 10, 14, 220));
            DrawRoundRect(mx, my, modalW, modalH, S(style.rounding), style.popupBg, style.checkMark);
        });

        regionLeft = mx + S(16);
        regionRight = mx + modalW - S(16);
        cursorX = regionLeft;
        cursorY = my + S(16);
        return true;
    }

    void EndPopupModal() {
        if (!inModalRender) return;
        inModalRender = false;
        regionLeft = savedModalState.regionLeft;
        regionRight = savedModalState.regionRight;
        cursorX = savedModalState.cursorX;
        cursorY = savedModalState.cursorY;
        modalBlocking = savedModalState.modalBlocking;
    }
	
	bool BeginSideMenu(std::string_view id, bool& isOpen, int customW = 285) {
        std::string key = "drawer_";
        key.append(id);
        int animId = HashString(key);
        float slideT = Animate(animId, isOpen ? 1.0f : 0.0f, 18.0f);
        if (slideT > 0.01f && slideT < 0.99f) {
            sideMenuSliding = true;
        }
        if (!isOpen && slideT <= 0.01f) {
            return false;
        }

        savedModalState = { regionLeft, regionRight, cursorX, cursorY, modalBlocking };

        int drawerW = std::min(clientW - S(42), S(customW));
        int offsetX = static_cast<int>(std::round((1.0f - slideT) * drawerW));
        int dx = clientW - drawerW + offsetX;
        int topY = std::max(0, safeAreaTop);
        int botY = clientH - std::max(0, safeAreaBottom);
        int drawerH = std::max(S(120), botY - topY);

        sideMenuBlocking = isOpen;
        if (isOpen && slideT > 0.25f && touchReleased &&
            !touchIsDraggingScroll && !touchEndedAfterDrag &&
            touchStartPos.x >= 0 && touchStartPos.x < dx &&
            touchPos.x >= 0 && touchPos.x < dx) {
            isOpen = false;
            openComboId = 0;
            focusedInputId = 0;
            touchReleased = false;
            touchEndedAfterDrag = false;
            if (onShowKeyboard) onShowKeyboard(false);
        }

        interactiveRects.clear();
        modalBlocking = false;
        inModalRender = true;
        inSideMenuRender = true;

        Color dimCol(style.modalDimBg.r, style.modalDimBg.g, style.modalDimBg.b,
                     static_cast<uint8_t>(style.modalDimBg.a * slideT));

        modalDraws.clear();
        modalDraws.push_back([=]() {
            DrawDimOverlay(dimCol);
            DrawRoundRect(dx - S(3), topY, drawerW + S(3), drawerH, 0, Color(8, 6, 8, 190), Color(8, 6, 8, 190));
            DrawRoundRect(dx, topY, drawerW, drawerH, 0, style.popupBg, style.border);
            DrawLine(dx, topY + 1, dx + drawerW, topY + 1, style.borderFocus);
        });

        regionLeft = dx + S(14);
        regionRight = dx + drawerW - S(14);
        cursorX = regionLeft;
        cursorY = topY + S(14);
        return true;
    }

    void EndSideMenu() {
        if (!inSideMenuRender) return;
        inSideMenuRender = false;
        EndPopupModal();
    }

private:
    enum TextAlignFlags {
        ALIGN_LEFT   = 0,
        ALIGN_CENTER = 1,
        ALIGN_RIGHT  = 2
    };

    int fontRegularId = -1;
    int fontBoldId = -1;
    static constexpr int kAtlasSize = 2048;
    static constexpr int kCellSize = 40;
    static constexpr int kAtlasCols = kAtlasSize / kCellSize;
    static constexpr int kMaxAtlasGlyphs = kAtlasCols * kAtlasCols;

    struct AtlasGlyph {
        int slot = 0;
        std::list<uint32_t>::iterator lruIt;
    };

    GLuint glyphAtlasTex = 0;
    int glyphAtlasNvgImg = -1;
    std::unordered_map<uint32_t, AtlasGlyph> glyphAtlasMap;
    std::list<uint32_t> glyphLruOrder;
    std::vector<uint8_t> glyphScratchRgba;

    void ReleaseGlyphAtlas() {
        if (vg && glyphAtlasNvgImg >= 0) nvgDeleteImage(vg, glyphAtlasNvgImg);
        glyphAtlasNvgImg = -1;
        if (glyphAtlasTex != 0) {
            glDeleteTextures(1, &glyphAtlasTex);
            glyphAtlasTex = 0;
        }
        glyphAtlasMap.clear();
        glyphLruOrder.clear();
        glyphScratchRgba.clear();
    }

    bool EnsureGlyphAtlasCreated() {
        if (glyphAtlasTex != 0 && glyphAtlasNvgImg >= 0) return true;
        if (!vg) return false;
        glGenTextures(1, &glyphAtlasTex);
        if (glyphAtlasTex == 0) return false;

        glBindTexture(GL_TEXTURE_2D, glyphAtlasTex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kAtlasSize, kAtlasSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glBindTexture(GL_TEXTURE_2D, 0);

        glyphAtlasNvgImg = nvglCreateImageFromHandleGLES3(
            vg, glyphAtlasTex, kAtlasSize, kAtlasSize,
            NVG_IMAGE_NODELETE | NVG_IMAGE_PREMULTIPLIED
        );
        return (glyphAtlasNvgImg >= 0);
    }

    static uint32_t DecodeUtf8Step(std::string_view s, size_t& i) noexcept {
        auto byteAt = [&](size_t pos) noexcept -> uint32_t {
            return static_cast<uint32_t>(static_cast<unsigned char>(s.at(pos)));
        };
        uint32_t c0 = byteAt(i);
        if (c0 < 0x80u) { ++i; return c0; }
        if ((c0 & 0xE0u) == 0xC0u && i + 1 < s.size()) {
            uint32_t cp = ((c0 & 0x1Fu) << 6) | (byteAt(i + 1) & 0x3Fu);
            i += 2; return cp;
        }
        if ((c0 & 0xF0u) == 0xE0u && i + 2 < s.size()) {
            uint32_t cp = ((c0 & 0x0Fu) << 12) | ((byteAt(i + 1) & 0x3Fu) << 6) | (byteAt(i + 2) & 0x3Fu);
            i += 3; return cp;
        }
        if ((c0 & 0xF8u) == 0xF0u && i + 3 < s.size()) {
            uint32_t cp = ((c0 & 0x07u) << 18) | ((byteAt(i + 1) & 0x3Fu) << 12) |
                          ((byteAt(i + 2) & 0x3Fu) << 6) | (byteAt(i + 3) & 0x3Fu);
            i += 4; return cp;
        }
        ++i;
        return 0xFFFDu;
    }

    static constexpr bool IsSkippedModifier(uint32_t cp) noexcept {
        return cp == 0xFE0Fu || cp == 0x200Du || (cp >= 0x1F3FBu && cp <= 0x1F3FFu);
    }

    static constexpr bool IsAtlasGlyphCodepoint(uint32_t cp) noexcept {
        return (cp >= 0x3000u && cp <= 0x30FFu) || (cp >= 0x3400u && cp <= 0x9FFFu) ||
               (cp >= 0xAC00u && cp <= 0xD7AFu) || (cp >= 0xFF00u && cp <= 0xFFEFu) ||
               (cp >= 0x1F000u && cp <= 0x1FAFFu) || (cp >= 0x2600u && cp <= 0x27BFu);
    }

    static bool HasAtlasOrModifier(std::string_view s) noexcept {
        size_t i = 0;
        while (i < s.size()) {
            uint32_t cp = DecodeUtf8Step(s, i);
            if (IsSkippedModifier(cp) || IsAtlasGlyphCodepoint(cp)) return true;
        }
        return false;
    }
    int GetOrUploadAtlasSlot(uint32_t cp) {
        if (auto it = glyphAtlasMap.find(cp); it != glyphAtlasMap.end()) {
            glyphLruOrder.splice(glyphLruOrder.begin(), glyphLruOrder, it->second.lruIt);
            return it->second.slot;
        }
        if (!onRasterizeGlyph || !EnsureGlyphAtlasCreated()) return -1;

        glyphScratchRgba.clear();
        if (!onRasterizeGlyph(cp, kCellSize, glyphScratchRgba) ||
            glyphScratchRgba.size() < static_cast<size_t>(kCellSize * kCellSize * 4)) {
            return -1;
        }

        int slot = static_cast<int>(glyphAtlasMap.size());
        if (slot >= kMaxAtlasGlyphs) {
            uint32_t victim = glyphLruOrder.back();
            glyphLruOrder.pop_back();
            auto vit = glyphAtlasMap.find(victim);
            slot = vit->second.slot;
            glyphAtlasMap.erase(vit);
        }

        glBindTexture(GL_TEXTURE_2D, glyphAtlasTex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glTexSubImage2D(GL_TEXTURE_2D, 0, (slot % kAtlasCols) * kCellSize, (slot / kAtlasCols) * kCellSize,
                        kCellSize, kCellSize, GL_RGBA, GL_UNSIGNED_BYTE, glyphScratchRgba.data());
        glBindTexture(GL_TEXTURE_2D, 0);

        glyphLruOrder.push_front(cp);
        glyphAtlasMap.emplace(cp, AtlasGlyph{ slot, glyphLruOrder.begin() });
        return slot;
    }

    float MeasureMixedRun(std::string_view s, float pxSize) {
        float x = 0.0f;
        size_t i = 0;
        size_t runStart = 0;
        auto flushRun = [&](size_t end) {
            if (end > runStart) {
                x += nvgTextBounds(vg, 0.0f, 0.0f, s.data() + runStart, s.data() + end, nullptr);
            }
        };
        while (i < s.size()) {
            size_t cur = i;
            uint32_t cp = DecodeUtf8Step(s, i);
            if (IsSkippedModifier(cp) || IsAtlasGlyphCodepoint(cp)) {
                flushRun(cur);
                if (IsAtlasGlyphCodepoint(cp)) x += pxSize;
                runStart = i;
            }
        }
        flushRun(s.size());
        return x;
    }

    void DrawMixedRun(float startX, float midY, std::string_view s, Color col, float pxSize) {
        float x = startX;
        size_t i = 0;
        size_t runStart = 0;
        auto flushRun = [&](size_t end) {
            if (end > runStart) {
                nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
                nvgFillColor(vg, col.ToNVG());
                x = nvgText(vg, x, midY, s.data() + runStart, s.data() + end);
            }
        };
        while (i < s.size()) {
            size_t cur = i;
            uint32_t cp = DecodeUtf8Step(s, i);
            if (IsSkippedModifier(cp) || IsAtlasGlyphCodepoint(cp)) {
                flushRun(cur);
                if (IsAtlasGlyphCodepoint(cp)) {
                    int slot = GetOrUploadAtlasSlot(cp);
                    if (slot >= 0 && glyphAtlasNvgImg >= 0) {
                        float u = static_cast<float>((slot % kAtlasCols) * kCellSize);
                        float v = static_cast<float>((slot / kAtlasCols) * kCellSize);
                        float scale = pxSize / static_cast<float>(kCellSize);
                        float drawY = midY - pxSize * 0.5f;
                        NVGpaint imgPaint = nvgImagePattern(
                            vg, x - u * scale, drawY - v * scale,
                            static_cast<float>(kAtlasSize) * scale,
                            static_cast<float>(kAtlasSize) * scale,
                            0.0f, glyphAtlasNvgImg, 1.0f,
                            static_cast<float>(col.a) / 255.0f
                        );
                        nvgBeginPath(vg);
                        nvgRect(vg, x, drawY, pxSize, pxSize);
                        nvgFillPaint(vg, imgPaint);
                        nvgFill(vg);
                    }
                    x += pxSize;
                }
                runStart = i;
            }
        }
        flushRun(s.size());
    }

    std::unordered_map<std::string, int> textWidthCacheRegular;
    std::unordered_map<std::string, int> textWidthCacheBold;

    struct WrapCacheKey {
        std::string text;
        int maxLogicalW;
        bool bold;
        bool operator==(const WrapCacheKey& o) const noexcept {
            return maxLogicalW == o.maxLogicalW && bold == o.bold && text == o.text;
        }
    };
    struct WrapCacheKeyHash {
        size_t operator()(const WrapCacheKey& k) const noexcept {
            size_t h = std::hash<std::string>{}(k.text);
            h ^= (static_cast<size_t>(k.maxLogicalW) << 8) ^ static_cast<size_t>(k.bold);
            return h;
        }
    };
    std::unordered_map<WrapCacheKey, std::vector<std::string>, WrapCacheKeyHash> wrapTextCache;

    int clientW = 0, clientH = 0;
    PointI touchPos = { -1, -1 };
    PointI touchStartPos = { -1, -1 };
    PointI lastTouchDragPos = { -1, -1 };
    bool touchDown = false;
    bool touchClicked = false;
    bool touchReleased = false;
    bool touchIsDraggingScroll = false;
    bool touchEndedAfterDrag = false;
    uint64_t touchDownTimeMs = 0;

    std::vector<RectI> interactiveRects;

    int widgetCounter = 0;
    int activeDragId = 0;
    int activeScrollChildId = 0;
    std::unordered_map<int, float> animValues;
    bool hasActiveAnimations = false;
    bool hasBackdropAnimation = false;
    uint64_t lastFrameTimeMs = 0;
    uint64_t lastRedrawRequestMs = 0;
    uint64_t lastBackdropTickMs = 0;
    uint64_t backdropStartMs = 0;
    float cachedBackdropT = 0.0f;
    float deltaTime = 0.016f;

    int cursorX = 0, cursorY = 0;
    int topStart = 0;
    int regionLeft = 0, regionRight = 0;
    int lastItemTop = 0, lastItemBottom = 0, lastItemLeft = 0, lastItemRight = 0;
    bool alignTextToFrame = false;

    int colCount = 1, colIndex = 0;
    int savedRegionLeft = 0, savedRegionRight = 0;
    int colStartY = 0, colMaxY = 0;

    std::vector<bool> disabledStack;
    std::vector<uint32_t> idStack;

    struct PanelState {
        int startY = 0, left = 0, right = 0;
        int savedRegionLeft = 0, savedRegionRight = 0;
        std::string title;
        Color titleColor;
        std::vector<std::function<void()>> deferredDraws;
        std::vector<std::string> titleLines;
    };
    std::vector<PanelState> panelStack;

    struct ChildState {
        int id;
        int x, y, w, h;
        bool border;
        int savedRegionLeft, savedRegionRight;
        int savedCursorX, savedCursorY;
        int startContentY;
    };
    std::vector<ChildState> childStack;
    std::unordered_map<int, float> childScrollMap;
    std::unordered_map<int, float> childMaxScrollMap;
    std::vector<RectI> clipStack;

    int focusedInputId = 0;
    bool inputRenderedThisFrame = false;
    float windowScrollY = 0.0f;
    float lastMaxWinScroll = 0.0f;
    uint64_t cursorBlinkStart = 0;
    std::vector<std::string> pendingTextCommits;
    int pendingBackspaceCount = 0;
    bool pendingEnterPressed = false;

    int openComboId = 0;
    std::vector<std::function<void()>> comboOverlayDraws;

    struct ModalSavedState {
        int regionLeft, regionRight, cursorX, cursorY;
        bool modalBlocking;
    } savedModalState{};

    std::string activePopupId;
    bool modalBlocking = false;
    bool inModalRender = false;
	bool inSideMenuRender = false;
    bool sideMenuBlocking = false;
    bool sideMenuSliding = false;
    float currentFontScale = 1.0f;
    float scrollVelocityY = 0.0f;
    int inertiaChildId = 0;
    std::unordered_map<int, bool> collapsingStateMap;
    std::vector<std::function<void()>> modalDraws;

    std::string pendingTooltipText;
    PointI pendingTooltipPos = { 0, 0 };

    std::string toastText;
    Color toastColor;
    uint64_t toastStartTime = 0;
    uint64_t toastDurationMs = 2500;

    [[nodiscard]] static uint64_t NowMs() noexcept {
        using namespace std::chrono;
        return static_cast<uint64_t>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
    }

    [[nodiscard]] int S(int v) const noexcept { return static_cast<int>(std::round(v * dpiScale)); }
    [[nodiscard]] bool IsDisabled() const noexcept { return !disabledStack.empty() && disabledStack.back(); }

    [[nodiscard]] Color EnsureContrast(Color col) const noexcept {
        if (currentTheme != Theme::LightGlass) return col;
        float luma = 0.299f * col.r + 0.587f * col.g + 0.114f * col.b;
        if (luma > 135.0f) {
            return Color::Lerp(col, Color(15, 20, 30, col.a), 0.48f);
        }
        return col;
    }

    [[nodiscard]] static constexpr std::string_view StripIdSuffix(std::string_view label) noexcept {
        size_t pos = label.find("##");
        return (pos == std::string_view::npos) ? label : label.substr(0, pos);
    }

    const std::vector<std::string>& WrapTextCached(std::string_view disp, int availLogicalW, bool bold) {
        availLogicalW = std::max(24, availLogicalW);
        WrapCacheKey key{ std::string(disp), availLogicalW, bold };
        auto it = wrapTextCache.find(key);
        if (it != wrapTextCache.end()) return it->second;
        if (wrapTextCache.size() > 256) wrapTextCache.clear();

        std::vector<std::string> outLines;
        if (disp.empty()) {
            outLines.emplace_back("");
            return wrapTextCache.emplace(std::move(key), std::move(outLines)).first->second;
        }

        size_t pos = 0;
        while (pos <= disp.size()) {
            size_t nextNl = disp.find('\n', pos);
            std::string_view paragraph = (nextNl == std::string_view::npos) ? disp.substr(pos) : disp.substr(pos, nextNl - pos);
            if (!paragraph.empty() && paragraph.back() == '\r') paragraph.remove_suffix(1);

            if (paragraph.empty()) {
                outLines.emplace_back("");
            } else {
                std::string currentLine;
                size_t wStart = 0;
                while (wStart < paragraph.size()) {
                    size_t wEnd = paragraph.find_first_of(" /\\", wStart);
                    std::string_view token = (wEnd == std::string_view::npos)
                        ? paragraph.substr(wStart)
                        : paragraph.substr(wStart, wEnd - wStart + 1);

                    std::string candidate = currentLine;
                    candidate.append(token);
                    if (!currentLine.empty() && GetTextWidth(candidate, bold) > availLogicalW) {
                        while (!currentLine.empty() && currentLine.back() == ' ') currentLine.pop_back();
                        outLines.push_back(std::move(currentLine));
                        currentLine = std::string(token);
                        while (!currentLine.empty() && currentLine.front() == ' ') currentLine.erase(0, 1);
                    } else {
                        currentLine = std::move(candidate);
                    }

                    while (GetTextWidth(currentLine, bold) > availLogicalW && currentLine.size() > 1) {
                        size_t cut = currentLine.size() - 1;
                        while (cut > 1 && (static_cast<unsigned char>(currentLine.at(cut)) & 0xC0) == 0x80) {
                            --cut;
                        }
                        while (cut > 1 && GetTextWidth(std::string_view(currentLine).substr(0, cut), bold) > availLogicalW) {
                            --cut;
                            while (cut > 1 && (static_cast<unsigned char>(currentLine.at(cut)) & 0xC0) == 0x80) {
                                --cut;
                            }
                        }
                        if (cut == 0) cut = 1;
                        outLines.push_back(currentLine.substr(0, cut));
                        currentLine.erase(0, cut);
                    }

                    if (wEnd == std::string_view::npos) break;
                    wStart = wEnd + 1;
                }
                if (!currentLine.empty()) {
                    while (!currentLine.empty() && currentLine.back() == ' ') currentLine.pop_back();
                    outLines.push_back(std::move(currentLine));
                }
            }

            if (nextNl == std::string_view::npos) break;
            pos = nextNl + 1;
        }

        return wrapTextCache.emplace(std::move(key), std::move(outLines)).first->second;
    }

    [[nodiscard]] int HashString(std::string_view str) const noexcept {
        uint32_t h = idStack.empty() ? 2166136261u : idStack.back();
        for (unsigned char c : str) {
            h ^= c;
            h *= 16777619u;
        }
        int res = static_cast<int>(h & 0x7FFFFFFF);
        return (res == 0) ? 1 : res;
    }

    int MakeWidgetId(std::string_view tag) {
        int idx = ++widgetCounter;
        if (!idStack.empty()) {
            std::string combined(tag);
            combined.append("_");
            combined.append(std::to_string(idx));
            return HashString(combined);
        }
        return idx;
    }

    [[nodiscard]] static constexpr size_t CountUtf8Chars(std::string_view s) noexcept {
        size_t count = 0;
        for (unsigned char c : s) {
            if ((c & 0xC0) != 0x80) count++;
        }
        return count;
    }

    static void PopLastUtf8Char(std::string& s) noexcept {
        while (!s.empty()) {
            unsigned char c = static_cast<unsigned char>(s.back());
            s.pop_back();
            if ((c & 0xC0) != 0x80) break;
        }
    }

    float Animate(int id, float target, float speed = 16.0f) {
        auto it = animValues.find(id);
        float current = (it != animValues.end()) ? it->second : 0.0f;
        float diff = target - current;
        if (std::abs(diff) < 0.005f) {
            current = target;
            if (target == 0.0f && it != animValues.end()) {
                animValues.erase(it);
                return 0.0f;
            }
        } else {
            current += diff * std::min(1.0f, deltaTime * speed);
            hasActiveAnimations = true;
        }
        animValues.insert_or_assign(id, current);
        return current;
    }

    [[nodiscard]] bool IsTouchInRect(int x, int y, int w, int h) const noexcept {
        return (touchPos.x >= x && touchPos.x <= x + w && touchPos.y >= y && touchPos.y <= y + h);
    }

    [[nodiscard]] bool IsInsideActiveClip(int x, int y, int w, int h) const noexcept {
        if (clipStack.empty()) return true;
        const RectI& c = clipStack.back();
        return (x + w > c.left && x < c.right && y + h > c.top && y < c.bottom);
    }

    bool RegisterInteractive(int x, int y, int w, int h, bool disabled) {
        if (disabled || modalBlocking || openComboId != 0 || !IsInsideActiveClip(x, y, w, h)) {
            return false;
        }
        interactiveRects.push_back({ x, y, x + w, y + h });
        return IsTouchInRect(x, y, w, h);
    }

    void AdvanceCursor(int itemW, int itemH) noexcept {
        lastItemLeft = cursorX;
        lastItemTop = cursorY;
        lastItemRight = cursorX + itemW;
        lastItemBottom = cursorY + itemH;
        cursorX = regionLeft;
        cursorY += itemH + S(style.itemSpacingY);
        if (colCount > 1) colMaxY = std::max(colMaxY, cursorY);
    }

    void UpdateColumnBounds() noexcept {
        int totalW = savedRegionRight - savedRegionLeft;
        int colW = totalW / colCount;
        regionLeft = savedRegionLeft + colIndex * colW;
        regionRight = regionLeft + colW - S(6);
        cursorX = regionLeft;
    }

    template<typename Fn>
    void QueueOrDraw(Fn&& fn) {
        if (inModalRender) modalDraws.emplace_back(std::forward<Fn>(fn));
        else if (!panelStack.empty()) panelStack.back().deferredDraws.emplace_back(std::forward<Fn>(fn));
        else fn();
    }

    void BeginFrameState() {
        interactiveRects.clear();
        modalDraws.clear();
        comboOverlayDraws.clear();
        pendingTooltipText.clear();
        clipStack.clear();
        childStack.clear();
        panelStack.clear();
        idStack.clear();
        inputRenderedThisFrame = false;

        uint64_t now = NowMs();
        uint64_t elapsedMs = (lastFrameTimeMs == 0) ? 16ULL : (now - lastFrameTimeMs);
        deltaTime = (elapsedMs > 100ULL) ? 0.016f : std::min(0.06f, elapsedMs / 1000.0f);
        lastFrameTimeMs = now;
        widgetCounter = 0;
        hasActiveAnimations = false;
        hasBackdropAnimation = false;

        int pad = S(style.windowPadding);
        topStart = pad;
        if (!style.enableWindowScroll || lastMaxWinScroll <= 0.0f) {
            windowScrollY = 0.0f;
        } else {
            windowScrollY = std::clamp(windowScrollY, 0.0f, lastMaxWinScroll);
        }

        regionLeft = pad;
        regionRight = clientW - pad;
        cursorX = regionLeft;
        cursorY = topStart - static_cast<int>(std::round(windowScrollY));
        colCount = 1;
        disabledStack.clear();

        modalBlocking = !activePopupId.empty() || sideMenuBlocking;
        sideMenuBlocking = false;
		sideMenuSliding = false;
        inModalRender = false;
        inSideMenuRender = false;
        if (animValues.size() > 256) animValues.clear();

        if (!touchDown && std::abs(scrollVelocityY) > 12.0f) {
            float step = scrollVelocityY * deltaTime;
            scrollVelocityY *= std::pow(0.04f, deltaTime);
            hasActiveAnimations = true;
            if (inertiaChildId != 0) {
                float maxS = childMaxScrollMap.try_emplace(inertiaChildId, 0.0f).first->second;
                float& s = childScrollMap.try_emplace(inertiaChildId, 0.0f).first->second;
                s = std::clamp(s + step, 0.0f, std::max(0.0f, maxS));
            } else if (style.enableWindowScroll && lastMaxWinScroll > 0.0f) {
                windowScrollY = std::clamp(windowScrollY + step, 0.0f, lastMaxWinScroll);
            }
        } else if (!touchDown) {
            scrollVelocityY = 0.0f;
        }
    }

    void EndFrameState() {
        while (!childStack.empty()) EndChild();
        while (!panelStack.empty()) EndPanel();
        while (!clipStack.empty()) PopClip();

        int bottomSafe = S(style.windowPadding);
        int trailingSpace = (cursorY > topStart) ? S(style.itemSpacingY) : 0;
        int contentBottom = cursorY - trailingSpace + static_cast<int>(std::round(windowScrollY)) + bottomSafe;
        int maxWinScroll = std::max(0, contentBottom - clientH);
        lastMaxWinScroll = static_cast<float>(maxWinScroll);
        windowScrollY = std::clamp(windowScrollY, 0.0f, lastMaxWinScroll);

        if (focusedInputId != 0 && !inputRenderedThisFrame) {
            focusedInputId = 0;
            if (onShowKeyboard) onShowKeyboard(false);
        }

        if (!modalDraws.empty()) {
            for (auto& fn : modalDraws) fn();
            modalDraws.clear();
        }
        if (!comboOverlayDraws.empty()) {
            for (auto& fn : comboOverlayDraws) fn();
            comboOverlayDraws.clear();
        }
        if (!toastText.empty()) {
            uint64_t elapsed = NowMs() - toastStartTime;
            if (elapsed < toastDurationMs) {
                hasActiveAnimations = true;
                float alpha = 1.0f;
                if (elapsed > toastDurationMs - 400) {
                    alpha = std::clamp(static_cast<float>(toastDurationMs - elapsed) / 400.0f, 0.0f, 1.0f);
                }
                DrawToastInternal(toastText, toastColor, alpha);
            } else {
                toastText.clear();
            }
        }
        if (!pendingTooltipText.empty()) {
            DrawTooltipInternal(pendingTooltipPos.x, pendingTooltipPos.y, pendingTooltipText);
            pendingTooltipText.clear();
        }

        if (touchReleased) {
            touchPos = { -1, -1 };
            touchReleased = false;
            touchEndedAfterDrag = false;
        }
        touchClicked = false;
        pendingTextCommits.clear();
        pendingBackspaceCount = 0;
        pendingEnterPressed = false;
    }

    void DrawToastInternal(std::string_view textUtf8, Color accent, float alpha) {
        int padX = S(16);
        int textW = CalcTextWidth(textUtf8, true);
        int boxW = std::min(clientW - S(28), textW + padX * 2);
        int boxH = S(34);
        int bx = (clientW - boxW) / 2;
        int by = std::max(S(14), safeAreaTop + S(8));

        Color bg(style.popupBg.r, style.popupBg.g, style.popupBg.b, static_cast<uint8_t>(248 * alpha));
        Color bdr(accent.r, accent.g, accent.b, static_cast<uint8_t>(235 * alpha));
        Color txt(style.text.r, style.text.g, style.text.b, static_cast<uint8_t>(255 * alpha));

        DrawRoundRect(bx, by, boxW, boxH, boxH / 2, bg, bdr);
        DrawTextInternal(bx + padX, by, std::max(0, boxW - padX * 2), boxH, textUtf8, txt, true, ALIGN_CENTER);
    }

    void DrawTooltipInternal(int x, int y, std::string_view textUtf8) {
        int padX = S(10);
        int textW = CalcTextWidth(textUtf8, false);
        int boxW = textW + padX * 2;
        int boxH = S(26);
        int topSafe = std::max(S(6), safeAreaTop);

        if (x + boxW > clientW - S(6)) x = clientW - boxW - S(6);
        if (x < S(6)) x = S(6);
        if (y < topSafe) y = touchPos.y + S(24);

        Color tipTextCol = (currentTheme == Theme::LightGlass) ? Color(246, 243, 244, 255) : style.text;
        DrawRoundRect(x, y, boxW, boxH, S(6), style.tooltipBg, style.border);
        DrawTextInternal(x + padX, y, textW, boxH, textUtf8, tipTextCol, false, ALIGN_LEFT);
    }

    int CalcTextWidth(std::string_view textUtf8, bool bold) {
        if (!vg || textUtf8.empty()) return 0;
        if (std::abs(currentFontScale - 1.0f) > 0.01f) {
            nvgFontFaceId(vg, bold ? fontBoldId : fontRegularId);
            nvgFontSize(vg, 15.0f * dpiScale * currentFontScale);
            float adv = nvgTextBounds(vg, 0.0f, 0.0f, textUtf8.data(), textUtf8.data() + textUtf8.size(), nullptr);
            return static_cast<int>(std::ceil(adv));
        }
        auto& cache = bold ? textWidthCacheBold : textWidthCacheRegular;
        std::string key(textUtf8);
        auto it = cache.find(key);
        if (it != cache.end()) return it->second;
        if (cache.size() > 512) cache.clear();

        float pxSize = 15.0f * dpiScale;
        nvgFontFaceId(vg, bold ? fontBoldId : fontRegularId);
        nvgFontSize(vg, pxSize);
        float adv = HasAtlasOrModifier(textUtf8)
            ? MeasureMixedRun(textUtf8, pxSize)
            : nvgTextBounds(vg, 0.0f, 0.0f, textUtf8.data(), textUtf8.data() + textUtf8.size(), nullptr);
        int w = static_cast<int>(std::ceil(adv));
        cache.insert_or_assign(std::move(key), w);
        return w;
    }

    void DrawGlassBackdrop(int w, int h) {
        if (!vg || w <= 0 || h <= 0) return;

        uint64_t now = NowMs();

        if (backdropStartMs == 0) {
            backdropStartMs = now;
            backdropSeed = static_cast<float>(now % 10000) * 0.137f;
            cachedBackdropT = backdropSeed;
            lastBackdropTickMs = now;
        }

        uint64_t backdropIntervalMs = (style.backdropFps > 0) ? (1000ULL / static_cast<uint64_t>(style.backdropFps)) : 66ULL;
        if (now - lastBackdropTickMs >= backdropIntervalMs) {
            lastBackdropTickMs = now;
            cachedBackdropT = ((now - backdropStartMs) * 0.0014f) + backdropSeed;
        }

        hasBackdropAnimation = true;
        float t = cachedBackdropT;

        float ox1 = (std::sin(t * 0.73f) * 0.6f + std::cos(t * 0.31f) * 0.4f) * S(75);
        float oy1 = (std::cos(t * 0.61f) * 0.6f + std::sin(t * 0.27f) * 0.4f) * S(60);

        float ox2 = (std::cos(t * 0.53f + 1.4f) * 0.6f + std::sin(t * 0.23f) * 0.4f) * S(85);
        float oy2 = (std::sin(t * 0.67f + 0.8f) * 0.6f + std::cos(t * 0.29f) * 0.4f) * S(65);

        float ox3 = std::sin(t * 0.41f + 2.1f) * S(65);
        float oy3 = std::cos(t * 0.37f + 1.1f) * S(55);

        NVGcolor bgTop = nvgRGBA(16, 18, 24, 255);      // Grafite obsidiana frio
        NVGcolor bgBot = nvgRGBA(36, 40, 50, 255);      // Prata-aço escuro metálico
        NVGcolor cOrb1 = nvgRGBA(196, 22, 52, 115);     // Orbe rubi vibrante
        NVGcolor cOrb2 = nvgRGBA(140, 14, 36, 95);      // Orbe carmesim profundo
        NVGcolor cOrb3 = nvgRGBA(210, 216, 228, 42);    // Reflexo prata polida

        if (currentTheme == Theme::VelvetRose) {
            bgTop = nvgRGBA(32, 11, 24, 255);
            bgBot = nvgRGBA(68, 22, 48, 255);
            cOrb1 = nvgRGBA(245, 115, 165, 95);
            cOrb2 = nvgRGBA(210, 75, 135, 80);
            cOrb3 = nvgRGBA(255, 195, 215, 45);
        } else if (currentTheme == Theme::CyberPurple) {
            bgTop = nvgRGBA(13, 14, 22, 255);
            bgBot = nvgRGBA(28, 14, 52, 255);
            cOrb1 = nvgRGBA(185, 110, 235, 85);
            cOrb2 = nvgRGBA(130, 95, 220, 75);
            cOrb3 = nvgRGBA(110, 140, 230, 50);
        } else if (currentTheme == Theme::LightGlass) {
            bgTop = nvgRGBA(236, 240, 246, 255);
            bgBot = nvgRGBA(224, 230, 240, 255);
            cOrb1 = nvgRGBA(165, 198, 245, 55);
            cOrb2 = nvgRGBA(185, 210, 248, 45);
            cOrb3 = nvgRGBA(255, 255, 255, 85);
        }

        NVGpaint bgGrad = nvgLinearGradient(vg, 0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h), bgTop, bgBot);
        nvgBeginPath(vg);
        nvgRect(vg, 0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));
        nvgFillPaint(vg, bgGrad);
        nvgFill(vg);

        if (!style.enableBackdropAnim) {
            hasBackdropAnimation = false;
            return;
        }

        float minDim = static_cast<float>(std::min(w, h));
        float maxDim = static_cast<float>(std::max(w, h));

        float x1 = w * 0.80f + ox1, y1 = h * 0.22f + oy1, r1 = minDim * 0.46f;
        NVGpaint orb1 = nvgRadialGradient(
            vg, x1, y1, minDim * 0.04f, r1,
            cOrb1, nvgRGBA(static_cast<unsigned char>(cOrb1.r * 255), static_cast<unsigned char>(cOrb1.g * 255), static_cast<unsigned char>(cOrb1.b * 255), 0)
        );
        nvgBeginPath(vg);
        nvgCircle(vg, x1, y1, r1);
        nvgFillPaint(vg, orb1);
        nvgFill(vg);

        float x2 = w * 0.66f + ox2, y2 = h * 0.72f + oy2, r2 = minDim * 0.43f;
        NVGpaint orb2 = nvgRadialGradient(
            vg, x2, y2, minDim * 0.08f, r2,
            cOrb2, nvgRGBA(static_cast<unsigned char>(cOrb2.r * 255), static_cast<unsigned char>(cOrb2.g * 255), static_cast<unsigned char>(cOrb2.b * 255), 0)
        );
        nvgBeginPath(vg);
        nvgCircle(vg, x2, y2, r2);
        nvgFillPaint(vg, orb2);
        nvgFill(vg);

        float x3 = w * 0.14f + ox3, y3 = h * 0.54f + oy3, r3 = maxDim * 0.36f;
        NVGpaint orb3 = nvgRadialGradient(
            vg, x3, y3, minDim * 0.02f, r3,
            cOrb3, nvgRGBA(static_cast<unsigned char>(cOrb3.r * 255), static_cast<unsigned char>(cOrb3.g * 255), static_cast<unsigned char>(cOrb3.b * 255), 0)
        );
        nvgBeginPath(vg);
        nvgCircle(vg, x3, y3, r3);
        nvgFillPaint(vg, orb3);
        nvgFill(vg);
    }

    void DrawRoundRect(int x, int y, int w, int h, int radius, Color fill, Color borderCol) {
        if (!vg || w <= 0 || h <= 0) return;
        float r = std::min(static_cast<float>(radius), std::min(w, h) * 0.5f);

        if (fill.a > 0) {
            nvgBeginPath(vg);
            nvgRoundedRect(vg, static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h), r);
            nvgFillColor(vg, fill.ToNVG());
            nvgFill(vg);
        }
        if (borderCol.a > 0 && borderCol.Pack() != fill.Pack()) {
            nvgBeginPath(vg);
            nvgRoundedRect(vg, x + 0.5f, y + 0.5f, std::max(0.0f, w - 1.0f), std::max(0.0f, h - 1.0f), r);
            nvgStrokeColor(vg, borderCol.ToNVG());
            nvgStrokeWidth(vg, std::max(1.0f, 1.0f * dpiScale * 0.5f));
            nvgStroke(vg);
        }
    }

    void DrawMeshRect(int x, int y, int w, int h, int radius, Color c1, Color c2, Color) {
        if (!vg || w <= 0 || h <= 0) return;
        float r = std::min(static_cast<float>(radius), std::min(w, h) * 0.5f);

        if (c1.a > 0) {
            NVGpaint mesh = nvgLinearGradient(
                vg, static_cast<float>(x), static_cast<float>(y), static_cast<float>(x), static_cast<float>(y + h),
                c1.ToNVG(), c2.ToNVG()
            );
            nvgBeginPath(vg);
            nvgRoundedRect(vg, static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h), r);
            nvgFillPaint(vg, mesh);
            nvgFill(vg);
        }

        NVGcolor rimTop = (currentTheme == Theme::SilverFang) ? nvgRGBA(246, 208, 120, 145)
                        : (currentTheme == Theme::VelvetRose)  ? nvgRGBA(255, 195, 218, 155)
                        : (currentTheme == Theme::CyberPurple) ? nvgRGBA(218, 165, 255, 140)
                                                               : nvgRGBA(255, 255, 255, 75);
        NVGcolor rimBot = (currentTheme == Theme::SilverFang) ? nvgRGBA(246, 208, 120, 35)
                        : (currentTheme == Theme::VelvetRose)  ? nvgRGBA(255, 195, 218, 38)
                        : (currentTheme == Theme::CyberPurple) ? nvgRGBA(218, 165, 255, 32)
                                                               : nvgRGBA(255, 255, 255, 12);

        NVGpaint rimLight = nvgLinearGradient(
            vg, static_cast<float>(x), static_cast<float>(y), static_cast<float>(x), static_cast<float>(y + h),
            rimTop, rimBot
        );
        nvgBeginPath(vg);
        nvgRoundedRect(vg, x + 0.5f, y + 0.5f, std::max(0.0f, w - 1.0f), std::max(0.0f, h - 1.0f), r);
        nvgStrokePaint(vg, rimLight);
        nvgStrokeWidth(vg, std::max(1.0f, 1.0f * dpiScale * 0.5f));
        nvgStroke(vg);
    }

    void DrawLine(int x1, int y1, int x2, int y2, Color col) {
        if (!vg || col.a == 0) return;
        nvgBeginPath(vg);
        nvgMoveTo(vg, static_cast<float>(x1), static_cast<float>(y1));
        nvgLineTo(vg, static_cast<float>(x2), static_cast<float>(y2));
        nvgStrokeColor(vg, col.ToNVG());
        nvgStrokeWidth(vg, 1.0f);
        nvgStroke(vg);
    }

    void DrawCheckmarkNVG(int x, int y, int boxSz, Color chkCol) {
        if (!vg) return;
        nvgBeginPath(vg);
        nvgMoveTo(vg, x + boxSz * 0.24f, y + boxSz * 0.52f);
        nvgLineTo(vg, x + boxSz * 0.43f, y + boxSz * 0.72f);
        nvgLineTo(vg, x + boxSz * 0.76f, y + boxSz * 0.30f);
        nvgStrokeColor(vg, chkCol.ToNVG());
        nvgStrokeWidth(vg, std::max(2.0f, boxSz * 0.13f));
        nvgLineCap(vg, NVG_ROUND);
        nvgLineJoin(vg, NVG_ROUND);
        nvgStroke(vg);
    }

    void DrawComboArrowNVG(int x, int y, int w, int h, bool isOpen, Color col) {
        if (!vg) return;
        float cx = x + w * 0.5f;
        float cy = y + h * 0.5f;
        float sz = S(4);

        nvgBeginPath(vg);
        if (isOpen) {
            nvgMoveTo(vg, cx - sz, cy + sz * 0.55f);
            nvgLineTo(vg, cx,      cy - sz * 0.55f);
            nvgLineTo(vg, cx + sz, cy + sz * 0.55f);
        } else {
            nvgMoveTo(vg, cx - sz, cy - sz * 0.55f);
            nvgLineTo(vg, cx,      cy + sz * 0.55f);
            nvgLineTo(vg, cx + sz, cy - sz * 0.55f);
        }
        nvgStrokeColor(vg, col.ToNVG());
        nvgStrokeWidth(vg, std::max(1.8f, 1.5f * dpiScale));
        nvgLineCap(vg, NVG_ROUND);
        nvgLineJoin(vg, NVG_ROUND);
        nvgStroke(vg);
    }

    void DrawTextInternal(int x, int y, int w, int h, std::string_view textUtf8, Color col, bool bold, int align, float fontScale = 1.0f) {
        if (!vg || textUtf8.empty() || w <= 0) return;
        nvgSave(vg);
        nvgIntersectScissor(vg, static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h));

        nvgFontFaceId(vg, bold ? fontBoldId : fontRegularId);
        nvgFontSize(vg, 15.0f * dpiScale * fontScale);
        nvgFillColor(vg, col.ToNVG());
		float pxSize = 15.0f * dpiScale * fontScale;
        if (HasAtlasOrModifier(textUtf8)) {
            float totalW = MeasureMixedRun(textUtf8, pxSize);
            float startX = static_cast<float>(x);
            if (align == ALIGN_CENTER) startX = x + (w - totalW) * 0.5f;
            else if (align == ALIGN_RIGHT) startX = x + w - totalW;
            DrawMixedRun(startX, y + h * 0.5f, textUtf8, col, pxSize);
            nvgRestore(vg);
            return;
        }

        float drawX = static_cast<float>(x);
        int nvgAlign = NVG_ALIGN_MIDDLE;
        if (align == ALIGN_CENTER) {
            drawX = x + w * 0.5f;
            nvgAlign |= NVG_ALIGN_CENTER;
        } else if (align == ALIGN_RIGHT) {
            drawX = static_cast<float>(x + w);
            nvgAlign |= NVG_ALIGN_RIGHT;
        } else {
            nvgAlign |= NVG_ALIGN_LEFT;
        }

        nvgTextAlign(vg, nvgAlign);

        const char* beginPtr = textUtf8.data();
        const char* endPtr = textUtf8.data() + textUtf8.size();

        if (nvgTextBounds(vg, 0.0f, 0.0f, beginPtr, endPtr, nullptr) > static_cast<float>(w)) {
            std::string trimmed(textUtf8);
            std::string candidate;
            while (!trimmed.empty()) {
                candidate = trimmed;
                candidate.append("...");
                if (nvgTextBounds(vg, 0.0f, 0.0f, candidate.data(), candidate.data() + candidate.size(), nullptr) <= static_cast<float>(w)) {
                    break;
                }
                PopLastUtf8Char(trimmed);
            }
            if (trimmed.empty()) {
                nvgText(vg, drawX, y + h * 0.5f, ".", nullptr);
            } else {
                nvgText(vg, drawX, y + h * 0.5f, candidate.data(), candidate.data() + candidate.size());
            }
        } else {
            nvgText(vg, drawX, y + h * 0.5f, beginPtr, endPtr);
        }

        nvgRestore(vg);
    }

    void DrawDimOverlay(Color dimCol) {
        DrawRoundRect(0, 0, clientW, clientH, 0, dimCol, dimCol);
    }

    void PushClipLogical(int x, int y, int w, int h) {
        RectI r = { x, y, x + w, y + h };
        if (!clipStack.empty()) {
            const RectI& prev = clipStack.back();
            r.left   = std::max(r.left, prev.left);
            r.top    = std::max(r.top, prev.top);
            r.right  = std::max(r.left, std::min(r.right, prev.right));
            r.bottom = std::max(r.top, std::min(r.bottom, prev.bottom));
        }
        clipStack.push_back(r);
    }

    void PopClipLogical() {
        if (!clipStack.empty()) clipStack.pop_back();
    }

    void PushClip(int x, int y, int w, int h) {
        PushClipLogical(x, y, w, h);
        const RectI& r = clipStack.back();
        if (vg) {
            nvgSave(vg);
            nvgIntersectScissor(vg, static_cast<float>(r.left), static_cast<float>(r.top),
                                static_cast<float>(std::max(0, r.right - r.left)),
                                static_cast<float>(std::max(0, r.bottom - r.top)));
        }
    }

    void PopClip() {
        if (clipStack.empty()) return;
        clipStack.pop_back();
        if (vg) nvgRestore(vg);
    }
};

} // namespace KiraThorneUI

// Alias curto para uso rápido nos aplicativos
namespace KTUI = KiraThorneUI;
