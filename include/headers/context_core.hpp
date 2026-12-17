// ============================================================================
// Worick B. UIKit — context_core.hpp
// Frame State, Command Arena, Unified Input, Focus Nav & Layout Core (C++20)
// ============================================================================
#pragma once

#include "types.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cmath>
#include <fstream>
#include <functional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace KiraThorneUI {

struct TransparentStringHash {
    using is_transparent = void;
    [[nodiscard]] size_t operator()(std::string_view sv) const noexcept {
        return std::hash<std::string_view>{}(sv);
    }
};

using TransparentStringMap = std::unordered_map<std::string, std::string, TransparentStringHash, std::equal_to<>>;

enum class DrawOp : uint8_t {
    RoundRect = 0,
    MeshRect,
    GlassPanel,
    Line,
    Text,
    Checkmark,
    ComboArrow,
    DimOverlay,
    PushClip,
    PopClip
};

enum class DrawLayer : uint8_t {
    Base = 0,
    Panel,
    SideMenu,
    Modal,
    Combo,
    Overlay
};

enum class TextAlign : uint8_t {
    Left   = 0,
    Center = 1,
    Right  = 2
};

struct DrawCmd {
    DrawOp    op        = DrawOp::RoundRect;
    int       x         = 0;
    int       y         = 0;
    int       w         = 0;
    int       h         = 0;
    int       radius    = 0;
    Color     col1{};
    Color     col2{};
    Color     col3{};
    uint32_t  strOffset = 0;
    uint32_t  strLen    = 0;
    float     fontScale = 1.0f;
    TextAlign align     = TextAlign::Left;
    bool      bold      = false;
    bool      flag      = false;
};

struct InputState {
    Vec2i pointerPos        = { -1, -1 };
    Vec2i pointerDownPos    = { -1, -1 };
    bool  pointerDown       = false;
    bool  pointerClicked    = false;
    bool  pointerReleased   = false;
    bool  doubleClicked     = false;
    bool  rightClicked      = false;
    bool  draggingScroll    = false;
    bool  endedAfterDrag    = false;
    float scrollDeltaY      = 0.0f;

    bool  cancelPressed     = false;
    bool  confirmPressed    = false;
    bool  navUp             = false;
    bool  navDown           = false;
    bool  navLeft           = false;
    bool  navRight          = false;
    bool  navNext           = false;
    bool  navPrev           = false;

    std::string textCommit;
    int         backspaceCount = 0;
    bool        pasteRequested = false;
    bool        copyRequested  = false;

    void ClearPerFrame() noexcept {
        pointerClicked  = false;
        pointerReleased = false;
        doubleClicked   = false;
        rightClicked    = false;
        endedAfterDrag  = false;
        scrollDeltaY    = 0.0f;
        cancelPressed   = false;
        confirmPressed  = false;
        navUp           = false;
        navDown         = false;
        navLeft         = false;
        navRight        = false;
        navNext         = false;
        navPrev         = false;
        textCommit.clear();
        backspaceCount  = 0;
        pasteRequested  = false;
        copyRequested   = false;
    }
};

struct ListClipper {
    int first = 0;
    int last  = 0;
};

class ContextBase {
public:
    Style style{};
    Theme currentTheme   = Theme::SilverFang;
    float dpiScale       = 1.0f;
    float backdropSeed   = 0.0f;
    int   safeAreaTop    = 0;
    int   safeAreaBottom = 0;

    std::function<void()>               onRequestRedraw;
    std::function<void(bool show)>      onShowKeyboard;
    std::function<void(Theme newTheme)> onThemeApplied;

    TransparentStringMap configStore;

    ContextBase() {
        interactiveRects.reserve(64);
        baseCmds.reserve(256);
        panelCmds.reserve(256);
        sideMenuCmds.reserve(128);
        modalCmds.reserve(128);
        comboCmds.reserve(64);
        overlayCmds.reserve(32);
        stringArena.reserve(4096);
        panelStack.reserve(4);
        childStack.reserve(4);
        clipStack.reserve(8);
        idStack.reserve(8);
        disabledStack.reserve(4);
        focusOrder.reserve(64);
    }

    virtual ~ContextBase() = default;

    // --- CONTRATOS ABSTRATOS DO BACKEND ---

    [[nodiscard]] virtual int CalcTextWidthRaw(std::string_view textUtf8, bool bold, float fontScale) = 0;

    virtual void OnThemeChanged(Theme) {}

    [[nodiscard]] virtual std::string LoadSetting(std::string_view key, std::string_view defaultVal) const {
        if (const auto it = configStore.find(key); it != configStore.end()) {
            return it->second;
        }
        return std::string(defaultVal);
    }

    virtual bool SaveSetting(std::string_view key, std::string_view val) {
        if (const auto it = configStore.find(key); it != configStore.end()) {
            it->second.assign(val);
        } else {
            configStore.emplace(std::string(key), std::string(val));
        }
        return true;
    }

    [[nodiscard]] virtual std::string GetClipboardUtf8() const { return ""; }
    virtual void SetClipboardUtf8(std::string_view) const {}

    // --- PERSISTÊNCIA CHAVE=VALOR ---

    bool LoadConfig(const std::string& filePath) {
        std::ifstream in(filePath);
        if (!in.is_open()) return false;
        configStore.clear();
        std::string line;
        while (std::getline(in, line)) {
            while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
            const size_t eq = line.find('=');
            if (eq != std::string::npos && eq > 0) {
                configStore.insert_or_assign(line.substr(0, eq), line.substr(eq + 1));
            }
        }
        if (const auto it = configStore.find("theme"); it != configStore.end()) {
            int parsed = 0;
            const std::string_view sv = it->second;
            if (std::from_chars(sv.data(), std::next(sv.data(), static_cast<ptrdiff_t>(sv.size())), parsed).ec == std::errc{}) {
                const int t = std::clamp(parsed, 0, static_cast<int>(Theme::Count) - 1);
                ApplyTheme(static_cast<Theme>(t));
            }
        }
        if (const auto it = configStore.find("backdrop_anim"); it != configStore.end()) {
            style.enableBackdropAnim = (it->second != "0");
        }
        return true;
    }

    bool SaveConfig(const std::string& filePath) {
        SaveSetting("theme", std::to_string(static_cast<int>(currentTheme)));
        SaveSetting("backdrop_anim", style.enableBackdropAnim ? "1" : "0");
        std::ofstream out(filePath, std::ios::trunc);
        if (!out.is_open()) return false;
        for (const auto& [k, v] : configStore) {
            out << k << '=' << v << '\n';
        }
        return true;
    }

    [[nodiscard]] std::string GetConfigStr(std::string_view key, std::string_view defVal = "") const {
        return LoadSetting(key, defVal);
    }

    void SetConfigStr(std::string_view key, std::string_view val) {
        SaveSetting(key, val);
    }

    // --- TEMAS & CONTROLE DE 3 MARCHAS DE FPS / VSYNC ---

    void ApplyTheme(Theme theme) {
        const bool keepTouch = style.touchMode;
        currentTheme         = theme;
        style                = MakeThemeStyle(theme, keepTouch);
        SaveSetting("theme", std::to_string(static_cast<int>(theme)));
        OnThemeChanged(theme);
        if (onThemeApplied) onThemeApplied(theme);
    }

    void CycleTheme() {
        const int next = (static_cast<int>(currentTheme) + 1) % static_cast<int>(Theme::Count);
        ApplyTheme(static_cast<Theme>(next));
    }

    [[nodiscard]] std::string_view GetCurrentThemeName() const noexcept {
        return GetThemeName(currentTheme);
    }

    void SetSafeAreaInsets(int topPx, int bottomPx) noexcept {
        safeAreaTop    = std::max(0, topPx);
        safeAreaBottom = std::max(0, bottomPx);
    }

