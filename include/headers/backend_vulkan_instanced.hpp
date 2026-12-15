// ============================================================================
// Worick B. UIKit — include/ktui/backend_vulkan_instanced.hpp
// Vulkan Instanced HUD Backend with UTF-8 Decoding & Scissor Batches (C++20)
// ============================================================================
#pragma once

#include "widgets.hpp"

#include <span>

namespace KiraThorneUI {

struct GlyphInfo {
    float u0 = 0.0f, v0 = 0.0f, u1 = 0.0f, v1 = 0.0f;
    float w = 0.0f, h = 0.0f;
    float xOff = 0.0f, yOff = 0.0f;
    float advance = 0.0f;
};

struct alignas(16) UIInstance {
    float    posX      = 0.0f;
    float    posY      = 0.0f;
    float    sizeW     = 0.0f;
    float    sizeH     = 0.0f;
    float    uvMinX    = 0.0f;
    float    uvMinY    = 0.0f;
    float    uvMaxX    = 0.0f;
    float    uvMaxY    = 0.0f;
    uint32_t colTop    = 0xFFFFFFFF;
    uint32_t colBot    = 0xFFFFFFFF;
    uint32_t colBorder = 0x00000000;
    float    radius    = 0.0f;
    uint32_t mode      = 0;
    float    borderW   = 1.0f;
    float    pad0      = 0.0f;
    float    pad1      = 0.0f;
};
static_assert(sizeof(UIInstance) == 64, "UIInstance deve ter 64 bytes");

struct ScissorBatch {
    uint32_t firstInstance = 0;
    uint32_t instanceCount = 0;
    Recti    scissor{};
};

class Context : public WidgetMixin<Context> {
public:
    bool isSrgbSwapchain = false;

    Context() {
        instances.reserve(512);
        scissorBatches.reserve(32);
        vkClipStack.reserve(8);
    }

    void SetGlyphMap(std::unordered_map<uint32_t, GlyphInfo> map) noexcept {
        glyphs = std::move(map);
        textWidthCache.clear();
        wrapTextCache.clear();
    }

    void BeginHUDFrame(int width, int height) {
        instances.clear();
        scissorBatches.clear();
        vkClipStack.clear();
        BeginFrameCore(width, height);
    }

    [[nodiscard]] const std::vector<UIInstance>& EndHUDFrame() {
        EndFrameCore();
        FlushLayerToInstances(baseCmds);
        FlushLayerToInstances(panelCmds);
        FlushLayerToInstances(sideMenuCmds);
        FlushLayerToInstances(modalCmds);
        FlushLayerToInstances(comboCmds);
        FlushLayerToInstances(overlayCmds);
        return instances;
    }

    [[nodiscard]] const std::vector<ScissorBatch>& GetScissorBatches() const noexcept {
        return scissorBatches;
    }

    void UpdateInputState(Vec2i pos, bool leftDown, bool rightDown,
                          const std::array<bool, 256>& currentKeys) noexcept {
        input.pointerPos = pos;

        input.pointerClicked = (leftDown && !input.pointerDown);
        if (input.pointerClicked) input.pointerDownPos = pos;
        input.pointerReleased = (!leftDown && input.pointerDown);
        if (!leftDown) activeDragId = 0;
        input.pointerDown = leftDown;

        input.rightClicked = (rightDown && !rightMouseDown);
        rightMouseDown = rightDown;

        for (size_t i = 0; i < keyDown.size(); ++i) {
            const bool isDown = currentKeys.at(i);
            keyPressed.at(i)  = (isDown && !keyDown.at(i));
            keyDown.at(i)     = isDown;
        }

        if (keyPressed.at(0x1B)) input.cancelPressed  = true;
        if (keyPressed.at(0x0D)) input.confirmPressed = true;
        if (keyPressed.at(0x25)) input.navLeft        = true;
        if (keyPressed.at(0x27)) input.navRight       = true;
        if (keyPressed.at(0x26)) input.navUp          = true;
        if (keyPressed.at(0x28)) input.navDown        = true;
    }

    void ClearInputState() noexcept {
        input          = InputState{};
        rightMouseDown = false;
        activeDragId   = 0;
        openComboId    = 0;
        focusedInputId = 0;
        std::ranges::fill(keyDown, false);
        std::ranges::fill(keyPressed, false);
    }

