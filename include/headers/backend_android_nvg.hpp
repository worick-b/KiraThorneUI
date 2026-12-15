// ============================================================================
// Worick B. UIKit — include/ktui/backend_android_nvg.hpp
// Android / GLES3 / NanoVG Backend with LRU 2048x2048 Glyph Atlas (C++20)
// ============================================================================
#pragma once

#include "widgets.hpp"

#include <GLES3/gl3.h>
#include <android/log.h>
#include "nanovg.h"
#include "nanovg_gl.h"

#include <list>
#include <span>

namespace KiraThorneUI {

class Context : public WidgetMixin<Context> {
public:
    NVGcontext* vg = nullptr;
    std::function<bool(uint32_t codepoint, int cellSize, std::vector<uint8_t>& outRgba)> onRasterizeGlyph;

    Context() {
        style.ApplyTouchMetrics();
    }

    ~Context() override {
        Shutdown();
    }

    bool InitGLES3(NVGcontext* externalVg, float density = 2.5f) {
        vg       = externalVg;
        dpiScale = std::max(1.0f, density);
        style.ApplyTouchMetrics();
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
            const int fb = nvgCreateFont(vg, name, path);
            if (fb >= 0) {
                nvgAddFallbackFontId(vg, fontRegularId, fb);
                if (fontBoldId >= 0 && fontBoldId != fontRegularId) {
                    nvgAddFallbackFontId(vg, fontBoldId, fb);
                }
            }
        };
        addSysFallback("fallback-sym",  "/system/fonts/NotoSansSymbols-Regular-Subsetted.ttf");
        addSysFallback("fallback-sym2", "/system/fonts/NotoSansSymbols-Regular-Subsetted2.ttf");
        return (fontRegularId >= 0);
    }

    bool LoadIconFontFromMemory(std::span<const uint8_t> ttfData) {
        if (!vg || ttfData.empty() || fontRegularId < 0) return false;
        iconFontBuffer.assign(ttfData.begin(), ttfData.end());
        const int iconId = nvgCreateFontMem(vg, "ktui-icons", iconFontBuffer.data(), static_cast<int>(iconFontBuffer.size()), 0);
        if (iconId < 0) {
            iconFontBuffer.clear();
            return false;
        }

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
        iconFontBuffer.clear();
        textWidthCacheRegular.clear();
        textWidthCacheBold.clear();
        wrapTextCache.clear();
        vg = nullptr;
    }

    // --- ENTRADA POR TOQUE & TECLADO ANDROID ---

    void OnTouchDown(int x, int y) {
        input.pointerPos      = { x, y };
        input.pointerDownPos  = { x, y };
        lastTouchDragPos      = { x, y };
        input.pointerDown     = true;
        input.pointerClicked  = true;
        input.draggingScroll  = false;
        input.endedAfterDrag  = false;
        scrollVelocityY       = 0.0f;
        inertiaChildId        = 0;
        pointerDownTimeMs     = NowMs();
        RequestRedraw(true);
    }

    void OnTouchMove(int x, int y) {
        if (!input.pointerDown) return;
        const int dy     = y - lastTouchDragPos.y;
        lastTouchDragPos = { x, y };
        input.pointerPos = { x, y };

        float maxChildScroll = 0.0f;
        if (activeScrollChildId != 0) {
            if (const auto it = childMaxScrollMap.find(activeScrollChildId); it != childMaxScrollMap.end()) {
                maxChildScroll = std::max(0.0f, it->second);
            }
        }

        if (!input.draggingScroll && activeDragId == 0) {
            const int totalMove       = std::abs(x - input.pointerDownPos.x) + std::abs(y - input.pointerDownPos.y);
            const bool canScrollChild = (activeScrollChildId != 0) && (maxChildScroll > 0.0f);
            const bool canScrollWin   = style.enableWindowScroll && (lastMaxWinScroll > 0.0f);
            if (totalMove > S(8) && (canScrollChild || canScrollWin)) {
                input.draggingScroll = true;
            }
        }

        if (input.draggingScroll) {
            const float dt  = std::max(0.008f, deltaTime);
            scrollVelocityY = (-static_cast<float>(dy) / dt) * 0.65f;
            if (activeScrollChildId != 0) {
                inertiaChildId = activeScrollChildId;
                float& s       = childScrollMap.try_emplace(activeScrollChildId, 0.0f).first->second;
                s              = std::clamp(s - static_cast<float>(dy), 0.0f, maxChildScroll);
            } else if (style.enableWindowScroll && lastMaxWinScroll > 0.0f) {
                inertiaChildId = 0;
                windowScrollY  = std::clamp(windowScrollY - static_cast<float>(dy), 0.0f, lastMaxWinScroll);
            }
        }
        RequestRedraw(false);
    }