    void RequestRedraw(bool force = false) {
        if (!onRequestRedraw) return;
        const uint64_t now        = NowMs();
        const uint32_t delayMs    = GetNextFrameDelayMs();
        const uint64_t intervalMs = (delayMs > 0u) ? static_cast<uint64_t>(delayMs) : 16ULL;
        if (force || (now - lastRedrawRequestMs >= intervalMs)) {
            lastRedrawRequestMs = now;
            onRequestRedraw();
        }
    }

    [[nodiscard]] bool WantsVsync() const noexcept {
        return sideMenuSliding || input.draggingScroll ||
               (activeDragId != 0u) || (std::abs(scrollVelocityY) > 12.0f);
    }

    [[nodiscard]] bool HasActiveAnimations() const noexcept {
        return hasActiveAnimations || WantsVsync() || (style.enableBackdropAnim && hasBackdropAnimation);
    }

    [[nodiscard]] uint32_t GetNextFrameDelayMs() const noexcept {
        if (WantsVsync()) {
            return 16u;
        }
        if (hasActiveAnimations) {
            return (style.animFps > 0) ? std::max(10u, 1000u / static_cast<uint32_t>(style.animFps)) : 33u;
        }
        if (style.enableBackdropAnim && hasBackdropAnimation) {
            return (style.backdropFps > 0) ? std::max(16u, 1000u / static_cast<uint32_t>(style.backdropFps)) : 66u;
        }
        return 0u;
    }

    // --- SCOPES RAII ---

    struct [[nodiscard]] PanelScope {
        ContextBase& ctx;
        bool active = true;
        PanelScope(ContextBase& c, std::string_view title, Color col, int customW) : ctx(c) {
            ctx.BeginPanel(title, col, customW);
        }
        ~PanelScope() { if (active) ctx.EndPanel(); }
        PanelScope(const PanelScope&) = delete;
        PanelScope& operator=(const PanelScope&) = delete;
        explicit operator bool() const noexcept { return active; }
    };

    struct [[nodiscard]] ChildScope {
        ContextBase& ctx;
        bool active = true;
        ChildScope(ContextBase& c, std::string_view id, int w, int h, bool border) : ctx(c) {
            ctx.BeginChild(id, w, h, border);
        }
        ~ChildScope() { if (active) ctx.EndChild(); }
        ChildScope(const ChildScope&) = delete;
        ChildScope& operator=(const ChildScope&) = delete;
        explicit operator bool() const noexcept { return active; }
    };

    struct [[nodiscard]] DisabledScope {
        ContextBase& ctx;
        bool active = true;
        DisabledScope(ContextBase& c, bool disabled) : ctx(c) {
            ctx.BeginDisabled(disabled);
        }
        ~DisabledScope() { if (active) ctx.EndDisabled(); }
        DisabledScope(const DisabledScope&) = delete;
        DisabledScope& operator=(const DisabledScope&) = delete;
        explicit operator bool() const noexcept { return active; }
    };

    struct [[nodiscard]] ModalScope {
        ContextBase& ctx;
        bool open = false;
        ModalScope(ContextBase& c, std::string_view id, int w, int h) : ctx(c) {
            open = ctx.BeginPopupModal(id, w, h);
        }
        ~ModalScope() { if (open) ctx.EndPopupModal(); }
        ModalScope(const ModalScope&) = delete;
        ModalScope& operator=(const ModalScope&) = delete;
        explicit operator bool() const noexcept { return open; }
    };

    struct [[nodiscard]] SideMenuScope {
        ContextBase& ctx;
        bool open = false;
        SideMenuScope(ContextBase& c, std::string_view id, bool& isOpen, int w) : ctx(c) {
            open = ctx.BeginSideMenu(id, isOpen, w);
        }
        ~SideMenuScope() { if (open) ctx.EndSideMenu(); }
        SideMenuScope(const SideMenuScope&) = delete;
        SideMenuScope& operator=(const SideMenuScope&) = delete;
        explicit operator bool() const noexcept { return open; }
    };

    struct [[nodiscard]] IdScope {
        ContextBase& ctx;
        IdScope(ContextBase& c, int id) : ctx(c) { ctx.PushID(id); }
        IdScope(ContextBase& c, std::string_view id) : ctx(c) { ctx.PushID(id); }
        ~IdScope() { ctx.PopID(); }
        IdScope(const IdScope&) = delete;
        IdScope& operator=(const IdScope&) = delete;
        explicit operator bool() const noexcept { return true; }
    };

    PanelScope Panel(std::string_view titleUtf8 = "", Color titleColor = Color(0, 0, 0, 0), int customWidth = -1) {
        return PanelScope(*this, titleUtf8, titleColor, customWidth);
    }
    ChildScope Child(std::string_view idStr, int customW = -1, int customH = 200, bool border = true) {
        return ChildScope(*this, idStr, customW, customH, border);
    }
    DisabledScope Disabled(bool disabled = true) {
        return DisabledScope(*this, disabled);
    }
    ModalScope Modal(std::string_view id, int customW = 420, int customH = 125) {
        return ModalScope(*this, id, customW, customH);
    }
    SideMenuScope SideMenu(std::string_view id, bool& isOpen, int customW = 285) {
        return SideMenuScope(*this, id, isOpen, customW);
    }
    IdScope ID(int id) { return IdScope(*this, id); }
    IdScope ID(std::string_view id) { return IdScope(*this, id); }

    // --- PILHA DE IDs (FNV-1a 32-BIT SEM OVERFLOW ASSINADO) ---

    void PushID(int intId) {
        uint32_t seed = idStack.empty() ? 2166136261u : idStack.back();
        seed ^= static_cast<uint32_t>(intId);
        seed *= 16777619u;
        idStack.push_back(seed);
    }

    void PushID(std::string_view strId) {
        uint32_t seed = idStack.empty() ? 2166136261u : idStack.back();
        for (const unsigned char c : strId) {
            seed ^= static_cast<uint32_t>(c);
            seed *= 16777619u;
        }
        idStack.push_back(seed);
    }

    void PopID() {
        if (!idStack.empty()) idStack.pop_back();
    }

    // --- CONSULTAS DE INTERAÇÃO & FOCO ---

    [[nodiscard]] bool IsItemHovered() const noexcept { return IsLastItemHovered(); }
    [[nodiscard]] bool IsItemActive() const noexcept { return lastItemActive; }
    [[nodiscard]] bool IsItemClicked(int button = 0) const noexcept {
        if (button == 0) return IsLastItemHovered() && input.pointerClicked && !input.draggingScroll;
        if (button == 1) return IsLastItemHovered() && input.rightClicked;
        return false;
    }
    [[nodiscard]] bool IsItemDoubleClicked() const noexcept {
        return IsLastItemHovered() && input.doubleClicked;
    }
    [[nodiscard]] bool IsLastItemTouched() const noexcept { return IsLastItemHovered(); }

    [[nodiscard]] bool IsLastItemHovered() const noexcept {
        return !modalBlocking && !sideMenuBlocking && openComboId == 0 &&
               IsPointerInRect(lastItemLeft, lastItemTop, lastItemRight - lastItemLeft, lastItemBottom - lastItemTop);
    }

    [[nodiscard]] float GetLastItemHoverRatioX() const noexcept {
        const int w = lastItemRight - lastItemLeft;
        if (w <= 0) return 0.0f;
        return std::clamp(static_cast<float>(input.pointerPos.x - lastItemLeft) / static_cast<float>(w), 0.0f, 1.0f);
    }

    [[nodiscard]] float GetLastItemTouchRatioX() const noexcept {
        return GetLastItemHoverRatioX();
    }

    [[nodiscard]] bool IsAnyItemHovered() const noexcept {
        if (hoveredChildId != 0 || openComboId != 0 || activeDragId != 0) return true;
        return std::ranges::any_of(interactiveRects, [this](const Recti& r) noexcept {
            return r.Contains(input.pointerPos);
        });
    }