    void DrawSoftwareCursor() {
        if (input.pointerPos.x < 0 || input.pointerPos.y < 0) return;
        const int x = input.pointerPos.x;
        const int y = input.pointerPos.y;
        EmitMeshRectCmd(x, y, 12, 12, 6, style.borderFocus, style.accent, Color(10, 14, 20, 255), &overlayCmds);
        EmitRoundRectCmd(x + 3, y + 3, 6, 6, 3, Color(255, 255, 255, 255), Color(0, 0, 0, 0), &overlayCmds);
    }

    [[nodiscard]] int CalcTextWidthRaw(std::string_view textUtf8, bool, float fontScale) override {
        if (textUtf8.empty() || glyphs.empty()) return 0;
        const int raw = CalcTextWidthBase(textUtf8);
        return (std::abs(fontScale - 1.0f) > 0.01f) ? static_cast<int>(std::round(raw * fontScale)) : raw;
    }

private:
    std::vector<UIInstance>   instances;
    std::vector<ScissorBatch> scissorBatches;
    std::vector<Recti>        vkClipStack;
    std::unordered_map<uint32_t, GlyphInfo> glyphs;
    std::unordered_map<std::string, int, TransparentStringHash, std::equal_to<>> textWidthCache;
    bool rightMouseDown = false;

    [[nodiscard]] uint32_t PackColor(Color c) const noexcept {
        return isSrgbSwapchain ? c.PackLinearABGR() : c.PackABGR();
    }

    [[nodiscard]] const GlyphInfo* FindGlyphWithFallback(uint32_t cp) const noexcept {
        if (const auto it = glyphs.find(cp); it != glyphs.end()) return &it->second;
        if (const auto itQ = glyphs.find(static_cast<uint32_t>('?')); itQ != glyphs.end()) return &itQ->second;
        if (const auto itSp = glyphs.find(static_cast<uint32_t>(' ')); itSp != glyphs.end()) return &itSp->second;
        return nullptr;
    }

    int CalcTextWidthBase(std::string_view utf8) {
        if (const auto it = textWidthCache.find(utf8); it != textWidthCache.end()) return it->second;
        if (textWidthCache.size() > 512) textWidthCache.clear();

        float w  = 0.0f;
        size_t i = 0;
        while (i < utf8.size()) {
            const uint32_t cp = DecodeUtf8Step(utf8, i);
            if (const GlyphInfo* g = FindGlyphWithFallback(cp)) {
                w += g->advance;
            }
        }
        const int result = static_cast<int>(std::ceil(w));
        textWidthCache.emplace(std::string(utf8), result);
        return result;
    }

    [[nodiscard]] Recti CurrentScissorRect() const noexcept {
        if (vkClipStack.empty()) {
            return Recti{ 0, 0, std::max(0, clientW), std::max(0, clientH) };
        }
        return vkClipStack.back();
    }

    void AppendInstance(const UIInstance& inst) {
        const Recti activeScissor = CurrentScissorRect();
        const uint32_t idx        = static_cast<uint32_t>(instances.size());
        instances.push_back(inst);

        if (scissorBatches.empty()) {
            scissorBatches.push_back(ScissorBatch{ idx, 1u, activeScissor });
            return;
        }
        ScissorBatch& last = scissorBatches.back();
        if (last.scissor == activeScissor) {
            ++last.instanceCount;
        } else {
            scissorBatches.push_back(ScissorBatch{ idx, 1u, activeScissor });
        }
    }

    void EmitRectInst(int x, int y, int w, int h, int radius, Color topCol, Color botCol, Color borderCol, float borderW = 1.0f) {
        if (w <= 0 || h <= 0) return;
        UIInstance inst{};
        inst.posX      = static_cast<float>(x);
        inst.posY      = static_cast<float>(y);
        inst.sizeW     = static_cast<float>(w);
        inst.sizeH     = static_cast<float>(h);
        inst.colTop    = PackColor(topCol);
        inst.colBot    = PackColor(botCol);
        inst.colBorder = PackColor(borderCol);
        inst.radius    = static_cast<float>(radius);
        inst.mode      = 0u;
        inst.borderW   = borderW;
        AppendInstance(inst);
    }