    void OnTouchUp(int x, int y) {
        input.pointerPos      = { x, y };
        input.pointerDown     = false;
        input.pointerReleased = true;
        input.endedAfterDrag  = input.draggingScroll;
        if (!input.draggingScroll) {
            scrollVelocityY = 0.0f;
        }
        activeDragId          = 0;
        activeScrollChildId   = 0;
        input.draggingScroll  = false;
        RequestRedraw(true);
    }

    void OnBackPressed() {
        input.cancelPressed = true;
        RequestRedraw(true);
    }

    void OnTextCommit(std::string_view utf8Text) {
        if (focusedInputId != 0 && !utf8Text.empty()) {
            input.textCommit.append(utf8Text);
            RequestRedraw(true);
        }
    }

    void OnKeyBackspace() {
        if (focusedInputId != 0) {
            ++input.backspaceCount;
            RequestRedraw(true);
        }
    }

    void OnKeyEnter() {
        if (focusedInputId != 0) {
            input.confirmPressed = true;
            RequestRedraw(true);
        }
    }

    // --- RENDERIZAÇÃO & HUD ---

    void BeginFrame(int width, int height) {
        if (!vg) {
            clientW = width;
            clientH = height;
            return;
        }
        glViewport(0, 0, width, height);
        glClearColor(style.windowBg.r / 255.0f, style.windowBg.g / 255.0f, style.windowBg.b / 255.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

        nvgBeginFrame(vg, static_cast<float>(width), static_cast<float>(height), 1.0f);
        BeginFrameCore(width, height);
        DrawGlassBackdrop(width, height);
    }

    void EndFrame() {
        if (!vg) return;
        EndFrameCore();
        FlushAllLayers();
        nvgEndFrame(vg);
    }

    void BeginHUDFrame(int width, int height) {
        if (!vg) {
            clientW = width;
            clientH = height;
            return;
        }
        nvgBeginFrame(vg, static_cast<float>(width), static_cast<float>(height), 1.0f);
        BeginFrameCore(width, height);
    }

    void EndHUDFrame() {
        if (!vg) return;
        EndFrameCore();
        FlushAllLayers();
        nvgEndFrame(vg);
    }

    [[nodiscard]] bool WantsVsync() const noexcept {
        return sideMenuSliding || input.draggingScroll ||
               (activeDragId != 0) || (std::abs(scrollVelocityY) > 12.0f);
    }

    bool IconButton(int customW, int customH, std::function<void(NVGcontext* vg, int x, int y, int w, int h)> onDrawIcon,
                    Color customBg = Color(0, 0, 0, 0), Color customHover = Color(0, 0, 0, 0)) {
        const uint32_t id = MakeWidgetId("iconbtn");
        const int w = S(customW);
        const int h = S(customH);
        const int x = cursorX;
        const int y = cursorY;
        const bool disabled = IsDisabled();

        const bool hovered = RegisterInteractive(x, y, w, h, disabled);
        const bool pressed = hovered && input.pointerDown && !input.draggingScroll;
        const bool clicked = hovered && input.pointerReleased && !input.draggingScroll;
        if (clicked) input.pointerReleased = false;

        const float pressT  = Animate(id, 0, pressed ? 1.0f : 0.0f, 22.0f);
        const Color cNormal = (customBg.a > 0) ? customBg : style.button;
        const Color cHover  = (customHover.a > 0) ? customHover : style.buttonHover;
        const Color bgCol   = disabled ? style.disabledBg : Color::Lerp(cNormal, cHover, pressT);

        const uint32_t cbIdx = static_cast<uint32_t>(iconCallbacks.size());
        iconCallbacks.push_back(std::move(onDrawIcon));

        DrawCmd cmd{};
        cmd.op        = DrawOp::RoundRect;
        cmd.x         = x;
        cmd.y         = y;
        cmd.w         = w;
        cmd.h         = h;
        cmd.radius    = S(style.rounding);
        cmd.col1      = bgCol;
        cmd.col2      = disabled ? style.border : bgCol;
        cmd.strOffset = cbIdx + 1u;
        ActiveDrawList().push_back(cmd);

        lastItemActive = pressed;
        AdvanceCursor(w, h);
        return clicked;
    }

    [[nodiscard]] int CalcTextWidthRaw(std::string_view textUtf8, bool bold, float fontScale) override {
        if (!vg || textUtf8.empty()) return 0;
        const float pxSize = 15.0f * dpiScale * fontScale;
        if (std::abs(fontScale - 1.0f) > 0.01f) {
            nvgFontFaceId(vg, bold ? fontBoldId : fontRegularId);
            nvgFontSize(vg, pxSize);
            const float adv = HasAtlasOrModifier(textUtf8)
                ? MeasureMixedRun(textUtf8, pxSize)
                : nvgTextBounds(vg, 0.0f, 0.0f, textUtf8.data(), std::next(textUtf8.data(), static_cast<ptrdiff_t>(textUtf8.size())), nullptr);
            return static_cast<int>(std::ceil(adv));
        }

        auto& cache = bold ? textWidthCacheBold : textWidthCacheRegular;
        if (const auto it = cache.find(textUtf8); it != cache.end()) return it->second;
        if (cache.size() > 512) cache.clear();

        nvgFontFaceId(vg, bold ? fontBoldId : fontRegularId);
        nvgFontSize(vg, pxSize);
        const float adv = HasAtlasOrModifier(textUtf8)
            ? MeasureMixedRun(textUtf8, pxSize)
            : nvgTextBounds(vg, 0.0f, 0.0f, textUtf8.data(), std::next(textUtf8.data(), static_cast<ptrdiff_t>(textUtf8.size())), nullptr);
        const int w = static_cast<int>(std::ceil(adv));
        cache.emplace(std::string(textUtf8), w);
        return w;
    }

private:
    int fontRegularId = -1;
    int fontBoldId    = -1;
    std::vector<unsigned char> iconFontBuffer;
    std::vector<std::function<void(NVGcontext*, int, int, int, int)>> iconCallbacks;

    Vec2i    lastTouchDragPos   = { -1, -1 };
    uint64_t lastBackdropTickMs = 0;
    uint64_t backdropStartMs    = 0;
    float    cachedBackdropT    = 0.0f;

    std::unordered_map<std::string, int, TransparentStringHash, std::equal_to<>> textWidthCacheRegular;
    std::unordered_map<std::string, int, TransparentStringHash, std::equal_to<>> textWidthCacheBold;

    static constexpr int kAtlasSize      = 2048;
    static constexpr int kCellSize       = 40;
    static constexpr int kAtlasCols      = kAtlasSize / kCellSize;
    static constexpr int kMaxAtlasGlyphs = kAtlasCols * kAtlasCols;

    struct AtlasGlyph {
        int slot = 0;
        std::list<uint32_t>::iterator lruIt;
    };

    GLuint glyphAtlasTex    = 0;
    int    glyphAtlasNvgImg = -1;
    std::unordered_map<uint32_t, AtlasGlyph> glyphAtlasMap;
    std::list<uint32_t>                      glyphLruOrder;
    std::vector<uint8_t>                     glyphScratchRgba;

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

    [[nodiscard]] static constexpr bool IsSkippedModifier(uint32_t cp) noexcept {
        return cp == 0xFE0Fu || cp == 0x200Du || (cp >= 0x1F3FBu && cp <= 0x1F3FFu);
    }

    [[nodiscard]] static constexpr bool IsAtlasGlyphCodepoint(uint32_t cp) noexcept {
        return (cp >= 0x3000u && cp <= 0x30FFu) || (cp >= 0x3400u && cp <= 0x9FFFu) ||
               (cp >= 0xAC00u && cp <= 0xD7AFu) || (cp >= 0xFF00u && cp <= 0xFFEFu) ||
               (cp >= 0x1F000u && cp <= 0x1FAFFu) || (cp >= 0x2600u && cp <= 0x27BFu);
    }

    [[nodiscard]] static bool HasAtlasOrModifier(std::string_view s) noexcept {
        size_t i = 0;
        while (i < s.size()) {
            const uint32_t cp = DecodeUtf8Step(s, i);
            if (IsSkippedModifier(cp) || IsAtlasGlyphCodepoint(cp)) return true;
        }
        return false;
    }

    int GetOrUploadAtlasSlot(uint32_t cp) {
        if (const auto it = glyphAtlasMap.find(cp); it != glyphAtlasMap.end()) {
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
            const uint32_t victim = glyphLruOrder.back();
            glyphLruOrder.pop_back();
            auto vit = glyphAtlasMap.find(victim);
            slot     = vit->second.slot;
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
        float x         = 0.0f;
        size_t i        = 0;
        size_t runStart = 0;
        auto flushRun   = [&](size_t end) {
            if (end > runStart) {
                const char* p0 = std::next(s.data(), static_cast<ptrdiff_t>(runStart));
                const char* p1 = std::next(s.data(), static_cast<ptrdiff_t>(end));
                x += nvgTextBounds(vg, 0.0f, 0.0f, p0, p1, nullptr);
            }
        };
        while (i < s.size()) {
            const size_t cur  = i;
            const uint32_t cp = DecodeUtf8Step(s, i);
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
        float x         = startX;
        size_t i        = 0;
        size_t runStart = 0;
        auto flushRun   = [&](size_t end) {
            if (end > runStart) {
                const char* p0 = std::next(s.data(), static_cast<ptrdiff_t>(runStart));
                const char* p1 = std::next(s.data(), static_cast<ptrdiff_t>(end));
                nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
                nvgFillColor(vg, nvgRGBA(col.r, col.g, col.b, col.a));
                x = nvgText(vg, x, midY, p0, p1);
            }
        };
        while (i < s.size()) {
            const size_t cur  = i;
            const uint32_t cp = DecodeUtf8Step(s, i);
            if (IsSkippedModifier(cp) || IsAtlasGlyphCodepoint(cp)) {
                flushRun(cur);
                if (IsAtlasGlyphCodepoint(cp)) {
                    const int slot = GetOrUploadAtlasSlot(cp);
                    if (slot >= 0 && glyphAtlasNvgImg >= 0) {
                        const float u     = static_cast<float>((slot % kAtlasCols) * kCellSize);
                        const float v     = static_cast<float>((slot / kAtlasCols) * kCellSize);
                        const float scale = pxSize / static_cast<float>(kCellSize);
                        const float drawY = midY - pxSize * 0.5f;
                        const NVGpaint imgPaint = nvgImagePattern(
                            vg, x - u * scale, drawY - v * scale,
                            static_cast<float>(kAtlasSize) * scale,
                            static_cast<float>(kAtlasSize) * scale,
                            0.0f, glyphAtlasNvgImg,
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

    [[nodiscard]] static NVGcolor ToNVG(Color c) noexcept {
        return nvgRGBA(c.r, c.g, c.b, c.a);
    }

    void DrawGlassBackdrop(int w, int h) {
        if (!vg || w <= 0 || h <= 0) return;

        const uint64_t now = NowMs();
        if (backdropStartMs == 0) {
            backdropStartMs    = now;
            backdropSeed       = static_cast<float>(now % 10000ULL) * 0.137f;
            cachedBackdropT    = backdropSeed;
            lastBackdropTickMs = now;
        }

        const uint64_t intervalMs = (style.backdropFps > 0) ? (1000ULL / static_cast<uint64_t>(style.backdropFps)) : 66ULL;
        if (now - lastBackdropTickMs >= intervalMs) {
            lastBackdropTickMs = now;
            cachedBackdropT    = ((now - backdropStartMs) * 0.0014f) + backdropSeed;
        }

        hasBackdropAnimation = true;
        const float t = cachedBackdropT;

        const NVGpaint bgGrad = nvgLinearGradient(
            vg, 0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h),
            ToNVG(style.backdropTop), ToNVG(style.backdropBot)
        );
        nvgBeginPath(vg);
        nvgRect(vg, 0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));
        nvgFillPaint(vg, bgGrad);
        nvgFill(vg);

        if (!style.enableBackdropAnim) {
            hasBackdropAnimation = false;
            return;
        }

        const float minDim = static_cast<float>(std::min(w, h));
        const float maxDim = static_cast<float>(std::max(w, h));

        auto drawOrb = [&](float cx, float cy, float innerR, float outerR, Color col) {
            const NVGpaint orb = nvgRadialGradient(
                vg, cx, cy, innerR, outerR,
                ToNVG(col), ToNVG(col.WithAlpha(0))
            );
            nvgBeginPath(vg);
            nvgCircle(vg, cx, cy, outerR);
            nvgFillPaint(vg, orb);
            nvgFill(vg);
        };

        const float ox1 = (std::sin(t * 0.73f) * 0.6f + std::cos(t * 0.31f) * 0.4f) * S(75);
        const float oy1 = (std::cos(t * 0.61f) * 0.6f + std::sin(t * 0.27f) * 0.4f) * S(60);
        const float ox2 = (std::cos(t * 0.53f + 1.4f) * 0.6f + std::sin(t * 0.23f) * 0.4f) * S(85);
        const float oy2 = (std::sin(t * 0.67f + 0.8f) * 0.6f + std::cos(t * 0.29f) * 0.4f) * S(65);
        const float ox3 = std::sin(t * 0.41f + 2.1f) * S(65);
        const float oy3 = std::cos(t * 0.37f + 1.1f) * S(55);

        drawOrb(w * 0.80f + ox1, h * 0.22f + oy1, minDim * 0.04f, minDim * 0.46f, style.backdropOrb1);
        drawOrb(w * 0.66f + ox2, h * 0.72f + oy2, minDim * 0.08f, minDim * 0.43f, style.backdropOrb2);
        drawOrb(w * 0.14f + ox3, h * 0.54f + oy3, minDim * 0.02f, maxDim * 0.36f, style.backdropOrb3);
    }

    void DrawRoundRectNVG(int x, int y, int w, int h, int radius, Color fill, Color borderCol) {
        if (!vg || w <= 0 || h <= 0) return;
        const float r = std::min(static_cast<float>(radius), std::min(w, h) * 0.5f);
        if (fill.a > 0) {
            nvgBeginPath(vg);
            nvgRoundedRect(vg, static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h), r);
            nvgFillColor(vg, ToNVG(fill));
            nvgFill(vg);
        }
        if (borderCol.a > 0 && borderCol != fill) {
            nvgBeginPath(vg);
            nvgRoundedRect(vg, x + 0.5f, y + 0.5f, std::max(0.0f, w - 1.0f), std::max(0.0f, h - 1.0f), r);
            nvgStrokeColor(vg, ToNVG(borderCol));
            nvgStrokeWidth(vg, std::max(1.0f, 1.0f * dpiScale * 0.5f));
            nvgStroke(vg);
        }
    }

    void DrawMeshRectNVG(int x, int y, int w, int h, int radius, Color c1, Color c2) {
        if (!vg || w <= 0 || h <= 0) return;
        const float r = std::min(static_cast<float>(radius), std::min(w, h) * 0.5f);
        if (c1.a > 0) {
            const NVGpaint mesh = nvgLinearGradient(
                vg, static_cast<float>(x), static_cast<float>(y), static_cast<float>(x), static_cast<float>(y + h),
                ToNVG(c1), ToNVG(c2)
            );
            nvgBeginPath(vg);
            nvgRoundedRect(vg, static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h), r);
            nvgFillPaint(vg, mesh);
            nvgFill(vg);
        }
        const NVGpaint rimLight = nvgLinearGradient(
            vg, static_cast<float>(x), static_cast<float>(y), static_cast<float>(x), static_cast<float>(y + h),
            ToNVG(style.buttonRimTop), ToNVG(style.buttonRimBot)
        );
        nvgBeginPath(vg);
        nvgRoundedRect(vg, x + 0.5f, y + 0.5f, std::max(0.0f, w - 1.0f), std::max(0.0f, h - 1.0f), r);
        nvgStrokePaint(vg, rimLight);
        nvgStrokeWidth(vg, std::max(1.0f, 1.0f * dpiScale * 0.5f));
        nvgStroke(vg);
    }

    void DrawGlassPanelNVG(int x, int y, int w, int h, int radius, Color fill, Color borderCol) {
        if (!vg || w <= 0 || h <= 0) return;
        DrawRoundRectNVG(x, y, w, h, radius, fill, Color(0, 0, 0, 0));
        const Color topRim = (borderCol.a > 0) ? borderCol : Color(255, 255, 255, 75);
        const Color botRim = topRim.ScaleAlpha(0.35f);
        const float r      = std::min(static_cast<float>(radius), std::min(w, h) * 0.5f);
        const NVGpaint glassBorder = nvgLinearGradient(
            vg, static_cast<float>(x), static_cast<float>(y), static_cast<float>(x), static_cast<float>(y + h),
            ToNVG(topRim), ToNVG(botRim)
        );
        nvgBeginPath(vg);
        nvgRoundedRect(vg, x + 0.5f, y + 0.5f, std::max(0.0f, w - 1.0f), std::max(0.0f, h - 1.0f), r);
        nvgStrokePaint(vg, glassBorder);
        nvgStrokeWidth(vg, std::max(1.0f, 1.0f * dpiScale * 0.5f));
        nvgStroke(vg);
    }

    void DrawTextNVG(int x, int y, int w, int h, std::string_view textUtf8, Color col, bool bold, TextAlign align, float fontScale) {
        if (!vg || textUtf8.empty() || w <= 0) return;
        nvgSave(vg);
        nvgIntersectScissor(vg, static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h));

        const float pxSize = 15.0f * dpiScale * fontScale;
        nvgFontFaceId(vg, bold ? fontBoldId : fontRegularId);
        nvgFontSize(vg, pxSize);
        nvgFillColor(vg, ToNVG(col));

        if (HasAtlasOrModifier(textUtf8)) {
            const float totalW = MeasureMixedRun(textUtf8, pxSize);
            float startX       = static_cast<float>(x);
            if (align == TextAlign::Center) startX = x + (w - totalW) * 0.5f;
            else if (align == TextAlign::Right) startX = x + w - totalW;
            DrawMixedRun(startX, y + h * 0.5f, textUtf8, col, pxSize);
            nvgRestore(vg);
            return;
        }

        float drawX  = static_cast<float>(x);
        int nvgAlign = NVG_ALIGN_MIDDLE;
        if (align == TextAlign::Center) {
            drawX     = x + w * 0.5f;
            nvgAlign |= NVG_ALIGN_CENTER;
        } else if (align == TextAlign::Right) {
            drawX     = static_cast<float>(x + w);
            nvgAlign |= NVG_ALIGN_RIGHT;
        } else {
            nvgAlign |= NVG_ALIGN_LEFT;
        }
        nvgTextAlign(vg, nvgAlign);

        const char* beginPtr = textUtf8.data();
        const char* endPtr   = std::next(textUtf8.data(), static_cast<ptrdiff_t>(textUtf8.size()));

        if (nvgTextBounds(vg, 0.0f, 0.0f, beginPtr, endPtr, nullptr) > static_cast<float>(w)) {
            std::string trimmed(textUtf8);
            std::string candidate;
            while (!trimmed.empty()) {
                candidate = trimmed;
                candidate.append("...");
                const char* c0 = candidate.data();
                const char* c1 = std::next(candidate.data(), static_cast<ptrdiff_t>(candidate.size()));
                if (nvgTextBounds(vg, 0.0f, 0.0f, c0, c1, nullptr) <= static_cast<float>(w)) break;
                PopLastUtf8Char(trimmed);
            }
            if (trimmed.empty()) {
                nvgText(vg, drawX, y + h * 0.5f, ".", nullptr);
            } else {
                nvgText(vg, drawX, y + h * 0.5f, candidate.data(), std::next(candidate.data(), static_cast<ptrdiff_t>(candidate.size())));
            }
        } else {
            nvgText(vg, drawX, y + h * 0.5f, beginPtr, endPtr);
        }

        nvgRestore(vg);
    }

    void ExecuteCmdList(std::span<const DrawCmd> cmds) {
        using enum DrawOp;
        for (const auto& cmd : cmds) {
            switch (cmd.op) {
                case RoundRect:
                    DrawRoundRectNVG(cmd.x, cmd.y, cmd.w, cmd.h, cmd.radius, cmd.col1, cmd.col2);
                    if (cmd.strOffset > 0 && cmd.strOffset <= iconCallbacks.size()) {
                        const auto& cb = iconCallbacks.at(cmd.strOffset - 1u);
                        if (cb) cb(vg, cmd.x, cmd.y, cmd.w, cmd.h);
                    }
                    break;
                case MeshRect:
                    DrawMeshRectNVG(cmd.x, cmd.y, cmd.w, cmd.h, cmd.radius, cmd.col1, cmd.col2);
                    break;
                case GlassPanel:
                    DrawGlassPanelNVG(cmd.x, cmd.y, cmd.w, cmd.h, cmd.radius, cmd.col1, cmd.col2);
                    break;
                case Line:
                    if (cmd.col1.a > 0) {
                        nvgBeginPath(vg);
                        nvgMoveTo(vg, static_cast<float>(cmd.x), static_cast<float>(cmd.y));
                        nvgLineTo(vg, static_cast<float>(cmd.w), static_cast<float>(cmd.h));
                        nvgStrokeColor(vg, ToNVG(cmd.col1));
                        nvgStrokeWidth(vg, 1.0f);
                        nvgStroke(vg);
                    }
                    break;
                case Text:
                    DrawTextNVG(cmd.x, cmd.y, cmd.w, cmd.h, ResolveCmdString(cmd), cmd.col1, cmd.bold, cmd.align, cmd.fontScale);
                    break;
                case Checkmark:
                    nvgBeginPath(vg);
                    nvgMoveTo(vg, cmd.x + cmd.w * 0.24f, cmd.y + cmd.h * 0.52f);
                    nvgLineTo(vg, cmd.x + cmd.w * 0.43f, cmd.y + cmd.h * 0.72f);
                    nvgLineTo(vg, cmd.x + cmd.w * 0.76f, cmd.y + cmd.h * 0.30f);
                    nvgStrokeColor(vg, ToNVG(cmd.col2));
                    nvgStrokeWidth(vg, std::max(2.0f, cmd.w * 0.13f));
                    nvgLineCap(vg, NVG_ROUND);
                    nvgLineJoin(vg, NVG_ROUND);
                    nvgStroke(vg);
                    break;
                case ComboArrow: {
                    const float cx = cmd.x + cmd.w * 0.5f;
                    const float cy = cmd.y + cmd.h * 0.5f;
                    const float sz = static_cast<float>(S(4));
                    nvgBeginPath(vg);
                    if (cmd.flag) {
                        nvgMoveTo(vg, cx - sz, cy + sz * 0.55f);
                        nvgLineTo(vg, cx,      cy - sz * 0.55f);
                        nvgLineTo(vg, cx + sz, cy + sz * 0.55f);
                    } else {
                        nvgMoveTo(vg, cx - sz, cy - sz * 0.55f);
                        nvgLineTo(vg, cx,      cy + sz * 0.55f);
                        nvgLineTo(vg, cx + sz, cy - sz * 0.55f);
                    }
                    nvgStrokeColor(vg, ToNVG(cmd.col1));
                    nvgStrokeWidth(vg, std::max(1.8f, 1.5f * dpiScale));
                    nvgLineCap(vg, NVG_ROUND);
                    nvgLineJoin(vg, NVG_ROUND);
                    nvgStroke(vg);
                    break;
                }
                case DimOverlay:
                    DrawRoundRectNVG(0, 0, cmd.w, cmd.h, 0, cmd.col1, cmd.col1);
                    break;
                case PushClip:
                    nvgSave(vg);
                    nvgIntersectScissor(vg, static_cast<float>(cmd.x), static_cast<float>(cmd.y),
                                        static_cast<float>(cmd.w), static_cast<float>(cmd.h));
                    break;
                case PopClip:
                    nvgRestore(vg);
                    break;
            }
        }
    }

    void FlushAllLayers() {
        ExecuteCmdList(baseCmds);
        ExecuteCmdList(panelCmds);
        ExecuteCmdList(sideMenuCmds);
        ExecuteCmdList(modalCmds);
        ExecuteCmdList(comboCmds);
        ExecuteCmdList(overlayCmds);
        iconCallbacks.clear();
    }
};

} // namespace KiraThorneUI

namespace KTUI = KiraThorneUI;