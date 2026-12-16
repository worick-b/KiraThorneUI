// ============================================================================
// Worick B. UIKit — types.hpp
// Core Types, Geometry, Color Packing & Unified Themes (C++20)
// ============================================================================
#pragma once

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <compare>
#include <concepts>
#include <cstdint>
#include <iterator>
#include <string>
#include <string_view>

namespace KiraThorneUI {

struct Vec2i {
    int x = 0;
    int y = 0;

    [[nodiscard]] constexpr bool operator==(const Vec2i&) const noexcept = default;
};

struct Recti {
    int left   = 0;
    int top    = 0;
    int right  = 0;
    int bottom = 0;

    [[nodiscard]] constexpr bool operator==(const Recti&) const noexcept = default;

    [[nodiscard]] constexpr int Width() const noexcept {
        return (right > left) ? (right - left) : 0;
    }

    [[nodiscard]] constexpr int Height() const noexcept {
        return (bottom > top) ? (bottom - top) : 0;
    }

    [[nodiscard]] constexpr bool Contains(Vec2i pt) const noexcept {
        return pt.x >= left && pt.x <= right && pt.y >= top && pt.y <= bottom;
    }

    [[nodiscard]] constexpr bool Intersects(const Recti& other) const noexcept {
        return right > other.left && left < other.right &&
               bottom > other.top && top < other.bottom;
    }
};

struct Color {
    uint8_t r = 255;
    uint8_t g = 255;
    uint8_t b = 255;
    uint8_t a = 255;

    constexpr Color() noexcept = default;
    constexpr Color(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255) noexcept
        : r(red), g(green), b(blue), a(alpha) {}

    [[nodiscard]] constexpr bool operator==(const Color&) const noexcept = default;

    [[nodiscard]] constexpr Color WithAlpha(uint8_t newAlpha) const noexcept {
        return Color(r, g, b, newAlpha);
    }

    [[nodiscard]] constexpr Color ScaleAlpha(float factor) const noexcept {
        const float clamped = std::clamp(factor, 0.0f, 1.0f);
        return Color(r, g, b, static_cast<uint8_t>(a * clamped + 0.5f));
    }

    [[nodiscard]] constexpr uint32_t PackARGB() const noexcept {
        return (static_cast<uint32_t>(a) << 24) |
               (static_cast<uint32_t>(r) << 16) |
               (static_cast<uint32_t>(g) << 8)  |
               static_cast<uint32_t>(b);
    }

    [[nodiscard]] constexpr uint32_t PackABGR() const noexcept {
        return (static_cast<uint32_t>(a) << 24) |
               (static_cast<uint32_t>(b) << 16) |
               (static_cast<uint32_t>(g) << 8)  |
               static_cast<uint32_t>(r);
    }

    [[nodiscard]] static uint8_t SrgbToLinearByte(uint8_t c) noexcept {
        const float s   = static_cast<float>(c) / 255.0f;
        const float lin = (s <= 0.04045f)
            ? (s / 12.92f)
            : std::pow((s + 0.055f) / 1.055f, 2.4f);
        return static_cast<uint8_t>(std::clamp(std::round(lin * 255.0f), 0.0f, 255.0f));
    }

