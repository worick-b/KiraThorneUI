// ============================================================================
// Worick B. UIKit — include/ktui/font_gdi.hpp
// GDI Bitmap Font Atlas Generator for Vulkan / Instanced HUD Backend (C++20)
// ============================================================================
#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <memory>
#include <ranges>
#include <span>
#include <type_traits>
#include <unordered_map>
#include <vector>

#include "backend_vulkan_instanced.hpp"

namespace KiraThorneUI {

class FontAtlasBuilderGDI {
public:
    [[nodiscard]] static std::vector<uint8_t> BuildR8(
        Context& ui, int& outW, int& outH, std::span<const uint32_t> extraCodepoints = {}) {
        outW = extraCodepoints.empty() ? 512 : 1024;
        outH = extraCodepoints.empty() ? 512 : 1024;
        std::vector<uint8_t> pixels(static_cast<size_t>(outW * outH), 0);
        std::unordered_map<uint32_t, GlyphInfo> map;

        auto dcDel  = [](HDC h) noexcept { if (h) DeleteDC(h); };
        auto objDel = [](HGDIOBJ h) noexcept { if (h) DeleteObject(h); };
        std::unique_ptr<std::remove_pointer_t<HDC>, decltype(dcDel)> dc(CreateCompatibleDC(nullptr), dcDel);
        if (!dc) return pixels;

        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize     = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth    = outW;
        bmi.bmiHeader.biHeight   = -outH;
        bmi.bmiHeader.biPlanes   = 1;
        bmi.bmiHeader.biBitCount = 32;

        void* bits = nullptr;
        std::unique_ptr<std::remove_pointer_t<HBITMAP>, decltype(objDel)> bm(
            CreateDIBSection(dc.get(), &bmi, DIB_RGB_COLORS, &bits, nullptr, 0), objDel);
        if (!bm || !bits) return pixels;

        const int fontPx = -static_cast<int>(std::round(13.5f * ui.dpiScale));
        HGDIOBJ oldBm    = SelectObject(dc.get(), bm.get());
        std::unique_ptr<std::remove_pointer_t<HFONT>, decltype(objDel)> font(
            CreateFontW(fontPx, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                        OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                        DEFAULT_PITCH | FF_SWISS, L"Segoe UI"), objDel);
        HGDIOBJ oldFont = SelectObject(dc.get(), font.get());
        SetBkMode(dc.get(), TRANSPARENT);
        SetTextColor(dc.get(), RGB(255, 255, 255));

        TEXTMETRICW tm{};
        GetTextMetricsW(dc.get(), &tm);
        const int glyphH = static_cast<int>(tm.tmHeight);

        int penX = 3;
        int penY = 3;

        auto rasterizeCodepoint = [&](uint32_t cp) {
            if (cp > 0xFFFFu || map.contains(cp)) return;
            const wchar_t ch = static_cast<wchar_t>(cp);
            ABC abc{};
            if (!GetCharABCWidthsW(dc.get(), cp, cp, &abc)) {
                SIZE sz{};
                GetTextExtentPoint32W(dc.get(), &ch, 1, &sz);
                abc.abcA = 0;
                abc.abcB = static_cast<UINT>(sz.cx);
                abc.abcC = 0;
            }

            constexpr int pad = 2;
            const int boxW    = static_cast<int>(abc.abcB) + pad * 2;
            if (penX + boxW + 3 >= outW) {
                penX = 3;
                penY += glyphH + 4;
            }
            if (penY + glyphH + 3 >= outH) return;

            TextOutW(dc.get(), penX + pad - abc.abcA, penY, &ch, 1);

            GlyphInfo g{};
            g.u0      = static_cast<float>(penX) / outW;
            g.v0      = static_cast<float>(penY) / outH;
            g.u1      = static_cast<float>(penX + boxW) / outW;
            g.v1      = static_cast<float>(penY + glyphH) / outH;
            g.w       = static_cast<float>(boxW);
            g.h       = static_cast<float>(glyphH);
            g.xOff    = static_cast<float>(abc.abcA - pad);
            g.advance = static_cast<float>(abc.abcA + static_cast<int>(abc.abcB) + abc.abcC);
            map.insert_or_assign(cp, g);

            penX += boxW + 3;
        };

        std::ranges::for_each(std::views::iota(32u, 256u), rasterizeCodepoint);
        std::ranges::for_each(extraCodepoints, rasterizeCodepoint);

        const std::span<const uint32_t> srcPixels(static_cast<const uint32_t*>(bits), pixels.size());
        std::ranges::transform(srcPixels, pixels.begin(), [](uint32_t px) noexcept -> uint8_t {
            const float a       = static_cast<float>(px & 0xFFu) / 255.0f;
            const float boosted = std::pow(a, 0.85f);
            return static_cast<uint8_t>(std::clamp(std::round(boosted * 255.0f), 0.0f, 255.0f));
        });

        SelectObject(dc.get(), oldFont);
        SelectObject(dc.get(), oldBm);
        ui.SetGlyphMap(std::move(map));
        return pixels;
    }
};

} // namespace KiraThorneUI

namespace KTUI = KiraThorneUI;