    [[nodiscard]] bool IsKeyPressed(unsigned int vkCode) const noexcept {
        return (vkCode < keyPressed.size()) ? keyPressed.at(vkCode) : false;
    }

    [[nodiscard]] bool IsKeyDown(unsigned int vkCode) const noexcept {
        return (vkCode < keyDown.size()) ? keyDown.at(vkCode) : false;
    }

    [[nodiscard]] unsigned int GetFirstKeyPressed() const noexcept {
        auto keys = std::views::iota(size_t{1}, keyPressed.size());
        const auto it = std::ranges::find_if(keys, [this](size_t idx) noexcept {
            return keyPressed.at(idx);
        });
        return (it != keys.end()) ? static_cast<unsigned int>(*it) : 0u;
    }

    // --- LAYOUT FLUENTE & VIRTUALIZAÇÃO DE LISTA ---

    [[nodiscard]] int GetAvailWidth() const noexcept { return std::max(0, regionRight - cursorX); }

    [[nodiscard]] int GetTextWidth(std::string_view textUtf8, bool bold = false) {
        const int px = CalcTextWidthRaw(StripIdSuffix(textUtf8), bold, currentFontScale);
        return (dpiScale > 0.0f) ? static_cast<int>(std::ceil(px / dpiScale)) : px;
    }