    void EmitTextInst(int x, int y, int w, int h, std::string_view utf8, Color col, TextAlign align, float fontScale) {
        if (utf8.empty() || w <= 0 || h <= 0 || glyphs.empty()) return;

        const float scale    = (std::abs(fontScale - 1.0f) > 0.01f) ? fontScale : 1.0f;
        const float rawTextW = static_cast<float>(CalcTextWidthBase(utf8)) * scale;
        float startX         = static_cast<float>(x);
        if (align == TextAlign::Center) {
            startX = x + std::max(0.0f, (w - rawTextW) * 0.5f);
        } else if (align == TextAlign::Right) {
            startX = x + std::max(0.0f, w - rawTextW);
        }

        const float maxX      = static_cast<float>(x + w);
        const uint32_t packed = PackColor(col);
        float penX            = startX;
        size_t i              = 0;

        while (i < utf8.size()) {
            const uint32_t cp  = DecodeUtf8Step(utf8, i);
            const GlyphInfo* g = FindGlyphWithFallback(cp);
            if (!g) continue;

            const float adv = g->advance * scale;
            if (penX + adv > maxX + 1.0f) break;

            if (g->w > 0.0f && g->h > 0.0f) {
                const float gw    = g->w * scale;
                const float gh    = g->h * scale;
                const float drawX = std::round(penX + g->xOff * scale);
                const float drawY = std::round(y + (h - gh) * 0.5f + g->yOff * scale);

                UIInstance inst{};
                inst.posX    = drawX;
                inst.posY    = drawY;
                inst.sizeW   = gw;
                inst.sizeH   = gh;
                inst.uvMinX  = g->u0;
                inst.uvMinY  = g->v0;
                inst.uvMaxX  = g->u1;
                inst.uvMaxY  = g->v1;
                inst.colTop  = packed;
                inst.colBot  = packed;
                inst.mode    = 1u;
                AppendInstance(inst);
            }
            penX += adv;
        }
    }

    void FlushLayerToInstances(std::span<const DrawCmd> cmds) {
        using enum DrawOp;
        for (const auto& cmd : cmds) {
            switch (cmd.op) {
                case RoundRect:
                    EmitRectInst(cmd.x, cmd.y, cmd.w, cmd.h, cmd.radius, cmd.col1, cmd.col1, cmd.col2, 1.0f);
                    break;
                case MeshRect: {
                    const Color rim = (cmd.col3.a > 0) ? cmd.col3 : style.buttonRimTop;
                    EmitRectInst(cmd.x, cmd.y, cmd.w, cmd.h, cmd.radius, cmd.col1, cmd.col2, rim, 1.0f);
                    break;
                }
                case GlassPanel: {
                    const Color bdr = (cmd.col2.a > 0) ? cmd.col2 : style.border;
                    EmitRectInst(cmd.x, cmd.y, cmd.w, cmd.h, cmd.radius, cmd.col1, cmd.col1, bdr, 1.0f);
                    break;
                }
                case Line: {
                    const int lx = std::min(cmd.x, cmd.w);
                    const int ly = std::min(cmd.y, cmd.h);
                    const int lw = std::max(1, std::abs(cmd.w - cmd.x));
                    const int lh = std::max(1, std::abs(cmd.h - cmd.y));
                    EmitRectInst(lx, ly, lw, lh, 0, cmd.col1, cmd.col1, Color(0, 0, 0, 0), 0.0f);
                    break;
                }
                case Text:
                    EmitTextInst(cmd.x, cmd.y, cmd.w, cmd.h, ResolveCmdString(cmd), cmd.col1, cmd.align, cmd.fontScale);
                    break;
                case Checkmark: {
                    const int pad = std::max(3, cmd.w / 4);
                    EmitRectInst(cmd.x + pad, cmd.y + pad, std::max(2, cmd.w - pad * 2), std::max(2, cmd.h - pad * 2),
                                 2, cmd.col2, cmd.col2, Color(0, 0, 0, 0), 0.0f);
                    break;
                }
                case ComboArrow: {
                    const int aw = std::max(4, S(6));
                    const int ah = std::max(3, S(4));
                    const int ax = cmd.x + (cmd.w - aw) / 2;
                    const int ay = cmd.y + (cmd.h - ah) / 2;
                    EmitRectInst(ax, ay, aw, ah, 1, cmd.col1, cmd.col1, Color(0, 0, 0, 0), 0.0f);
                    break;
                }
                case DimOverlay:
                    EmitRectInst(0, 0, cmd.w, cmd.h, 0, cmd.col1, cmd.col1, Color(0, 0, 0, 0), 0.0f);
                    break;
                case PushClip:
                    vkClipStack.push_back(Recti{ cmd.x, cmd.y, cmd.x + cmd.w, cmd.y + cmd.h });
                    break;
                case PopClip:
                    if (!vkClipStack.empty()) vkClipStack.pop_back();
                    break;
            }
        }
    }
};

} // namespace KiraThorneUI

namespace KTUI = KiraThorneUI;