    [[nodiscard]] uint32_t PackLinearABGR() const noexcept {
        return (static_cast<uint32_t>(a) << 24) |
               (static_cast<uint32_t>(SrgbToLinearByte(b)) << 16) |
               (static_cast<uint32_t>(SrgbToLinearByte(g)) << 8)  |
               static_cast<uint32_t>(SrgbToLinearByte(r));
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

    [[nodiscard]] constexpr float Luma() const noexcept {
        return 0.299f * static_cast<float>(r) +
               0.587f * static_cast<float>(g) +
               0.114f * static_cast<float>(b);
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
    // Superfícies & Contêineres
    Color windowBg{};
    Color panelBg{};
    Color childBg{};
    Color popupBg{};
    Color tooltipBg{};
    Color modalDimBg{};

    // Bordas & Tipografia
    Color border{};
    Color borderFocus{};
    Color text{};
    Color textDim{};

    // Controles & Interação
    Color frameBg{};
    Color frameHover{};
    Color checkMark{};
    Color sliderGrab{};
    Color button{};
    Color buttonGradEnd{};
    Color buttonHover{};
    Color buttonActive{};
    Color toggleActive{};
    Color toggleHover{};
    Color separator{};
    Color disabledBg{};
    Color disabledText{};
    Color scrollbarBg{};
    Color scrollbarGrab{};
    Color secondaryBtn{};
    Color secondaryBtnHover{};

    // Semântica & Destaque
    Color success           = Color(129, 199, 132, 255);
    Color warning           = Color(235, 185, 110, 255);
    Color danger            = Color(235, 75, 95, 255);
    Color accent{};

    // Rim metálico dos botões & Backdrop animado
    Color buttonRimTop{};
    Color buttonRimBot{};
    Color backdropTop{};
    Color backdropBot{};
    Color backdropOrb1{};
    Color backdropOrb2{};
    Color backdropOrb3{};

    // Métricas & Comportamento
    int   windowPadding      = 16;
    int   framePaddingX      = 10;
    int   framePaddingY      = 6;
    int   itemSpacingX       = 10;
    int   itemSpacingY       = 8;
    int   rounding           = 8;
    int   controlHeight      = 30;
    int   rowHeight          = 38;
    int   comboMaxVisible    = 7;
    int   animFps            = 30;
    int   backdropFps        = 15;
    bool  touchMode          = false;
    bool  enableWindowScroll = false;
    bool  enableBackdropAnim = true;

    constexpr void ApplyTouchMetrics() noexcept {
        touchMode          = true;
        enableWindowScroll = true;
        windowPadding      = 10;
        framePaddingY      = 7;
        itemSpacingX       = 8;
        controlHeight      = 38;
        rowHeight          = 46;
    }
};

[[nodiscard]] constexpr std::string_view GetThemeName(Theme theme) noexcept {
    using enum Theme;
    switch (theme) {
        case CyberPurple: return "Cyber Purple";
        case VelvetRose:  return "Velvet Rose";
        case LightGlass:  return "Light Glass";
        default:          return "Silver Fang";
    }
}

[[nodiscard]] constexpr Style MakeThemeStyle(Theme theme, bool touchMetrics = false) noexcept {
    using enum Theme;
    Style s{};

    // Transparências padronizadas para todos os temas escuros
    constexpr uint8_t kPanelAlpha  = 160;
    constexpr uint8_t kChildAlpha  = 145;
    constexpr uint8_t kPopupAlpha  = 200;
    constexpr uint8_t kOrb1Alpha   = 110;
    constexpr uint8_t kOrb2Alpha   = 95;
    constexpr uint8_t kOrb3Alpha   = 55;
    constexpr uint8_t kRimTopAlpha = 145;
    constexpr uint8_t kRimBotAlpha = 35;

    switch (theme) {
        case CyberPurple:
            s.windowBg          = Color(13, 15, 22, 255);
            s.panelBg           = Color(24, 26, 38, kPanelAlpha);
            s.childBg           = Color(19, 21, 31, kChildAlpha);
            s.popupBg           = Color(26, 28, 42, kPopupAlpha);
            s.tooltipBg         = Color(20, 22, 34, 248);
            s.modalDimBg        = Color(7, 8, 14, 200);
            s.border            = Color(165, 125, 225, 140);
            s.borderFocus       = Color(208, 148, 245, 255);
            s.text              = Color(244, 242, 250, 255);
            s.textDim           = Color(172, 164, 196, 255);
            s.frameBg           = Color(32, 35, 50, 175);
            s.frameHover        = Color(48, 52, 74, 215);
            s.checkMark         = Color(214, 154, 248, 255);
            s.sliderGrab        = Color(186, 104, 228, 255);
            s.button            = Color(142, 44, 205, 240);
            s.buttonGradEnd     = Color(86, 20, 148, 250);
            s.buttonHover       = Color(164, 62, 224, 255);
            s.buttonActive      = Color(102, 26, 165, 255);
            s.toggleActive      = Color(148, 48, 210, 245);
            s.toggleHover       = Color(172, 68, 232, 255);
            s.separator         = Color(186, 145, 240, 45);
            s.disabledBg        = Color(26, 24, 36, 150);
            s.disabledText      = Color(112, 106, 132, 255);
            s.scrollbarBg       = Color(20, 22, 34, 175);
            s.scrollbarGrab     = Color(176, 130, 235, 155);
            s.secondaryBtn      = Color(38, 42, 62, 240);
            s.secondaryBtnHover = Color(54, 60, 86, 250);
            s.warning           = Color(255, 213, 79, 255);
            s.danger            = Color(239, 110, 130, 255);
            s.accent            = Color(214, 154, 248, 255);
            s.buttonRimTop      = Color(218, 165, 255, kRimTopAlpha);
            s.buttonRimBot      = Color(218, 165, 255, kRimBotAlpha);
            s.backdropTop       = Color(13, 14, 22, 255);
            s.backdropBot       = Color(28, 14, 52, 255);
            s.backdropOrb1      = Color(185, 110, 235, kOrb1Alpha);
            s.backdropOrb2      = Color(130, 95, 220, kOrb2Alpha);
            s.backdropOrb3      = Color(110, 140, 230, kOrb3Alpha);
            break;

        case VelvetRose:
            s.windowBg          = Color(28, 12, 22, 255);
            s.panelBg           = Color(48, 20, 36, kPanelAlpha);
            s.childBg           = Color(38, 16, 29, kChildAlpha);
            s.popupBg           = Color(44, 18, 34, kPopupAlpha);
            s.tooltipBg         = Color(36, 14, 28, 248);
            s.modalDimBg        = Color(14, 5, 10, 200);
            s.border            = Color(248, 175, 198, 160);
            s.borderFocus       = Color(255, 205, 220, 255);
            s.text              = Color(255, 244, 248, 255);
            s.textDim           = Color(218, 176, 194, 255);
            s.frameBg           = Color(64, 26, 48, 175);
            s.frameHover        = Color(92, 38, 68, 215);
            s.checkMark         = Color(255, 150, 188, 255);
            s.sliderGrab        = Color(242, 126, 168, 255);
            s.button            = Color(224, 92, 144, 240);
            s.buttonGradEnd     = Color(148, 44, 92, 250);
            s.buttonHover       = Color(242, 112, 162, 255);
            s.buttonActive      = Color(178, 58, 108, 255);
            s.toggleActive      = Color(228, 98, 148, 245);
            s.toggleHover       = Color(246, 118, 168, 255);
            s.separator         = Color(248, 175, 198, 48);
            s.disabledBg        = Color(44, 22, 34, 150);
            s.disabledText      = Color(146, 106, 124, 255);
            s.scrollbarBg       = Color(40, 16, 30, 175);
            s.scrollbarGrab     = Color(248, 165, 195, 160);
            s.secondaryBtn      = Color(74, 30, 54, 240);
            s.secondaryBtnHover = Color(102, 42, 74, 250);
            s.accent            = Color(255, 182, 206, 255);
            s.buttonRimTop      = Color(255, 195, 218, kRimTopAlpha);
            s.buttonRimBot      = Color(255, 195, 218, kRimBotAlpha);
            s.backdropTop       = Color(32, 11, 24, 255);
            s.backdropBot       = Color(68, 22, 48, 255);
            s.backdropOrb1      = Color(245, 115, 165, kOrb1Alpha);
            s.backdropOrb2      = Color(210, 75, 135, kOrb2Alpha);
            s.backdropOrb3      = Color(255, 195, 215, kOrb3Alpha);
            break;
        case LightGlass:
            s.windowBg          = Color(224, 232, 244, 255);
            s.panelBg           = Color(250, 252, 255, kPanelAlpha); // Agora translúcido como os outros (160)
            s.childBg           = Color(242, 246, 252, kChildAlpha); // Vidro claro (145)
            s.popupBg           = Color(214, 226, 246, kPopupAlpha); // Azul-gelo vidro
            s.tooltipBg         = Color(32, 38, 50, 245);
            s.modalDimBg        = Color(20, 26, 38, 120);
            s.border            = Color(172, 186, 208, 195);
            s.borderFocus       = Color(45, 110, 215, 255);
            s.text              = Color(24, 30, 42, 255);
            s.textDim           = Color(88, 100, 122, 255);
            s.frameBg           = Color(224, 230, 240, 210);
            s.frameHover        = Color(212, 220, 234, 235);
            s.checkMark         = Color(45, 110, 215, 255);
            s.sliderGrab        = Color(45, 110, 215, 255);
            s.button            = Color(56, 122, 226, 245);
            s.buttonGradEnd     = Color(36, 94, 196, 250);
            s.buttonHover       = Color(72, 136, 236, 255);
            s.buttonActive      = Color(30, 82, 176, 255);
            s.toggleActive      = Color(48, 118, 224, 245);
            s.toggleHover       = Color(66, 134, 238, 255);
            s.separator         = Color(175, 186, 204, 95);
            s.disabledBg        = Color(222, 228, 236, 180);
            s.disabledText      = Color(145, 155, 172, 255);
            s.scrollbarBg       = Color(222, 228, 238, 180);
            s.scrollbarGrab     = Color(162, 174, 194, 220);
            s.secondaryBtn      = Color(194, 208, 232, 240);
            s.secondaryBtnHover = Color(200, 210, 226, 250);
            s.success           = Color(34, 138, 68, 255);
            s.warning           = Color(190, 118, 12, 255);
            s.danger            = Color(204, 52, 58, 255);
            s.accent            = Color(38, 102, 204, 255);
            s.buttonRimTop      = Color(255, 255, 255, 110);
            s.buttonRimBot      = Color(255, 255, 255, 25);
            s.backdropTop       = Color(216, 226, 242, 255);         // Azul gelo suave (topo)
            s.backdropBot       = Color(194, 210, 236, 255);         // Azul vidro mais profundo (base)
            s.backdropOrb1      = Color(90, 155, 245, kOrb1Alpha);   // Orb azul safira vivo
            s.backdropOrb2      = Color(135, 125, 240, kOrb2Alpha);  // Orb lavanda/anil
            s.backdropOrb3      = Color(75, 195, 235, kOrb3Alpha);   // Orb ciano cristalino
            break;

        case SilverFang:
        default:
            s.windowBg          = Color(18, 20, 25, 255);
            s.panelBg           = Color(26, 29, 36, kPanelAlpha);
            s.childBg           = Color(20, 23, 29, kChildAlpha);
            s.popupBg           = Color(24, 26, 32, kPopupAlpha);
            s.tooltipBg         = Color(18, 20, 25, 248);
            s.modalDimBg        = Color(6, 7, 10, 200);
            s.border            = Color(196, 200, 208, 145);
            s.borderFocus       = Color(228, 232, 240, 255);
            s.text              = Color(244, 244, 248, 255);
            s.textDim           = Color(162, 166, 176, 255);
            s.frameBg           = Color(32, 35, 42, 175);
            s.frameHover        = Color(46, 50, 60, 215);
            s.checkMark         = Color(214, 36, 62, 255);
            s.sliderGrab        = Color(184, 26, 50, 255);
            s.button            = Color(148, 18, 38, 240);
            s.buttonGradEnd     = Color(74, 8, 18, 250);
            s.buttonHover       = Color(184, 26, 50, 255);
            s.buttonActive      = Color(108, 12, 26, 255);
            s.toggleActive      = Color(156, 20, 42, 245);
            s.toggleHover       = Color(192, 28, 54, 255);
            s.separator         = Color(196, 200, 208, 45);
            s.disabledBg        = Color(26, 28, 34, 150);
            s.disabledText      = Color(106, 110, 120, 255);
            s.scrollbarBg       = Color(20, 22, 28, 175);
            s.scrollbarGrab     = Color(196, 200, 208, 145);
            s.secondaryBtn      = Color(38, 42, 50, 240);
            s.secondaryBtnHover = Color(54, 60, 72, 250);
            s.accent            = Color(196, 200, 208, 255);
            s.buttonRimTop      = Color(246, 208, 120, kRimTopAlpha);
            s.buttonRimBot      = Color(246, 208, 120, kRimBotAlpha);
            s.backdropTop       = Color(24, 27, 34, 255);            // Prata aço mais claro
            s.backdropBot       = Color(52, 58, 70, 255);            // Prata metálico visível
            s.backdropOrb1      = Color(235, 32, 68, kOrb1Alpha);           // Rubi intenso (brilha como o CyberPurple)
            s.backdropOrb2      = Color(195, 22, 54, kOrb2Alpha);           // Carmesim vivo
            s.backdropOrb3      = Color(220, 226, 238, kOrb3Alpha);          // Reflexo prata claro
            break;
    }

    if (touchMetrics) {
        s.ApplyTouchMetrics();
    }
    return s;
}

// ============================================================================
// Lightweight Helpers (Replace <format> without bloating the binary)
// ============================================================================

template<std::integral T>
[[nodiscard]] inline std::string FmtInt(std::string_view prefix, T value, std::string_view suffix = "") {
    std::array<char, 32> buf{};
    const auto [ptr, ec] = std::to_chars(buf.data(), std::next(buf.data(), static_cast<ptrdiff_t>(buf.size())), value);
    std::string out;
    const size_t numLen = (ec == std::errc{}) ? static_cast<size_t>(std::distance(buf.data(), ptr)) : 0u;
    out.reserve(prefix.size() + numLen + suffix.size());
    out.append(prefix);
    if (numLen > 0u) {
        out.append(buf.data(), numLen);
    }
    out.append(suffix);
    return out;
}

[[nodiscard]] inline std::string FmtFloat(std::string_view prefix, float value, int precision = 1, std::string_view suffix = "") {
    std::array<char, 48> buf{};
    const auto [ptr, ec] = std::to_chars(buf.data(), std::next(buf.data(), static_cast<ptrdiff_t>(buf.size())),
                                         value, std::chars_format::fixed, std::clamp(precision, 0, 6));
    std::string out;
    const size_t numLen = (ec == std::errc{}) ? static_cast<size_t>(std::distance(buf.data(), ptr)) : 0u;
    out.reserve(prefix.size() + numLen + suffix.size());
    out.append(prefix);
    if (numLen > 0u) {
        out.append(buf.data(), numLen);
    }
    out.append(suffix);
    return out;
}

template<typename... Views>
    requires (std::convertible_to<Views, std::string_view> && ...)
[[nodiscard]] inline std::string JoinStr(const Views&... parts) {
    std::string out;
    const size_t totalSize = (std::string_view(parts).size() + ... + 0u);
    out.reserve(totalSize);
    (out.append(std::string_view(parts)), ...);
    return out;
}

} // namespace KiraThorneUI

namespace KTUI = KiraThorneUI;