    ContextBase& SetCursorPos(int x, int y) noexcept {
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

    ContextBase& SameLineWrap(int nextItemWidth) noexcept {
        const int nextX = lastItemRight + S(style.itemSpacingX);
        if (nextX + S(nextItemWidth) <= regionRight) {
            cursorX = nextX;
            cursorY = lastItemTop;
        } else {
            cursorX = regionLeft;
        }
        return *this;
    }

    ContextBase& AlignTextToFramePadding() noexcept {
        alignTextToFrame = true;
        return *this;
    }

    ContextBase& AlignText() noexcept {
        return AlignTextToFramePadding();
    }

    ContextBase& SameLine(int offsetX = 0) noexcept {
        cursorX = (offsetX > 0) ? (regionLeft + S(offsetX)) : (lastItemRight + S(style.itemSpacingX));
        cursorY = lastItemTop;
        return *this;
    }

    ContextBase& SameLineRight(int offsetFromRight) noexcept {
        cursorX = std::max(regionLeft, regionRight - S(offsetFromRight));
        cursorY = lastItemTop;
        return *this;
    }

    ContextBase& Spacing(int pixels = -1) noexcept {
        cursorY += (pixels < 0) ? S(style.itemSpacingY) : S(pixels);
        return *this;
    }

    ContextBase& Columns(int count) noexcept {
        if (count <= 1) {
            colCount    = 1;
            colIndex    = 0;
            regionLeft  = savedRegionLeft;
            regionRight = savedRegionRight;
            cursorX     = regionLeft;
            cursorY     = colMaxY;
        } else {
            colCount         = count;
            colIndex         = 0;
            savedRegionLeft  = regionLeft;
            savedRegionRight = regionRight;
            colStartY        = cursorY;
            colMaxY          = cursorY;
            UpdateColumnBounds();
        }
        return *this;
    }

    ContextBase& NextColumn() noexcept {
        if (colCount <= 1) return *this;
        colMaxY  = std::max(colMaxY, cursorY);
        colIndex = (colIndex + 1) % colCount;
        cursorY  = colStartY;
        UpdateColumnBounds();
        return *this;
    }

    void BeginDisabled(bool disabled = true) { disabledStack.push_back(disabled); }
    void EndDisabled() { if (!disabledStack.empty()) disabledStack.pop_back(); }

    [[nodiscard]] ListClipper ClipList(int itemCount, int itemLogicalHeight, int spacingLogical = -1) {
        ListClipper clip{ 0, itemCount };
        if (itemCount <= 0 || childStack.empty()) return clip;

        const int sp           = (spacingLogical < 0) ? style.itemSpacingY : spacingLogical;
        const int stridePx     = std::max(1, S(itemLogicalHeight + sp));
        const ChildState& cs   = childStack.back();
        const int viewTop      = cs.y;
        const int viewBot      = cs.y + cs.h;

        int first = (viewTop - cursorY) / stridePx - 1;
        first     = std::clamp(first, 0, itemCount);
        int last  = (viewBot - cursorY) / stridePx + 2;
        last      = std::clamp(last, first, itemCount);

        if (first > 0) {
            cursorY += first * stridePx;
        }
        clip.first = first;
        clip.last  = last;
        return clip;
    }

    void EndClipList(int itemCount, int lastRenderedIndex, int itemLogicalHeight, int spacingLogical = -1) {
        if (itemCount <= 0 || lastRenderedIndex >= itemCount) return;
        const int sp        = (spacingLogical < 0) ? style.itemSpacingY : spacingLogical;
        const int stridePx  = std::max(1, S(itemLogicalHeight + sp));
        const int remaining = itemCount - lastRenderedIndex;
        cursorY += remaining * stridePx;
    }

    // --- CONTAINERS (PANEL & CHILD COM SCROLL POR RODA OU TOQUE) ---

    void BeginPanel(std::string_view titleUtf8 = "", Color titleColor = Color(0, 0, 0, 0), int customWidth = -1) {
        PanelState ps{};
        ps.startY           = cursorY;
        ps.left             = cursorX;
        ps.right            = (customWidth > 0) ? (cursorX + S(customWidth)) : regionRight;
        ps.savedRegionLeft  = regionLeft;
        ps.savedRegionRight = regionRight;
        ps.title            = std::string(StripIdSuffix(titleUtf8));
        ps.titleColor       = (titleColor.a > 0) ? titleColor : style.accent;
        ps.cmdInsertIndex   = static_cast<uint32_t>(ActiveDrawList().size());

        DrawCmd bgCmd{};
        bgCmd.op   = DrawOp::GlassPanel;
        bgCmd.col1 = style.panelBg;
        bgCmd.col2 = style.border;
        ActiveDrawList().push_back(bgCmd);

        panelStack.push_back(std::move(ps));

        const int pad = S(12);
        regionLeft    = panelStack.back().left + pad;
        regionRight   = panelStack.back().right - pad;
        cursorX       = regionLeft;
        cursorY      += pad;

        if (!panelStack.back().title.empty()) {
            const int availTitleW   = std::max(S(24), regionRight - regionLeft);
            const int logicalTitleW = (dpiScale > 0.0f) ? static_cast<int>(availTitleW / dpiScale) : availTitleW;
            const auto& lines       = WrapTextCached(panelStack.back().title, logicalTitleW, true, 1.0f);
            const int lineH         = S(20);
            const int innerGap      = S(2);
            const int titleY        = panelStack.back().startY + S(10);

            for (size_t i = 0; i < lines.size(); ++i) {
                const int ly = titleY + static_cast<int>(i) * (lineH + innerGap);
                EmitTextCmd(panelStack.back().left + pad, ly, std::max(0, (panelStack.back().right - panelStack.back().left) - pad * 2),
                            lineH, lines.at(i), panelStack.back().titleColor, true, TextAlign::Left, 1.0f);
            }
            const int rows = std::max(1, static_cast<int>(lines.size()));
            const int sepY = titleY + rows * lineH + (rows - 1) * innerGap + S(2);
            EmitLineCmd(panelStack.back().left + pad, sepY, panelStack.back().right - pad, sepY, style.border);
            cursorY += rows * lineH + (rows - 1) * innerGap + S(4);
        }
    }

    void EndPanel() {
        if (panelStack.empty()) return;
        PanelState ps = std::move(panelStack.back());
        panelStack.pop_back();

        const int pad         = S(12);
        const int panelBottom = cursorY + pad - S(style.itemSpacingY);
        const int w           = ps.right - ps.left;
        const int h           = panelBottom - ps.startY;

        auto& list = ActiveDrawList();
        if (ps.cmdInsertIndex < list.size()) {
            DrawCmd& bgCmd = list.at(ps.cmdInsertIndex);
            bgCmd.x        = ps.left;
            bgCmd.y        = ps.startY;
            bgCmd.w        = w;
            bgCmd.h        = h;
            bgCmd.radius   = S(style.rounding);
        }

        regionLeft  = ps.savedRegionLeft;
        regionRight = ps.savedRegionRight;
        cursorX     = regionLeft;
        cursorY     = panelBottom + S(style.itemSpacingY);
    }

    void BeginChild(std::string_view idStr, int customW = -1, int customH = 200, bool border = true) {
        const uint32_t id = HashPrefixed("child_", idStr);
        const int w       = (customW < 0) ? GetAvailWidth() : S(customW);
        const int botSafe = S(style.windowPadding) + safeAreaBottom;
        const int h       = (customH <= 0) ? std::max(S(60), clientH - cursorY - botSafe) : S(customH);
        const int x       = cursorX;
        const int y       = cursorY;

        const bool pointerInside = !modalBlocking && !sideMenuBlocking && (openComboId == 0) && IsPointerInRect(x, y, w, h);
        if (pointerInside) {
            hoveredChildId = id;
            if (input.pointerClicked && activeDragId == 0) {
                activeScrollChildId = id;
            }
        }

        float& scrollRef    = childScrollMap.try_emplace(id, 0.0f).first->second;
        const float maxPrev = childMaxScrollMap.try_emplace(id, 0.0f).first->second;

        if (pointerInside && std::abs(input.scrollDeltaY) > 0.001f) {
            scrollRef -= input.scrollDeltaY * S(36);
        }

        const float scrollY = std::clamp(scrollRef, 0.0f, maxPrev);
        scrollRef = scrollY;

        ChildState cs{};
        cs.id               = id;
        cs.x                = x;
        cs.y                = y;
        cs.w                = w;
        cs.h                = h;
        cs.border           = border;
        cs.savedRegionLeft  = regionLeft;
        cs.savedRegionRight = regionRight;
        cs.savedCursorX     = cursorX;
        cs.savedCursorY     = cursorY;
        cs.startContentY    = y + S(8) - static_cast<int>(std::round(scrollY));
        childStack.push_back(cs);

        EmitRoundRectCmd(x, y, w, h, S(style.rounding), style.childBg, border ? style.border : style.childBg);

        const int pad            = S(10);
        const int scrollBarSpace = style.touchMode ? S(8) : S(10);
        regionLeft               = x + pad;
        regionRight              = x + w - pad - scrollBarSpace;
        cursorX                  = regionLeft;
        cursorY                  = cs.startContentY;

        PushClip(x + 1, y + 1, std::max(0, w - 2), std::max(0, h - 2));
    }

    void EndChild() {
        if (childStack.empty()) return;
        const ChildState cs = childStack.back();
        childStack.pop_back();

        PopClip();

        const int contentH  = (cursorY - cs.startContentY) + S(8);
        const int maxScroll = std::max(0, contentH - cs.h);
        childMaxScrollMap.insert_or_assign(cs.id, static_cast<float>(maxScroll));
        float& scrollY = childScrollMap.try_emplace(cs.id, 0.0f).first->second;
        scrollY        = std::clamp(scrollY, 0.0f, static_cast<float>(maxScroll));

        if (maxScroll > 0 && cs.h > S(20)) {
            const int barW = style.touchMode ? S(4) : S(6);
            const int barX = cs.x + cs.w - barW - S(3);
            const int barY = cs.y + S(4);
            const int barH = cs.h - S(8);

            const float visibleRatio = std::clamp(static_cast<float>(cs.h) / static_cast<float>(contentH), 0.12f, 1.0f);
            const int grabH          = std::max(S(18), static_cast<int>(std::round(barH * visibleRatio)));
            const float scrollRatio  = scrollY / static_cast<float>(maxScroll);
            int grabY                = barY + static_cast<int>(std::round((barH - grabH) * scrollRatio));

            const uint32_t sbId  = HashPrefixed("sb_", std::to_string(cs.id));
            const bool sbHovered = RegisterInteractive(barX - S(4), barY, barW + S(8), barH, false);
            if (sbHovered && input.pointerClicked) {
                activeDragId     = sbId;
                childDragOffsetY = static_cast<float>(input.pointerPos.y - grabY);
            }
            if (!input.pointerDown && activeDragId == sbId) {
                activeDragId = 0;
            }
            if (activeDragId == sbId && barH > grabH) {
                const int newGrabY   = std::clamp(input.pointerPos.y - static_cast<int>(std::round(childDragOffsetY)), barY, barY + barH - grabH);
                const float newRatio = static_cast<float>(newGrabY - barY) / static_cast<float>(barH - grabH);
                scrollY              = newRatio * static_cast<float>(maxScroll);
                grabY                = newGrabY;
            }

            const Color grabCol = (activeDragId == sbId || sbHovered) ? style.borderFocus : style.scrollbarGrab;
            EmitRoundRectCmd(barX, barY, barW, barH, barW / 2, style.scrollbarBg, style.scrollbarBg);
            EmitRoundRectCmd(barX, grabY, barW, grabH, barW / 2, grabCol, grabCol);
        }

        regionLeft  = cs.savedRegionLeft;
        regionRight = cs.savedRegionRight;
        cursorX     = cs.savedCursorX;
        cursorY     = cs.savedCursorY;
        AdvanceCursor(cs.w, cs.h);
    }

    // --- MODAL, SIDE MENU, TOAST & TOOLTIP ---

    void OpenPopup(std::string_view id) {
        activePopupId  = std::string(id);
        openComboId    = 0;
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

    bool BeginPopupModal(std::string_view id, int customW = 420, int customH = 125) {
        if (activePopupId != id) return false;

        savedModalState = { regionLeft, regionRight, cursorX, cursorY, modalBlocking, sideMenuBlocking };

        const int modalW = std::min(clientW - S(28), S(customW));
        const int modalH = std::min(clientH - S(28), S(customH));
        const int mx     = (clientW - modalW) / 2;
        const int my     = (clientH - modalH) / 2;

        interactiveRects.clear();
        modalBlocking    = false;
        sideMenuBlocking = false;
        inModalRender    = true;

        modalCmds.clear();
        EmitDimOverlayCmd(style.modalDimBg);
        EmitRoundRectCmd(mx + S(3), my + S(4), modalW, modalH, S(style.rounding), Color(10, 10, 14, 220), Color(10, 10, 14, 220));
        EmitRoundRectCmd(mx, my, modalW, modalH, S(style.rounding), style.popupBg, style.checkMark);

        regionLeft  = mx + S(16);
        regionRight = mx + modalW - S(16);
        cursorX     = regionLeft;
        cursorY     = my + S(16);
        return true;
    }

    void EndPopupModal() {
        if (!inModalRender) return;
        inModalRender    = false;
        regionLeft       = savedModalState.regionLeft;
        regionRight      = savedModalState.regionRight;
        cursorX          = savedModalState.cursorX;
        cursorY          = savedModalState.cursorY;
        modalBlocking    = savedModalState.modalBlocking;
        sideMenuBlocking = savedModalState.sideMenuBlocking;
    }

    bool BeginSideMenu(std::string_view id, bool& isOpen, int customW = 285) {
        const uint32_t animId = HashPrefixed("drawer_", id);
        const float slideT    = Animate(animId, 0, isOpen ? 1.0f : 0.0f, 18.0f);

        if (slideT > 0.01f && slideT < 0.99f) {
            sideMenuSliding = true;
        }
        if (!isOpen && slideT <= 0.01f) {
            return false;
        }

        if (isOpen && input.cancelPressed && openComboId == 0 && activePopupId.empty()) {
            isOpen              = false;
            focusedInputId      = 0;
            input.cancelPressed = false;
            if (onShowKeyboard) onShowKeyboard(false);
        }

        savedSideMenuState = { regionLeft, regionRight, cursorX, cursorY, modalBlocking, sideMenuBlocking };

        const int drawerW = std::min(clientW - S(42), S(customW));
        const int offsetX = static_cast<int>(std::round((1.0f - slideT) * drawerW));
        const int dx      = clientW - drawerW + offsetX;
        const int topY    = std::max(0, safeAreaTop);
        const int botY    = clientH - std::max(0, safeAreaBottom);
        const int drawerH = std::max(S(120), botY - topY);

        if (isOpen && slideT > 0.25f && !modalBlocking && openComboId == 0 &&
            input.pointerReleased && !input.draggingScroll && !input.endedAfterDrag &&
            input.pointerDownPos.x >= 0 && input.pointerDownPos.x < dx &&
            input.pointerPos.x >= 0 && input.pointerPos.x < dx) {
            isOpen                = false;
            openComboId           = 0;
            focusedInputId        = 0;
            input.pointerReleased = false;
            input.endedAfterDrag  = false;
            if (onShowKeyboard) onShowKeyboard(false);
        }

        interactiveRects.clear();
        sideMenuBlocking = false;
        inSideMenuRender = true;

        const Color dimCol(style.modalDimBg.r, style.modalDimBg.g, style.modalDimBg.b,
                           static_cast<uint8_t>(style.modalDimBg.a * slideT));

        sideMenuCmds.clear();
        EmitDimOverlayCmd(dimCol);
        EmitRoundRectCmd(dx - S(3), topY, drawerW + S(3), drawerH, 0, Color(8, 6, 8, 190), Color(8, 6, 8, 190));
        EmitRoundRectCmd(dx, topY, drawerW, drawerH, 0, style.popupBg, style.border);
        EmitLineCmd(dx, topY + 1, dx + drawerW, topY + 1, style.borderFocus);

        regionLeft  = dx + S(14);
        regionRight = dx + drawerW - S(14);
        cursorX     = regionLeft;
        cursorY     = topY + S(14);
        return true;
    }

    void EndSideMenu() {
        if (!inSideMenuRender) return;
        inSideMenuRender = false;
        regionLeft       = savedSideMenuState.regionLeft;
        regionRight      = savedSideMenuState.regionRight;
        cursorX          = savedSideMenuState.cursorX;
        cursorY          = savedSideMenuState.cursorY;
        modalBlocking    = savedSideMenuState.modalBlocking;
        sideMenuBlocking = savedSideMenuState.sideMenuBlocking;
    }

    void Toast(std::string_view textUtf8, Color accentColor = Color(0, 0, 0, 0), uint64_t durationMs = 2500) {
        if (textUtf8.empty()) return;
        toastText           = std::string(textUtf8);
        toastColor          = (accentColor.a > 0) ? accentColor : style.accent;
        toastStartTime      = NowMs();
        toastDurationMs     = durationMs;
        hasActiveAnimations = true;
        RequestRedraw(true);
    }

    ContextBase& SetTooltip(std::string_view textUtf8) {
        if (textUtf8.empty() || !IsLastItemHovered()) return *this;
        if (style.touchMode) {
            if (!input.pointerDown || input.draggingScroll) return *this;
            const uint64_t heldMs = NowMs() - pointerDownTimeMs;
            if (heldMs < 450) {
                hasActiveAnimations = true;
                return *this;
            }
            pendingTooltipText = std::string(textUtf8);
            pendingTooltipPos  = { input.pointerPos.x - S(40), input.pointerPos.y - S(44) };
        } else {
            pendingTooltipText = std::string(textUtf8);
            pendingTooltipPos  = { input.pointerPos.x + S(12), input.pointerPos.y - S(26) };
        }
        return *this;
    }

    ContextBase& Tooltip(std::string_view textUtf8) {
        return SetTooltip(textUtf8);
    }

    // --- CICLO DE FRAME UNIFICADO ---

    void BeginFrameCore(int width, int height) {
        clientW = width;
        clientH = height;

        interactiveRects.clear();
        baseCmds.clear();
        panelCmds.clear();
        sideMenuCmds.clear();
        modalCmds.clear();
        comboCmds.clear();
        overlayCmds.clear();
        stringArena.clear();

        pendingTooltipText.clear();
        clipStack.clear();
        childStack.clear();
        panelStack.clear();
        idStack.clear();
        focusOrder.clear();

        hoveredChildId         = 0;
        lastItemActive         = false;
        inputRenderedThisFrame = false;

        const uint64_t now       = NowMs();
        const uint64_t elapsedMs = (lastFrameTimeMs == 0) ? 16ULL : (now - lastFrameTimeMs);
        deltaTime                = (elapsedMs > 100ULL) ? 0.016f : std::min(0.06f, elapsedMs / 1000.0f);
        lastFrameTimeMs          = now;

        widgetCounter        = 0;
        hasActiveAnimations  = false;
        hasBackdropAnimation = false;

        if (input.cancelPressed) {
            if (openComboId != 0) {
                openComboId         = 0;
                input.cancelPressed = false;
            } else if (!activePopupId.empty()) {
                CloseCurrentPopup();
                input.cancelPressed = false;
            }
        }

        const int pad = S(style.windowPadding);
        topStart      = pad;
        if (!style.enableWindowScroll || lastMaxWinScroll <= 0.0f) {
            windowScrollY = 0.0f;
        } else {
            windowScrollY = std::clamp(windowScrollY, 0.0f, lastMaxWinScroll);
        }

        regionLeft  = pad;
        regionRight = clientW - pad;
        cursorX     = regionLeft;
        cursorY     = topStart - static_cast<int>(std::round(windowScrollY));
        colCount    = 1;
        disabledStack.clear();

        modalBlocking    = !activePopupId.empty();
        sideMenuBlocking = false;
        sideMenuSliding  = false;
        inModalRender    = false;
        inSideMenuRender = false;
        if (animValues.size() > 256) animValues.clear();

        if (!input.pointerDown && std::abs(scrollVelocityY) > 12.0f) {
            const float step = scrollVelocityY * deltaTime;
            scrollVelocityY *= std::pow(0.04f, deltaTime);
            hasActiveAnimations = true;
            if (inertiaChildId != 0) {
                const float maxS = childMaxScrollMap.try_emplace(inertiaChildId, 0.0f).first->second;
                float& s         = childScrollMap.try_emplace(inertiaChildId, 0.0f).first->second;
                s                = std::clamp(s + step, 0.0f, std::max(0.0f, maxS));
            } else if (style.enableWindowScroll && lastMaxWinScroll > 0.0f) {
                windowScrollY = std::clamp(windowScrollY + step, 0.0f, lastMaxWinScroll);
            }
        } else if (!input.pointerDown) {
            scrollVelocityY = 0.0f;
        }
    }

    void EndFrameCore() {
        while (!childStack.empty()) EndChild();
        while (!panelStack.empty()) EndPanel();
        while (!clipStack.empty()) PopClip();

        const int bottomSafe    = S(style.windowPadding) + safeAreaBottom;
        const int trailingSpace = (cursorY > topStart) ? S(style.itemSpacingY) : 0;
        const int contentBottom = cursorY - trailingSpace + static_cast<int>(std::round(windowScrollY)) + bottomSafe;
        const int maxWinScroll  = std::max(0, contentBottom - clientH);
        lastMaxWinScroll        = static_cast<float>(maxWinScroll);
        windowScrollY           = std::clamp(windowScrollY, 0.0f, lastMaxWinScroll);

        if (focusedInputId != 0 && !inputRenderedThisFrame) {
            focusedInputId = 0;
            if (onShowKeyboard) onShowKeyboard(false);
        }

        if (!toastText.empty()) {
            const uint64_t elapsed = NowMs() - toastStartTime;
            if (elapsed < toastDurationMs) {
                hasActiveAnimations = true;
                float alpha = 1.0f;
                if (elapsed > toastDurationMs - 400) {
                    alpha = std::clamp(static_cast<float>(toastDurationMs - elapsed) / 400.0f, 0.0f, 1.0f);
                }
                EmitToastToOverlay(toastText, toastColor, alpha);
            } else {
                toastText.clear();
            }
        }

        if (!pendingTooltipText.empty()) {
            EmitTooltipToOverlay(pendingTooltipPos.x, pendingTooltipPos.y, pendingTooltipText);
            pendingTooltipText.clear();
        }

        lastHoveredIndex = GetHoveredRectIndex(input.pointerPos);
        if (input.pointerReleased && style.touchMode) {
            input.pointerPos = { -1, -1 };
        }
        input.ClearPerFrame();
        std::ranges::fill(keyPressed, false);
    }

protected:
    InputState input{};
    std::array<bool, 256> keyDown{};
    std::array<bool, 256> keyPressed{};

    std::vector<Recti>   interactiveRects;
    std::vector<DrawCmd> baseCmds;
    std::vector<DrawCmd> panelCmds;
    std::vector<DrawCmd> sideMenuCmds;
    std::vector<DrawCmd> modalCmds;
    std::vector<DrawCmd> comboCmds;
    std::vector<DrawCmd> overlayCmds;
    std::string          stringArena;

    int      clientW             = 0;
    int      clientH             = 0;
    int      lastHoveredIndex    = -1;
    uint32_t widgetCounter       = 0;
    uint32_t activeDragId        = 0;
    uint32_t activeScrollChildId = 0;
    uint32_t hoveredChildId      = 0;
    uint32_t focusedWidgetId     = 0;
    uint32_t openComboId         = 0;
    uint32_t focusedInputId      = 0;

    std::unordered_map<uint64_t, float> animValues;
    bool     hasActiveAnimations  = false;
    bool     hasBackdropAnimation = false;
    uint64_t lastFrameTimeMs      = 0;
    uint64_t lastRedrawRequestMs  = 0;
    uint64_t pointerDownTimeMs    = 0;
    float    deltaTime            = 0.016f;

    int   cursorX          = 0;
    int   cursorY          = 0;
    int   topStart         = 0;
    int   regionLeft       = 0;
    int   regionRight      = 0;
    int   lastItemTop      = 0;
    int   lastItemBottom   = 0;
    int   lastItemLeft     = 0;
    int   lastItemRight    = 0;
    bool  alignTextToFrame = false;
    bool  lastItemActive   = false;
    float currentFontScale = 1.0f;

    int colCount         = 1;
    int colIndex         = 0;
    int savedRegionLeft  = 0;
    int savedRegionRight = 0;
    int colStartY        = 0;
    int colMaxY          = 0;

    std::vector<bool>     disabledStack;
    std::vector<uint32_t> idStack;
    std::vector<uint32_t> focusOrder;

    struct PanelState {
        int         startY           = 0;
        int         left             = 0;
        int         right            = 0;
        int         savedRegionLeft  = 0;
        int         savedRegionRight = 0;
        uint32_t    cmdInsertIndex   = 0;
        std::string title;
        Color       titleColor{};
    };
    std::vector<PanelState> panelStack;

    struct ChildState {
        uint32_t id               = 0;
        int      x                = 0;
        int      y                = 0;
        int      w                = 0;
        int      h                = 0;
        bool     border           = true;
        int      savedRegionLeft  = 0;
        int      savedRegionRight = 0;
        int      savedCursorX     = 0;
        int      savedCursorY     = 0;
        int      startContentY    = 0;
    };
    std::vector<ChildState>             childStack;
    std::unordered_map<uint32_t, float> childScrollMap;
    std::unordered_map<uint32_t, float> childMaxScrollMap;
    std::unordered_map<uint32_t, bool>  collapsingStateMap;
    std::unordered_map<uint32_t, float> comboScrollMap;
    std::vector<Recti>                  clipStack;

    bool     inputRenderedThisFrame = false;
    size_t   textCursorPos          = 0;
    uint64_t cursorBlinkStart       = 0;
    float    windowScrollY          = 0.0f;
    float    lastMaxWinScroll       = 0.0f;
    float    scrollVelocityY        = 0.0f;
    uint32_t inertiaChildId         = 0;
    float    childDragOffsetY       = 0.0f;

    struct LayerSavedState {
        int  regionLeft       = 0;
        int  regionRight      = 0;
        int  cursorX          = 0;
        int  cursorY          = 0;
        bool modalBlocking    = false;
        bool sideMenuBlocking = false;
    };
    LayerSavedState savedModalState{};
    LayerSavedState savedSideMenuState{};

    std::string activePopupId;
    bool        modalBlocking    = false;
    bool        sideMenuBlocking = false;
    bool        inModalRender    = false;
    bool        inSideMenuRender = false;
    bool        sideMenuSliding  = false;

    std::string pendingTooltipText;
    Vec2i       pendingTooltipPos = { 0, 0 };
    std::string toastText;
    Color       toastColor{};
    uint64_t    toastStartTime  = 0;
    uint64_t    toastDurationMs = 2500;

    struct WrapCacheKey {
        std::string text;
        int         maxLogicalW = 0;
        int         scaleMilli  = 1000;
        bool        bold        = false;

        [[nodiscard]] bool operator==(const WrapCacheKey&) const noexcept = default;
    };

    struct WrapCacheKeyHash {
        [[nodiscard]] size_t operator()(const WrapCacheKey& k) const noexcept {
            size_t h = std::hash<std::string>{}(k.text);
            h ^= (static_cast<size_t>(k.maxLogicalW) << 8) ^
                 (static_cast<size_t>(k.scaleMilli) << 16) ^
                 static_cast<size_t>(k.bold);
            return h;
        }
    };
    std::unordered_map<WrapCacheKey, std::vector<std::string>, WrapCacheKeyHash> wrapTextCache;

    [[nodiscard]] static uint64_t NowMs() noexcept {
        using namespace std::chrono;
        return static_cast<uint64_t>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
    }

    [[nodiscard]] int S(int v) const noexcept {
        return static_cast<int>(std::round(v * dpiScale));
    }

    [[nodiscard]] bool IsDisabled() const noexcept {
        return !disabledStack.empty() && disabledStack.back();
    }

    [[nodiscard]] Color EnsureContrast(Color col) const noexcept {
        if (currentTheme != Theme::LightGlass) return col;
        if (col.Luma() > 135.0f) {
            return Color::Lerp(col, Color(15, 20, 30, col.a), 0.48f);
        }
        return col;
    }

    [[nodiscard]] static constexpr std::string_view StripIdSuffix(std::string_view label) noexcept {
        const size_t pos = label.find("##");
        return (pos == std::string_view::npos) ? label : label.substr(0, pos);
    }

    [[nodiscard]] static uint32_t DecodeUtf8Step(std::string_view s, size_t& i) noexcept {
        auto byteAt = [&](size_t pos) noexcept -> uint32_t {
            return static_cast<uint32_t>(static_cast<unsigned char>(s.at(pos)));
        };
        const uint32_t c0 = byteAt(i);
        if (c0 < 0x80u) { ++i; return c0; }
        if ((c0 & 0xE0u) == 0xC0u && i + 1 < s.size()) {
            const uint32_t cp = ((c0 & 0x1Fu) << 6) | (byteAt(i + 1) & 0x3Fu);
            i += 2; return cp;
        }
        if ((c0 & 0xF0u) == 0xE0u && i + 2 < s.size()) {
            const uint32_t cp = ((c0 & 0x0Fu) << 12) | ((byteAt(i + 1) & 0x3Fu) << 6) | (byteAt(i + 2) & 0x3Fu);
            i += 3; return cp;
        }
        if ((c0 & 0xF8u) == 0xF0u && i + 3 < s.size()) {
            const uint32_t cp = ((c0 & 0x07u) << 18) | ((byteAt(i + 1) & 0x3Fu) << 12) |
                                ((byteAt(i + 2) & 0x3Fu) << 6) | (byteAt(i + 3) & 0x3Fu);
            i += 4; return cp;
        }
        ++i;
        return 0xFFFDu;
    }

    [[nodiscard]] static constexpr size_t CountUtf8Chars(std::string_view s) noexcept {
        size_t count = 0;
        for (const unsigned char c : s) {
            if ((c & 0xC0u) != 0x80u) ++count;
        }
        return count;
    }

    static void PopLastUtf8Char(std::string& s) noexcept {
        while (!s.empty()) {
            const unsigned char c = static_cast<unsigned char>(s.back());
            s.pop_back();
            if ((c & 0xC0u) != 0x80u) break;
        }
    }

    [[nodiscard]] static size_t Utf8CharToByteOffset(std::string_view s, size_t charIndex) noexcept {
        size_t idx = 0;
        size_t pos = 0;
        while (pos < s.size() && idx < charIndex) {
            ++pos;
            while (pos < s.size() && (static_cast<unsigned char>(s.at(pos)) & 0xC0u) == 0x80u) {
                ++pos;
            }
            ++idx;
        }
        return pos;
    }

    [[nodiscard]] uint32_t HashString(std::string_view str) const noexcept {
        uint32_t h = idStack.empty() ? 2166136261u : idStack.back();
        for (const unsigned char c : str) {
            h ^= static_cast<uint32_t>(c);
            h *= 16777619u;
        }
        return (h == 0u) ? 1u : h;
    }

    [[nodiscard]] uint32_t HashPrefixed(std::string_view prefix, std::string_view label) const noexcept {
        uint32_t h = idStack.empty() ? 2166136261u : idStack.back();
        for (const unsigned char c : prefix) {
            h ^= static_cast<uint32_t>(c);
            h *= 16777619u;
        }
        for (const unsigned char c : label) {
            h ^= static_cast<uint32_t>(c);
            h *= 16777619u;
        }
        return (h == 0u) ? 1u : h;
    }

    [[nodiscard]] uint32_t MakeWidgetId(std::string_view tag) noexcept {
        const uint32_t idx = ++widgetCounter;
        uint32_t h = idStack.empty() ? 2166136261u : idStack.back();
        for (const unsigned char c : tag) {
            h ^= static_cast<uint32_t>(c);
            h *= 16777619u;
        }
        h ^= idx;
        h *= 16777619u;
        return (h == 0u) ? 1u : h;
    }

    [[nodiscard]] static constexpr uint64_t MakeAnimChannel(uint32_t widgetId, uint32_t subChannel) noexcept {
        return (static_cast<uint64_t>(widgetId) << 32) | static_cast<uint64_t>(subChannel);
    }

    float Animate(uint32_t widgetId, uint32_t subChannel, float target, float speed = 15.0f) {
        const uint64_t key = MakeAnimChannel(widgetId, subChannel);
        auto it            = animValues.find(key);
        float current      = (it != animValues.end()) ? it->second : 0.0f;
        const float diff   = target - current;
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
        animValues.insert_or_assign(key, current);
        return current;
    }

    const std::vector<std::string>& WrapTextCached(std::string_view disp, int availLogicalW, bool bold, float fontScale = 1.0f) {
        availLogicalW        = std::max(24, availLogicalW);
        const int scaleMilli = static_cast<int>(std::round(fontScale * 1000.0f));
        WrapCacheKey key{ std::string(disp), availLogicalW, scaleMilli, bold };
        if (const auto it = wrapTextCache.find(key); it != wrapTextCache.end()) return it->second;
        if (wrapTextCache.size() > 256) wrapTextCache.clear();

        auto measureLogical = [&](std::string_view sv) -> int {
            const int px = CalcTextWidthRaw(sv, bold, fontScale);
            return (dpiScale > 0.0f) ? static_cast<int>(std::ceil(px / dpiScale)) : px;
        };

        std::vector<std::string> outLines;
        if (disp.empty()) {
            outLines.emplace_back("");
            return wrapTextCache.emplace(std::move(key), std::move(outLines)).first->second;
        }

        size_t pos = 0;
        while (pos <= disp.size()) {
            const size_t nextNl        = disp.find('\n', pos);
            std::string_view paragraph = (nextNl == std::string_view::npos) ? disp.substr(pos) : disp.substr(pos, nextNl - pos);
            if (!paragraph.empty() && paragraph.back() == '\r') paragraph.remove_suffix(1);

            if (paragraph.empty()) {
                outLines.emplace_back("");
            } else {
                std::string currentLine;
                size_t wStart = 0;
                while (wStart < paragraph.size()) {
                    const size_t wEnd      = paragraph.find_first_of(" /\\", wStart);
                    std::string_view token = (wEnd == std::string_view::npos)
                        ? paragraph.substr(wStart)
                        : paragraph.substr(wStart, wEnd - wStart + 1);

                    std::string candidate = currentLine;
                    candidate.append(token);
                    if (!currentLine.empty() && measureLogical(candidate) > availLogicalW) {
                        while (!currentLine.empty() && currentLine.back() == ' ') currentLine.pop_back();
                        outLines.push_back(std::move(currentLine));
                        currentLine = std::string(token);
                        while (!currentLine.empty() && currentLine.front() == ' ') currentLine.erase(0, 1);
                    } else {
                        currentLine = std::move(candidate);
                    }

                    while (measureLogical(currentLine) > availLogicalW && currentLine.size() > 1) {
                        size_t cut = currentLine.size() - 1;
                        while (cut > 1 && (static_cast<unsigned char>(currentLine.at(cut)) & 0xC0u) == 0x80u) --cut;
                        while (cut > 1 && measureLogical(std::string_view(currentLine).substr(0, cut)) > availLogicalW) {
                            --cut;
                            while (cut > 1 && (static_cast<unsigned char>(currentLine.at(cut)) & 0xC0u) == 0x80u) --cut;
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

    [[nodiscard]] bool IsPointerInRect(int x, int y, int w, int h) const noexcept {
        return (input.pointerPos.x >= x && input.pointerPos.x <= x + w &&
                input.pointerPos.y >= y && input.pointerPos.y <= y + h);
    }

    [[nodiscard]] bool IsInsideActiveClip(int x, int y, int w, int h) const noexcept {
        if (clipStack.empty()) return true;
        const Recti& c = clipStack.back();
        return (x + w > c.left && x < c.right && y + h > c.top && y < c.bottom);
    }

    bool RegisterInteractive(int x, int y, int w, int h, bool disabled) {
        if (disabled || modalBlocking || sideMenuBlocking || openComboId != 0 || !IsInsideActiveClip(x, y, w, h)) {
            return false;
        }
        interactiveRects.push_back({ x, y, x + w, y + h });
        return IsPointerInRect(x, y, w, h);
    }

    [[nodiscard]] int GetHoveredRectIndex(Vec2i pt) const noexcept {
        auto indices = std::views::iota(size_t{0}, interactiveRects.size());
        const auto it = std::ranges::find_if(indices, [&](size_t idx) noexcept {
            return interactiveRects.at(idx).Contains(pt);
        });
        return (it != indices.end()) ? static_cast<int>(*it) : -1;
    }

    void AdvanceCursor(int itemW, int itemH) noexcept {
        lastItemLeft   = cursorX;
        lastItemTop    = cursorY;
        lastItemRight  = cursorX + itemW;
        lastItemBottom = cursorY + itemH;
        cursorX        = regionLeft;
        cursorY       += itemH + S(style.itemSpacingY);
        if (colCount > 1) colMaxY = std::max(colMaxY, cursorY);
    }

    void UpdateColumnBounds() noexcept {
        const int totalW = savedRegionRight - savedRegionLeft;
        const int colW   = totalW / colCount;
        regionLeft       = savedRegionLeft + colIndex * colW;
        regionRight      = regionLeft + colW - S(6);
        cursorX          = regionLeft;
    }

    [[nodiscard]] std::vector<DrawCmd>& ActiveDrawList() noexcept {
        if (inModalRender) return modalCmds;
        if (inSideMenuRender) return sideMenuCmds;
        if (!panelStack.empty()) return panelCmds;
        return baseCmds;
    }

    [[nodiscard]] std::string_view ResolveCmdString(const DrawCmd& cmd) const noexcept {
        if (cmd.strLen == 0 || static_cast<size_t>(cmd.strOffset) + cmd.strLen > stringArena.size()) {
            return {};
        }
        return std::string_view(stringArena).substr(cmd.strOffset, cmd.strLen);
    }

    void PushClip(int x, int y, int w, int h) {
        Recti r = { x, y, x + w, y + h };
        if (!clipStack.empty()) {
            const Recti& prev = clipStack.back();
            r.left            = std::max(r.left, prev.left);
            r.top             = std::max(r.top, prev.top);
            r.right           = std::max(r.left, std::min(r.right, prev.right));
            r.bottom          = std::max(r.top, std::min(r.bottom, prev.bottom));
        }
        clipStack.push_back(r);
        DrawCmd cmd{};
        cmd.op = DrawOp::PushClip;
        cmd.x  = r.left;
        cmd.y  = r.top;
        cmd.w  = r.Width();
        cmd.h  = r.Height();
        ActiveDrawList().push_back(cmd);
    }

    void PopClip() {
        if (clipStack.empty()) return;
        clipStack.pop_back();
        DrawCmd cmd{};
        cmd.op = DrawOp::PopClip;
        ActiveDrawList().push_back(cmd);
    }

    void EmitRoundRectCmd(int x, int y, int w, int h, int radius, Color fill, Color border, std::vector<DrawCmd>* target = nullptr) {
        DrawCmd cmd{};
        cmd.op = DrawOp::RoundRect; cmd.x = x; cmd.y = y; cmd.w = w; cmd.h = h;
        cmd.radius = radius; cmd.col1 = fill; cmd.col2 = border;
        (target ? *target : ActiveDrawList()).push_back(cmd);
    }

    void EmitMeshRectCmd(int x, int y, int w, int h, int radius, Color c1, Color c2, Color rim, std::vector<DrawCmd>* target = nullptr) {
        DrawCmd cmd{};
        cmd.op = DrawOp::MeshRect; cmd.x = x; cmd.y = y; cmd.w = w; cmd.h = h;
        cmd.radius = radius; cmd.col1 = c1; cmd.col2 = c2; cmd.col3 = rim;
        (target ? *target : ActiveDrawList()).push_back(cmd);
    }

    void EmitLineCmd(int x1, int y1, int x2, int y2, Color col, std::vector<DrawCmd>* target = nullptr) {
        DrawCmd cmd{};
        cmd.op = DrawOp::Line; cmd.x = x1; cmd.y = y1; cmd.w = x2; cmd.h = y2; cmd.col1 = col;
        (target ? *target : ActiveDrawList()).push_back(cmd);
    }

    void EmitCheckmarkCmd(int x, int y, int boxSz, Color bgCol, Color chkCol) {
        DrawCmd cmd{};
        cmd.op = DrawOp::Checkmark; cmd.x = x; cmd.y = y; cmd.w = boxSz; cmd.h = boxSz;
        cmd.col1 = bgCol; cmd.col2 = chkCol;
        ActiveDrawList().push_back(cmd);
    }

    void EmitComboArrowCmd(int x, int y, int w, int h, bool isOpen, Color col) {
        DrawCmd cmd{};
        cmd.op = DrawOp::ComboArrow; cmd.x = x; cmd.y = y; cmd.w = w; cmd.h = h;
        cmd.col1 = col; cmd.flag = isOpen;
        ActiveDrawList().push_back(cmd);
    }

    void EmitDimOverlayCmd(Color dimCol) {
        DrawCmd cmd{};
        cmd.op = DrawOp::DimOverlay; cmd.w = clientW; cmd.h = clientH; cmd.col1 = dimCol;
        ActiveDrawList().push_back(cmd);
    }

    void EmitTextCmd(int x, int y, int w, int h, std::string_view textUtf8, Color col,
                     bool bold, TextAlign align, float fontScale = 1.0f, std::vector<DrawCmd>* target = nullptr) {
        if (textUtf8.empty() || w <= 0) return;
        const uint32_t offset = static_cast<uint32_t>(stringArena.size());
        const uint32_t len    = static_cast<uint32_t>(textUtf8.size());
        stringArena.append(textUtf8);

        DrawCmd cmd{};
        cmd.op = DrawOp::Text; cmd.x = x; cmd.y = y; cmd.w = w; cmd.h = h;
        cmd.col1 = col; cmd.strOffset = offset; cmd.strLen = len;
        cmd.fontScale = fontScale; cmd.align = align; cmd.bold = bold;
        (target ? *target : ActiveDrawList()).push_back(cmd);
    }

    void EmitToastToOverlay(std::string_view textUtf8, Color accent, float alpha) {
        const int padX  = S(14);
        const int textW = CalcTextWidthRaw(textUtf8, true, 1.0f);
        const int boxW  = std::min(clientW - S(24), textW + padX * 2);
        const int boxH  = S(32);
        const int bx    = style.touchMode ? ((clientW - boxW) / 2) : (clientW - boxW - S(14));
        const int by    = style.touchMode ? std::max(S(14), safeAreaTop + S(8)) : (clientH - boxH - S(14));

        const Color bg  = style.popupBg.WithAlpha(static_cast<uint8_t>(248 * alpha));
        const Color bdr = accent.WithAlpha(static_cast<uint8_t>(235 * alpha));
        const Color txt = style.text.WithAlpha(static_cast<uint8_t>(255 * alpha));

        EmitRoundRectCmd(bx, by, boxW, boxH, style.touchMode ? (boxH / 2) : S(style.rounding), bg, bdr, &overlayCmds);
        EmitTextCmd(bx + padX, by, std::max(0, boxW - padX * 2), boxH, textUtf8, txt, true, TextAlign::Center, 1.0f, &overlayCmds);
    }

    void EmitTooltipToOverlay(int x, int y, std::string_view textUtf8) {
        const int padX    = S(8);
        const int textW   = CalcTextWidthRaw(textUtf8, false, 1.0f);
        const int boxW    = textW + padX * 2;
        const int boxH    = S(24);
        const int topSafe = std::max(S(4), safeAreaTop);

        if (x + boxW > clientW - S(4)) x = clientW - boxW - S(4);
        if (x < S(4)) x = S(4);
        if (y < topSafe) y = input.pointerPos.y + S(18);

        const Color tipTextCol = (currentTheme == Theme::LightGlass) ? Color(246, 243, 244, 255) : style.text;
        EmitRoundRectCmd(x, y, boxW, boxH, S(4), style.tooltipBg, style.border, &overlayCmds);
        EmitTextCmd(x + padX, y, textW, boxH, textUtf8, tipTextCol, false, TextAlign::Left, 1.0f, &overlayCmds);
    }
};

} // namespace KiraThorneUI
