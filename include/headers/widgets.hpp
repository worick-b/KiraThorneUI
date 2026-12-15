// ============================================================================
// Worick B. UIKit — include/ktui/widgets.hpp
// Cross-Platform Immediate-Mode Widgets Speaking Only Abstract Draw Commands (C++20)
// ============================================================================
#pragma once

#include "context_core.hpp"

#include <concepts>
#include <numbers>

namespace KiraThorneUI {

template<typename Derived>
class WidgetMixin : public ContextBase {
public:
    Derived& Self() noexcept {
        static_assert(std::derived_from<Derived, ContextBase>, "Derived must inherit from ContextBase");
        return static_cast<Derived&>(*this);
    }

    // --- ENCAMINHAMENTO FLUENTE DO CONTEXTBASE PARA DERIVED ---

    Derived& SetCursorPos(int x, int y) noexcept { ContextBase::SetCursorPos(x, y); return Self(); }
    Derived& SameLineWrap(int nextItemWidth) noexcept { ContextBase::SameLineWrap(nextItemWidth); return Self(); }
    Derived& AlignTextToFramePadding() noexcept { ContextBase::AlignTextToFramePadding(); return Self(); }
    Derived& AlignText() noexcept { ContextBase::AlignText(); return Self(); }
    Derived& SameLine(int offsetX = 0) noexcept { ContextBase::SameLine(offsetX); return Self(); }
    Derived& SameLineRight(int offsetFromRight) noexcept { ContextBase::SameLineRight(offsetFromRight); return Self(); }
    Derived& Spacing(int pixels = -1) noexcept { ContextBase::Spacing(pixels); return Self(); }
    Derived& Columns(int count) noexcept { ContextBase::Columns(count); return Self(); }
    Derived& NextColumn() noexcept { ContextBase::NextColumn(); return Self(); }
    Derived& SetTooltip(std::string_view textUtf8) { ContextBase::SetTooltip(textUtf8); return Self(); }
    Derived& Tooltip(std::string_view textUtf8) { ContextBase::Tooltip(textUtf8); return Self(); }

    // --- SEPARADORES & TEXTO ---

    Derived& Separator() {
        const int y = cursorY + S(3);
        EmitLineCmd(regionLeft, y, regionRight, y, style.border);
        cursorY += S(10);
        return Self();
    }

    Derived& SeparatorText(std::string_view labelUtf8, Color labelCol = Color(0, 0, 0, 0)) {
        const std::string_view disp = StripIdSuffix(labelUtf8);
        const int h     = S(style.touchMode ? 22 : 20);
        const int y     = cursorY;
        const int l     = regionLeft;
        const int r     = regionRight;
        const int midY  = y + h / 2;
        const int textW = CalcTextWidthRaw(disp, true, 1.0f);
        const int pad   = S(8);
        const Color col = (labelCol.a > 0) ? labelCol : style.accent;

        const int line1End = l + S(12);
        if (line1End > l) EmitLineCmd(l, midY, line1End, midY, style.border);
        const int textX = line1End + pad;
        const int drawW = std::min(textW + S(4), std::max(0, r - textX));
        EmitTextCmd(textX, y, drawW, h, disp, col, true, TextAlign::Left, 1.0f);
        const int line2Start = textX + drawW + pad;
        if (line2Start < r) EmitLineCmd(line2Start, midY, r, midY, style.border);

        AdvanceCursor(r - l, h);
        return Self();
    }

    Derived& Text(std::string_view textUtf8, bool bold = false) {
        return TextColored(style.text, textUtf8, bold);
    }

    Derived& TextColored(Color color, std::string_view textUtf8, bool bold = false) {
        const std::string_view disp = StripIdSuffix(textUtf8);
        const int offsetY = alignTextToFrame ? S(style.touchMode ? 8 : 5) : 0;
        alignTextToFrame  = false;

        if (IsDisabled()) color = style.disabledText;
        else color = EnsureContrast(color);

        const int h     = S(style.touchMode ? 22 : 20);
        const int w     = CalcTextWidthRaw(disp, bold, currentFontScale);
        const int drawW = std::min(w + S(4), GetAvailWidth());

        EmitTextCmd(cursorX, cursorY + offsetY, drawW, h, disp, color, bold, TextAlign::Left, currentFontScale);
        lastItemActive = false;
        AdvanceCursor(drawW, h);
        return Self();
    }

    Derived& TextTitle(std::string_view textUtf8, Color color = Color(0, 0, 0, 0)) {
        const Color col  = (color.a > 0) ? color : style.accent;
        const float prev = currentFontScale;
        currentFontScale = 1.22f;
        TextColored(col, textUtf8, true);
        currentFontScale = prev;
        return Self();
    }

    Derived& TextSmall(std::string_view textUtf8, Color color = Color(0, 0, 0, 0), bool bold = false) {
        const Color col  = (color.a > 0) ? color : style.textDim;
        const float prev = currentFontScale;
        currentFontScale = 0.86f;
        TextColored(col, textUtf8, bold);
        currentFontScale = prev;
        return Self();
    }

    Derived& TextWrapped(std::string_view textUtf8, Color color = Color(0, 0, 0, 0), bool bold = false) {
        const std::string_view disp = StripIdSuffix(textUtf8);
        Color col = (color.a > 0) ? color : style.text;
        if (IsDisabled()) col = style.disabledText;
        else col = EnsureContrast(col);

        const int availW        = GetAvailWidth();
        const int availLogicalW = (dpiScale > 0.0f) ? static_cast<int>(availW / dpiScale) : availW;
        const auto& lines       = WrapTextCached(disp, availLogicalW, bold, currentFontScale);

        const int lineH    = S(style.touchMode ? 22 : 20);
        const int innerGap = S(2);
        const int startX   = cursorX;
        const int startY   = cursorY;

        for (size_t i = 0; i < lines.size(); ++i) {
            const int ly = startY + static_cast<int>(i) * (lineH + innerGap);
            if (!lines.at(i).empty()) {
                EmitTextCmd(startX, ly, availW, lineH, lines.at(i), col, bold, TextAlign::Left, currentFontScale);
            }
        }

        const int totalH = lines.empty()
            ? lineH
            : static_cast<int>(lines.size()) * lineH + static_cast<int>(lines.size() - 1) * innerGap;
        lastItemActive = false;
        AdvanceCursor(availW, totalH);
        return Self();
    }

    Derived& Badge(std::string_view textUtf8, Color accentColor = Color(0, 0, 0, 0)) {
        if (accentColor.a == 0) accentColor = style.accent;
        accentColor = EnsureContrast(accentColor);
        const std::string_view disp = StripIdSuffix(textUtf8);
        const int padX  = S(10);
        const int h     = S(24);
        const int textW = CalcTextWidthRaw(disp, true, 1.0f);
        const int w     = std::min(textW + padX * 2, GetAvailWidth());

        const Color bgCol     = Color::Lerp(style.panelBg, accentColor, 0.20f);
        const Color borderCol = Color::Lerp(style.panelBg, accentColor, 0.68f);

        EmitRoundRectCmd(cursorX, cursorY, w, h, h / 2, bgCol, borderCol);
        EmitTextCmd(cursorX + padX, cursorY, std::max(0, w - padX * 2), h, disp, accentColor, true, TextAlign::Center, 1.0f);

        lastItemActive = false;
        AdvanceCursor(w, h);
        return Self();
    }

    Derived& KeyValue(std::string_view keyUtf8, std::string_view valUtf8, Color valColor = Color(0, 0, 0, 0)) {
        std::string dispKey(StripIdSuffix(keyUtf8));
        dispKey.append(": ");
        const std::string_view dispVal = StripIdSuffix(valUtf8);
        const int lineH    = S(style.touchMode ? 22 : 20);
        const int innerGap = S(2);
        const int x        = cursorX;
        const int y        = cursorY;
        const int availW   = GetAvailWidth();
        const int keyW     = std::min(CalcTextWidthRaw(dispKey, false, 1.0f), availW);
        const int valW     = std::max(0, availW - keyW);

        const Color kCol = IsDisabled() ? style.disabledText : style.textDim;
        Color vCol = IsDisabled() ? style.disabledText : ((valColor.a > 0) ? valColor : style.text);
        if (!IsDisabled()) vCol = EnsureContrast(vCol);

        int valLogicalW = (dpiScale > 0.0f) ? static_cast<int>(valW / dpiScale) : valW;
        if (valLogicalW < 40) valLogicalW = (dpiScale > 0.0f) ? static_cast<int>(availW / dpiScale) : availW;

        const auto& valLines     = WrapTextCached(dispVal, valLogicalW, true, 1.0f);
        const bool putOnNextLine = (valW < S(40)) && !dispVal.empty();
        const int totalRows      = std::max(1, static_cast<int>(valLines.size()) + (putOnNextLine ? 1 : 0));

        EmitTextCmd(x, y, keyW, lineH, dispKey, kCol, false, TextAlign::Left, 1.0f);
        for (size_t i = 0; i < valLines.size(); ++i) {
            const int vx = (i == 0 && !putOnNextLine) ? (x + keyW) : x;
            const int vw = (i == 0 && !putOnNextLine) ? valW : availW;
            const int vy = y + static_cast<int>(i + (putOnNextLine ? 1 : 0)) * (lineH + innerGap);
            if (!valLines.at(i).empty() && vw > 0) {
                EmitTextCmd(vx, vy, vw, lineH, valLines.at(i), vCol, true, TextAlign::Left, 1.0f);
            }
        }

        const int totalH = totalRows * lineH + (totalRows - 1) * innerGap;
        lastItemActive = false;
        AdvanceCursor(availW, totalH);
        return Self();
    }

    // --- CAMPOS DE TEXTO (READ-ONLY, SINGLE-LINE & MULTILINE) ---

    Derived& InputTextReadOnly(std::string_view textUtf8, int customWidth = -1) {
        const int availW = GetAvailWidth();
        const int w      = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        const int h      = S(style.controlHeight);
        const int x      = cursorX;
        const int y      = cursorY;

        EmitRoundRectCmd(x, y, w, h, S(style.rounding), style.frameBg, style.border);
        EmitTextCmd(x + S(10), y, std::max(0, w - S(20)), h, textUtf8,
                    textUtf8.empty() ? style.textDim : style.text, false, TextAlign::Left, 1.0f);

        lastItemActive = false;
        AdvanceCursor(w, h);
        return Self();
    }

    bool InputText(std::string_view idStr, std::string& bufferUtf8, std::string_view placeholderUtf8 = "",
                   int customWidth = -1, bool isPassword = false) {
        std::string key = "inp_";
        key.append(idStr);
        const uint32_t id   = HashString(key);
        const int availW    = GetAvailWidth();
        const int w         = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        const int h         = S(style.controlHeight);
        const int x         = cursorX;
        const int y         = cursorY;
        const bool disabled = IsDisabled();

        const bool hovered  = RegisterInteractive(x, y, w, h, disabled);
        const bool activate = style.touchMode ? (input.pointerReleased && !input.draggingScroll) : input.pointerClicked;

        if (activate && !disabled && !modalBlocking && !sideMenuBlocking && openComboId == 0) {
            if (hovered) {
                focusedInputId   = id;
                textCursorPos    = CountUtf8Chars(bufferUtf8);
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
            hasActiveAnimations    = true;
            const size_t totalChars = CountUtf8Chars(bufferUtf8);
            textCursorPos           = std::min(textCursorPos, totalChars);

            if (input.navLeft && textCursorPos > 0) {
                cursorBlinkStart = NowMs();
                --textCursorPos;
            }
            if (input.navRight && textCursorPos < totalChars) {
                cursorBlinkStart = NowMs();
                ++textCursorPos;
            }
            if (input.pasteRequested) {
                cursorBlinkStart = NowMs();
                std::string clip = GetClipboardUtf8();
                if (!clip.empty()) {
                    std::erase(clip, '\r');
                    std::erase(clip, '\n');
                    const size_t bytePos = Utf8CharToByteOffset(bufferUtf8, textCursorPos);
                    bufferUtf8.insert(bytePos, clip);
                    textCursorPos += CountUtf8Chars(clip);
                    changed = true;
                }
            }
            if (input.copyRequested && !isPassword) {
                SetClipboardUtf8(bufferUtf8);
            }
            for (int b = 0; b < input.backspaceCount; ++b) {
                cursorBlinkStart = NowMs();
                if (textCursorPos > 0 && !bufferUtf8.empty()) {
                    const size_t startByte = Utf8CharToByteOffset(bufferUtf8, textCursorPos - 1);
                    const size_t endByte   = Utf8CharToByteOffset(bufferUtf8, textCursorPos);
                    bufferUtf8.erase(startByte, endByte - startByte);
                    --textCursorPos;
                    changed = true;
                }
            }
            if (!input.textCommit.empty()) {
                cursorBlinkStart = NowMs();
                const size_t bytePos = Utf8CharToByteOffset(bufferUtf8, textCursorPos);
                bufferUtf8.insert(bytePos, input.textCommit);
                textCursorPos += CountUtf8Chars(input.textCommit);
                changed = true;
            }
            if (input.confirmPressed || input.cancelPressed) {
                focusedInputId = 0;
                focused        = false;
                if (onShowKeyboard) onShowKeyboard(false);
            }
        }

        std::string displayStr = bufferUtf8;
        if (isPassword && !bufferUtf8.empty()) {
            displayStr = std::string(CountUtf8Chars(bufferUtf8), '*');
        }

        int cursorPixelOffset = 0;
        if (focused) {
            const size_t safeCharPos = std::min(textCursorPos, CountUtf8Chars(displayStr));
            const size_t byteCut     = Utf8CharToByteOffset(displayStr, safeCharPos);
            cursorPixelOffset        = CalcTextWidthRaw(std::string_view(displayStr).substr(0, byteCut), false, 1.0f);
        }

        const float hoverT    = Animate(id, 0, (hovered || focused) ? 1.0f : 0.0f, 16.0f);
        const Color bgCol     = disabled ? style.disabledBg : Color::Lerp(style.frameBg, style.frameHover, hoverT);
        const Color borderCol = focused ? style.borderFocus : style.border;

        EmitRoundRectCmd(x, y, w, h, S(style.rounding), bgCol, borderCol);
        const int padX   = S(10);
        const int innerW = std::max(0, w - padX * 2);

        PushClip(x + padX, y + 2, innerW, h - 4);
        int scrollTextX = 0;
        if (focused && cursorPixelOffset > innerW - S(4)) {
            scrollTextX = cursorPixelOffset - (innerW - S(4));
        }

        if (displayStr.empty() && !placeholderUtf8.empty()) {
            EmitTextCmd(x + padX, y, innerW, h, placeholderUtf8, style.textDim, false, TextAlign::Left, 1.0f);
        } else if (!displayStr.empty()) {
            EmitTextCmd(x + padX - scrollTextX, y, innerW + scrollTextX + S(20), h, displayStr,
                        disabled ? style.disabledText : style.text, false, TextAlign::Left, 1.0f);
        }

        if (focused) {
            const uint64_t elapsed = NowMs() - cursorBlinkStart;
            if ((elapsed / 500) % 2 == 0) {
                const int cx = x + padX + cursorPixelOffset - scrollTextX;
                EmitLineCmd(cx, y + S(6), cx, y + h - S(6), style.text);
            }
        }
        PopClip();

        lastItemActive = focused;
        AdvanceCursor(w, h);
        return changed;
    }

    bool InputTextMultiline(std::string_view idStr, std::string& bufferUtf8, int customWidth = -1,
                            int customHeight = 140, bool readOnly = false) {
        std::string key = "ml_";
        key.append(idStr);
        const uint32_t id   = HashString(key);
        const int availW    = GetAvailWidth();
        const int w         = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        const int botSafe   = S(style.windowPadding) + safeAreaBottom;
        const int h         = (customHeight <= 0) ? std::max(S(80), clientH - cursorY - botSafe) : S(customHeight);
        const int x         = cursorX;
        const int y         = cursorY;
        const bool disabled = IsDisabled();

        float& scrollY     = childScrollMap.try_emplace(id, 0.0f).first->second;
        const bool hovered = RegisterInteractive(x, y, w, h, disabled);
        if (hovered) {
            hoveredChildId = id;
            if (input.pointerClicked && activeDragId == 0) {
                activeScrollChildId = id;
            }
            if (std::abs(input.scrollDeltaY) > 0.001f) {
                scrollY -= input.scrollDeltaY * S(32);
            }
        }

        const bool activate = style.touchMode ? (input.pointerReleased && !input.draggingScroll) : input.pointerClicked;
        if (activate && !disabled && !readOnly && !modalBlocking && !sideMenuBlocking && openComboId == 0) {
            if (hovered) {
                focusedInputId   = id;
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
            hasActiveAnimations    = true;
            if (input.pasteRequested) {
                cursorBlinkStart = NowMs();
                std::string clip = GetClipboardUtf8();
                if (!clip.empty()) {
                    std::erase(clip, '\r');
                    bufferUtf8.append(clip);
                    changed = true;
                }
            }
            if (input.copyRequested) {
                SetClipboardUtf8(bufferUtf8);
            }
            for (int b = 0; b < input.backspaceCount; ++b) {
                cursorBlinkStart = NowMs();
                if (!bufferUtf8.empty()) {
                    PopLastUtf8Char(bufferUtf8);
                    changed = true;
                }
            }
            if (!input.textCommit.empty()) {
                cursorBlinkStart = NowMs();
                bufferUtf8.append(input.textCommit);
                changed = true;
            }
            if (input.confirmPressed) {
                cursorBlinkStart = NowMs();
                bufferUtf8.push_back('\n');
                changed = true;
            }
            if (input.cancelPressed) {
                focusedInputId = 0;
                focused        = false;
                if (onShowKeyboard) onShowKeyboard(false);
            }
        }

        const int pad            = S(10);
        const int scrollBarSpace = S(10);
        const int innerW         = std::max(S(24), w - pad * 2 - scrollBarSpace);
        const int innerLogicalW  = (dpiScale > 0.0f) ? static_cast<int>(innerW / dpiScale) : innerW;
        const auto& lines        = WrapTextCached(bufferUtf8, innerLogicalW, false, 1.0f);

        const int lineH         = S(style.touchMode ? 22 : 20);
        const int totalContentH = static_cast<int>(lines.size()) * lineH + pad * 2;
        const int maxScroll     = std::max(0, totalContentH - h);
        childMaxScrollMap.insert_or_assign(id, static_cast<float>(maxScroll));
        if (changed) scrollY = static_cast<float>(maxScroll);
        scrollY = std::clamp(scrollY, 0.0f, static_cast<float>(maxScroll));

        const float hoverT    = Animate(id, 0, (hovered || focused) ? 1.0f : 0.0f, 16.0f);
        const Color bgCol     = disabled ? style.disabledBg : Color::Lerp(style.frameBg, style.frameHover, hoverT);
        const Color borderCol = focused ? style.borderFocus : style.border;

        EmitRoundRectCmd(x, y, w, h, S(style.rounding), bgCol, borderCol);
        PushClip(x + 2, y + 2, std::max(0, w - 4), std::max(0, h - 4));

        const int drawY    = y + pad - static_cast<int>(std::round(scrollY));
        const Color txtCol = disabled ? style.disabledText : style.text;

        for (size_t i = 0; i < lines.size(); ++i) {
            const int ly = drawY + static_cast<int>(i) * lineH;
            if (ly + lineH >= y && ly <= y + h && !lines.at(i).empty()) {
                EmitTextCmd(x + pad, ly, innerW, lineH, lines.at(i), txtCol, false, TextAlign::Left, 1.0f);
            }
        }

        if (focused) {
            const uint64_t elapsed = NowMs() - cursorBlinkStart;
            if ((elapsed / 500) % 2 == 0) {
                const std::string_view lastLine = lines.empty() ? std::string_view{} : std::string_view(lines.back());
                const int lastLineY = drawY + std::max(0, static_cast<int>(lines.size()) - 1) * lineH;
                const int cx = x + pad + CalcTextWidthRaw(lastLine, false, 1.0f);
                EmitLineCmd(cx, lastLineY + S(2), cx, lastLineY + lineH - S(2), style.text);
            }
        }

        if (maxScroll > 0 && h > S(20)) {
            const int barW = S(5);
            const int barX = x + w - barW - S(3);
            const int barY = y + S(4);
            const int barH = h - S(8);
            const float visibleRatio = std::clamp(static_cast<float>(h) / static_cast<float>(totalContentH), 0.12f, 1.0f);
            const int grabH          = std::max(S(16), static_cast<int>(std::round(barH * visibleRatio)));
            const float scrollRatio  = scrollY / static_cast<float>(maxScroll);
            const int grabY          = barY + static_cast<int>(std::round((barH - grabH) * scrollRatio));
            EmitRoundRectCmd(barX, barY, barW, barH, barW / 2, style.scrollbarBg, style.scrollbarBg);
            EmitRoundRectCmd(barX, grabY, barW, grabH, barW / 2, style.scrollbarGrab, style.scrollbarGrab);
        }

        PopClip();

        lastItemActive = focused;
        AdvanceCursor(w, h);
        return changed;
    }

    // --- CONTROLES DE AÇÃO & ALTERNÂNCIA ---

    bool Checkbox(std::string_view labelUtf8, bool& value) {
        std::string tag = "chk_";
        tag.append(labelUtf8);
        const uint32_t id = MakeWidgetId(tag);
        const std::string_view disp = StripIdSuffix(labelUtf8);
        const int boxSz    = S(style.touchMode ? 22 : 18);
        const int h        = S(style.touchMode ? 30 : 24);
        const int gap      = S(style.touchMode ? 10 : 8);
        const int textW    = CalcTextWidthRaw(disp, false, 1.0f);
        const int totalW   = std::min(boxSz + gap + textW + S(4), GetAvailWidth());
        const int x        = cursorX;
        const int y        = cursorY;
        const bool disabled = IsDisabled();

        const bool hovered = RegisterInteractive(x, y, totalW, h, disabled);
        const bool clicked = hovered && (style.touchMode ? (input.pointerReleased && !input.draggingScroll) : input.pointerClicked);
        if (clicked) value = !value;

        const float hoverT = Animate(id, 0, (hovered && (!style.touchMode || input.pointerDown)) ? 1.0f : 0.0f, 16.0f);
        const float checkT = Animate(id, 1, value ? 1.0f : 0.0f, 18.0f);

        const Color bgCol   = disabled ? style.disabledBg : Color::Lerp(style.frameBg, style.frameHover, hoverT);
        const Color txtCol  = disabled ? style.disabledText : style.text;
        const Color baseChk = disabled ? style.disabledText : style.checkMark;
        const Color chkCol  = Color::Lerp(bgCol, baseChk, checkT);

        const int boxY = y + (h - boxSz) / 2;
        EmitRoundRectCmd(x, boxY, boxSz, boxSz, S(style.touchMode ? 5 : 4), bgCol, style.border);
        if (checkT > 0.02f) {
            EmitCheckmarkCmd(x, boxY, boxSz, bgCol, chkCol);
        }
        EmitTextCmd(x + boxSz + gap, y, std::max(0, totalW - boxSz - gap), h, disp, txtCol, false, TextAlign::Left, 1.0f);

        lastItemActive = hovered && input.pointerDown;
        AdvanceCursor(totalW, h);
        return clicked;
    }

    bool ToggleSwitch(std::string_view labelUtf8, bool& value) {
        std::string tag = "tgl_";
        tag.append(labelUtf8);
        const uint32_t id = MakeWidgetId(tag);
        const std::string_view disp = StripIdSuffix(labelUtf8);
        const int swW      = S(style.touchMode ? 44 : 38);
        const int swH      = S(style.touchMode ? 24 : 20);
        const int h        = S(style.touchMode ? 30 : 24);
        const int gap      = S(style.touchMode ? 10 : 8);
        const int textW    = disp.empty() ? 0 : (CalcTextWidthRaw(disp, false, 1.0f) + gap);
        const int totalW   = std::min(swW + textW + S(4), GetAvailWidth());
        const int x        = cursorX;
        const int y        = cursorY;
        const bool disabled = IsDisabled();

        const bool hovered = RegisterInteractive(x, y, totalW, h, disabled);
        const bool clicked = hovered && (style.touchMode ? (input.pointerReleased && !input.draggingScroll) : input.pointerClicked);
        if (clicked) value = !value;

        const float hoverT  = Animate(id, 0, (hovered && (!style.touchMode || input.pointerDown)) ? 1.0f : 0.0f, 16.0f);
        const float switchT = Animate(id, 1, value ? 1.0f : 0.0f, 18.0f);

        const Color offBg     = Color::Lerp(style.frameBg, style.frameHover, hoverT);
        const Color onBg      = Color::Lerp(style.toggleActive, style.toggleHover, hoverT);
        const Color trackCol  = disabled ? style.disabledBg : Color::Lerp(offBg, onBg, switchT);
        const Color knobOnCol = (currentTheme == Theme::LightGlass) ? Color(255, 255, 255, 255) : style.text;
        const Color knobCol   = disabled ? style.disabledText : Color::Lerp(style.textDim, knobOnCol, switchT);
        const Color txtCol    = disabled ? style.disabledText : style.text;

        const int swY       = y + (h - swH) / 2;
        const int pad       = S(3);
        const int knobSz    = swH - pad * 2;
        const int maxTravel = swW - knobSz - pad * 2;
        const int knobX     = x + pad + static_cast<int>(std::round(maxTravel * switchT));

        EmitRoundRectCmd(x, swY, swW, swH, swH / 2, trackCol, disabled ? style.border : trackCol);
        EmitRoundRectCmd(knobX, swY + pad, knobSz, knobSz, knobSz / 2, knobCol, knobCol);

        if (!disp.empty() && totalW > swW + gap) {
            EmitTextCmd(x + swW + gap, y, totalW - swW - gap, h, disp, txtCol, false, TextAlign::Left, 1.0f);
        }

        lastItemActive = hovered && input.pointerDown;
        AdvanceCursor(totalW, h);
        return clicked;
    }

    bool Button(std::string_view labelUtf8, int customW = 0, int customH = 0,
                Color customBg = Color(0, 0, 0, 0), Color customHover = Color(0, 0, 0, 0)) {
        std::string tag = "btn_";
        tag.append(labelUtf8);
        const uint32_t id = MakeWidgetId(tag);
        const std::string_view disp = StripIdSuffix(labelUtf8);
        const int availW = GetAvailWidth();
        int w = (customW > 0) ? std::min(S(customW), availW)
                              : std::min(CalcTextWidthRaw(disp, true, 1.0f) + S(style.framePaddingX * 2), availW);
        if (customW == -1) w = availW;
        const int h = (customH > 0) ? S(customH) : S(style.controlHeight);
        const int x = cursorX;
        const int y = cursorY;
        const bool disabled = IsDisabled();

        const bool hovered = RegisterInteractive(x, y, w, h, disabled);
        const bool pressed = hovered && input.pointerDown && !input.draggingScroll;
        const bool clicked = hovered && (style.touchMode ? (input.pointerReleased && !input.draggingScroll) : input.pointerClicked);
        if (clicked && style.touchMode) {
            input.pointerReleased = false;
        }

        const float hoverT = Animate(id, 0, (hovered && (!style.touchMode || pressed)) ? 1.0f : 0.0f, 16.0f);
        const float pressT = Animate(id, 1, pressed ? 1.0f : 0.0f, 22.0f);

        const Color cNormal   = (customBg.a > 0) ? customBg : style.button;
        const Color cHover    = (customHover.a > 0) ? customHover : style.buttonHover;
        const Color activeCol = Color::Lerp(Color::Lerp(cNormal, cHover, hoverT), style.buttonActive, pressT);
        const Color bgCol     = disabled ? style.disabledBg : activeCol;

        const Color autoTxt = (bgCol.Luma() < 145.0f) ? Color(246, 243, 244, 255) : Color(26, 32, 44, 255);
        const Color txtCol  = disabled ? style.disabledText : autoTxt;

        if (!disabled && customBg.a == 0) {
            const Color endCol = Color::Lerp(style.buttonGradEnd, style.buttonHover, hoverT);
            EmitMeshRectCmd(x, y, w, h, S(style.rounding), bgCol, endCol, style.buttonRimTop);
        } else {
            EmitRoundRectCmd(x, y, w, h, S(style.rounding), bgCol, disabled ? style.border : bgCol);
        }

        const int pad = S(4);
        PushClip(x + pad, y, std::max(0, w - pad * 2), h);
        EmitTextCmd(x + pad, y, std::max(0, w - pad * 2), h, disp, txtCol, true, TextAlign::Center, 1.0f);
        PopClip();

        lastItemActive = pressed;
        AdvanceCursor(w, h);
        return clicked;
    }

    bool ToggleButton(std::string_view labelUtf8, bool active, int customW = 0, int customH = 0) {
        if (active) {
            return Button(labelUtf8, customW, customH, style.toggleActive, style.toggleHover);
        }
        return Button(labelUtf8, customW, customH);
    }

    bool ThemeSwitcherButton(int customW = 115, int customH = 34) {
        if (Button(GetCurrentThemeName(), customW, customH)) {
            CycleTheme();
            RequestRedraw(true);
            return true;
        }
        return false;
    }

    int ButtonRow(std::span<const std::string> labels, int customHeight = 0) {
        if (labels.empty()) return -1;
        const int count   = static_cast<int>(labels.size());
        const int totalW  = GetAvailWidth();
        const int spacing = S(style.itemSpacingX);
        const int btnW    = std::max(S(30), (totalW - spacing * (count - 1)) / count);
        const int startX  = cursorX;
        const int startY  = cursorY;
        int clickedIndex  = -1;

        for (int i = 0; i < count; ++i) {
            cursorX = startX + i * (btnW + spacing);
            cursorY = startY;
            const int curW     = (i == count - 1) ? std::max(btnW, (startX + totalW) - cursorX) : btnW;
            const int logicalW = (dpiScale > 0.0f) ? static_cast<int>(std::round(curW / dpiScale)) : curW;
            const auto& lbl    = *std::next(labels.begin(), static_cast<ptrdiff_t>(i));
            if (Button(lbl, logicalW, customHeight)) {
                clickedIndex = i;
            }
        }
        return clickedIndex;
    }

    // --- NAVEGAÇÃO, LISTAS & SEÇÕES RETRÁTEIS ---

    bool TabBar(int& currentTab, std::span<const std::string> labels, int customHeight = 0) {
        if (labels.empty()) return false;
        const int count   = static_cast<int>(labels.size());
        const int totalW  = GetAvailWidth();
        const int h       = (customHeight > 0) ? S(customHeight) : S(style.touchMode ? 38 : 32);
        const int x       = cursorX;
        const int y       = cursorY;
        const int spacing = S(4);
        const int tabW    = std::max(S(30), (totalW - spacing * (count - 1)) / count);
        const bool disabled = IsDisabled();
        bool changed      = false;

        for (int i = 0; i < count; ++i) {
            const uint32_t id           = MakeWidgetId("tab_" + std::to_string(i));
            const auto& rawLabel        = *std::next(labels.begin(), static_cast<ptrdiff_t>(i));
            const std::string_view disp = StripIdSuffix(rawLabel);
            const int tx                = x + i * (tabW + spacing);
            const int curW              = (i == count - 1) ? std::max(tabW, (x + totalW) - tx) : tabW;
            const bool isSelected       = (currentTab == i);

            const bool hovered = RegisterInteractive(tx, y, curW, h, disabled);
            const bool clicked = hovered && (style.touchMode ? (input.pointerReleased && !input.draggingScroll) : input.pointerClicked);
            if (clicked && currentTab != i) {
                currentTab = i;
                changed    = true;
            }

            const float hoverT  = Animate(id, 0, (hovered && (!style.touchMode || input.pointerDown)) ? 1.0f : 0.0f, 16.0f);
            const float activeT = Animate(id, 1, isSelected ? 1.0f : 0.0f, 18.0f);

            const Color baseBg      = Color::Lerp(style.frameBg, style.frameHover, hoverT);
            const Color activeBg    = Color::Lerp(style.toggleActive, style.toggleHover, hoverT);
            const Color bgCol       = disabled ? style.disabledBg : Color::Lerp(baseBg, activeBg, activeT);
            const Color selectedTxt = (currentTheme == Theme::LightGlass) ? Color(255, 255, 255, 255) : style.text;
            const Color txtCol      = disabled ? style.disabledText : (isSelected ? selectedTxt : Color::Lerp(style.textDim, style.text, hoverT));

            if (!disabled && isSelected) {
                EmitMeshRectCmd(tx, y, curW, h, S(style.rounding), bgCol, style.buttonGradEnd, style.borderFocus);
            } else {
                EmitRoundRectCmd(tx, y, curW, h, S(style.rounding), bgCol, style.border);
            }

            const int pad = S(4);
            PushClip(tx + pad, y, std::max(0, curW - pad * 2), h);
            EmitTextCmd(tx + pad, y, std::max(0, curW - pad * 2), h, disp, txtCol, isSelected, TextAlign::Center, 1.0f);
            PopClip();
        }

        lastItemActive = false;
        AdvanceCursor(totalW, h);
        return changed;
    }

    bool SegmentedControl(int& currentIndex, std::span<const std::string> options, int customWidth = -1, int customHeight = 0) {
        if (options.empty()) return false;
        const int count  = static_cast<int>(options.size());
        const int availW = GetAvailWidth();
        const int totalW = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        const int h      = (customHeight > 0) ? S(customHeight) : S(style.touchMode ? 36 : 30);
        const int x      = cursorX;
        const int y      = cursorY;
        const int segW   = std::max(S(26), totalW / count);
        const bool disabled = IsDisabled();
        bool changed     = false;

        EmitRoundRectCmd(x, y, totalW, h, S(style.rounding), style.frameBg, style.border);

        for (int i = 0; i < count; ++i) {
            const uint32_t id           = MakeWidgetId("seg_" + std::to_string(i));
            const auto& rawOpt          = *std::next(options.begin(), static_cast<ptrdiff_t>(i));
            const std::string_view disp = StripIdSuffix(rawOpt);
            const int sx                = x + i * segW;
            const int curW              = (i == count - 1) ? std::max(segW, (x + totalW) - sx) : segW;
            const bool isSelected       = (currentIndex == i);

            const bool hovered = RegisterInteractive(sx, y, curW, h, disabled);
            const bool clicked = hovered && (style.touchMode ? (input.pointerReleased && !input.draggingScroll) : input.pointerClicked);
            if (clicked && currentIndex != i) {
                currentIndex = i;
                changed      = true;
            }

            const float hoverT  = Animate(id, 0, (hovered && (!style.touchMode || input.pointerDown)) ? 1.0f : 0.0f, 16.0f);
            const float activeT = Animate(id, 1, isSelected ? 1.0f : 0.0f, 18.0f);

            const Color activeBg    = Color::Lerp(style.toggleActive, style.toggleHover, hoverT);
            const Color hoverBg     = style.frameHover.WithAlpha(static_cast<uint8_t>(hoverT * 180.0f));
            const Color segCol      = disabled ? style.disabledBg : Color::Lerp(hoverBg, activeBg, activeT);
            const Color selectedTxt = (currentTheme == Theme::LightGlass) ? Color(255, 255, 255, 255) : style.text;
            const Color txtCol      = disabled ? style.disabledText : (isSelected ? selectedTxt : Color::Lerp(style.textDim, style.text, hoverT));

            if (activeT > 0.02f || hoverT > 0.02f) {
                const int pad = S(3);
                const int rx  = sx + pad;
                const int ry  = y + pad;
                const int rw  = std::max(0, curW - pad * 2);
                const int rh  = std::max(0, h - pad * 2);
                const int rr  = std::max(2, S(style.rounding) - 2);
                if (!disabled && isSelected) {
                    EmitMeshRectCmd(rx, ry, rw, rh, rr, segCol, style.buttonGradEnd, Color(0, 0, 0, 0));
                } else {
                    EmitRoundRectCmd(rx, ry, rw, rh, rr, segCol, segCol);
                }
            }

            const int pad = S(4);
            PushClip(sx + pad, y, std::max(0, curW - pad * 2), h);
            EmitTextCmd(sx + pad, y, std::max(0, curW - pad * 2), h, disp, txtCol, isSelected, TextAlign::Center, 1.0f);
            PopClip();
        }

        lastItemActive = false;
        AdvanceCursor(totalW, h);
        return changed;
    }

    bool SelectableRow(std::string_view titleUtf8, std::string_view subtitleUtf8 = "", bool selected = false, int customHeight = 0) {
        std::string tag = "row_";
        tag.append(titleUtf8);
        const uint32_t id = MakeWidgetId(tag);
        const std::string_view dispTitle = StripIdSuffix(titleUtf8);
        const std::string_view dispSub   = StripIdSuffix(subtitleUtf8);
        const int w = GetAvailWidth();
        const int h = (customHeight > 0) ? S(customHeight) : S(style.rowHeight);
        const int x = cursorX;
        const int y = cursorY;
        const bool disabled = IsDisabled();

        const bool hovered = RegisterInteractive(x, y, w, h, disabled);
        const bool clicked = hovered && (style.touchMode
            ? (input.pointerReleased && !input.draggingScroll && !input.endedAfterDrag)
            : input.pointerClicked);

        const float hoverT = Animate(id, 0, (hovered && (!style.touchMode || (input.pointerDown && !input.draggingScroll))) ? 1.0f : 0.0f, 16.0f);
        const float selT   = Animate(id, 1, selected ? 1.0f : 0.0f, 18.0f);

        const Color baseCol = Color::Lerp(style.panelBg, style.frameHover, hoverT);
        const Color selCol  = Color::Lerp(style.toggleActive, style.toggleHover, hoverT);
        const Color bgCol   = disabled ? style.disabledBg : Color::Lerp(baseCol, selCol, selT * 0.45f);
        const Color bdrCol  = selected ? style.borderFocus : style.border;

        EmitRoundRectCmd(x, y, w, h, S(style.rounding), bgCol, bdrCol);
        const int padX   = S(12);
        const int subW   = dispSub.empty() ? 0 : (CalcTextWidthRaw(dispSub, false, 1.0f) + S(12));
        const int titleW = std::max(0, w - padX * 2 - subW);
        EmitTextCmd(x + padX, y, titleW, h, dispTitle, disabled ? style.disabledText : style.text, true, TextAlign::Left, 1.0f);
        if (subW > 0) {
            EmitTextCmd(x + w - padX - subW, y, subW, h, dispSub, style.textDim, false, TextAlign::Right, 1.0f);
        }

        lastItemActive = hovered && input.pointerDown;
        AdvanceCursor(w, h);
        return clicked;
    }

    bool CollapsingHeader(std::string_view labelUtf8, bool defaultOpen = false) {
        std::string key = "hdr_";
        key.append(labelUtf8);
        const uint32_t id = HashString(key);
        auto it = collapsingStateMap.find(id);
        if (it == collapsingStateMap.end()) {
            it = collapsingStateMap.emplace(id, defaultOpen).first;
        }
        bool& isOpen = it->second;

        const std::string_view disp = StripIdSuffix(labelUtf8);
        const int w = GetAvailWidth();
        const int h = S(style.touchMode ? 36 : 30);
        const int x = cursorX;
        const int y = cursorY;
        const bool disabled = IsDisabled();

        const bool hovered = RegisterInteractive(x, y, w, h, disabled);
        const bool clicked = hovered && (style.touchMode ? (input.pointerReleased && !input.draggingScroll) : input.pointerClicked);
        if (clicked) {
            isOpen = !isOpen;
        }

        const float hoverT = Animate(id, 0, (hovered && (!style.touchMode || !input.draggingScroll)) ? 1.0f : 0.0f, 18.0f);
        const float openT  = Animate(id, 1, isOpen ? 1.0f : 0.0f, 18.0f);
        const Color bgCol  = disabled ? style.disabledBg : Color::Lerp(style.panelBg, style.frameHover, std::max(hoverT, openT * 0.35f));
        const Color bdrCol = isOpen ? style.borderFocus : style.border;

        EmitRoundRectCmd(x, y, w, h, S(style.rounding), bgCol, bdrCol);
        const int arrowW = S(26);
        EmitComboArrowCmd(x + S(4), y, arrowW, h, isOpen, disabled ? style.disabledText : style.accent);
        EmitTextCmd(x + arrowW + S(4), y, std::max(0, w - arrowW - S(12)), h, disp,
                    disabled ? style.disabledText : style.text, true, TextAlign::Left, 1.0f);

        lastItemActive = hovered && input.pointerDown;
        AdvanceCursor(w, h);
        return isOpen;
    }

    // --- COMBO (COM ALTURA MÁXIMA E SCROLL INTERNO) & SLIDERS ---

    bool Combo(std::string_view idStr, int& currentIndex, std::span<const std::string> items, int customWidth = -1) {
        std::string key = "cmb_";
        key.append(idStr);
        const uint32_t id   = HashString(key);
        const int availW    = GetAvailWidth();
        const int w         = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        const int h         = S(style.controlHeight);
        const int x         = cursorX;
        const int y         = cursorY;
        const bool disabled = IsDisabled();

        bool isOpen = (openComboId == id);
        const bool canInteract = !disabled && !modalBlocking && !sideMenuBlocking && (openComboId == 0 || isOpen);

        if (canInteract && IsInsideActiveClip(x, y, w, h)) {
            interactiveRects.push_back({ x, y, x + w, y + h });
        }

        const bool hovered  = canInteract && IsPointerInRect(x, y, w, h) && IsInsideActiveClip(x, y, w, h);
        const bool toggleOp = hovered && (style.touchMode ? (input.pointerReleased && !input.draggingScroll) : input.pointerClicked);
        if (toggleOp) {
            openComboId = isOpen ? 0 : id;
            isOpen      = (openComboId == id);
            if (isOpen) {
                comboScrollMap.insert_or_assign(id, 0.0f);
            }
            if (style.touchMode) input.pointerReleased = false;
            else input.pointerClicked = false;
        }

        const float hoverT    = Animate(id, 0, (hovered || isOpen) ? 1.0f : 0.0f, 16.0f);
        const Color bgCol     = disabled ? style.disabledBg : Color::Lerp(style.frameBg, style.frameHover, hoverT);
        const Color borderCol = isOpen ? style.borderFocus : style.border;

        const std::string_view preview = (!items.empty() && currentIndex >= 0 && currentIndex < static_cast<int>(items.size()))
            ? StripIdSuffix(*std::next(items.begin(), static_cast<ptrdiff_t>(currentIndex)))
            : std::string_view("Select");

        EmitRoundRectCmd(x, y, w, h, S(style.rounding), bgCol, borderCol);
        const int arrowW = S(style.touchMode ? 28 : 24);
        const int textW  = std::max(0, w - arrowW - S(10));
        PushClip(x + S(10), y, textW, h);
        EmitTextCmd(x + S(10), y, textW, h, preview, disabled ? style.disabledText : style.text, false, TextAlign::Left, 1.0f);
        PopClip();
        EmitComboArrowCmd(x + w - arrowW, y, arrowW, h, isOpen, disabled ? style.disabledText : style.textDim);

        bool selectionChanged = false;
        if (isOpen && !items.empty()) {
            const int itemH      = S(style.touchMode ? 36 : 28);
            const int padV       = S(6);
            const int totalListH = static_cast<int>(items.size()) * itemH + padV;
            const int maxVisH    = std::max(itemH + padV, std::min(S(style.comboMaxVisible * (style.touchMode ? 36 : 28)) + padV, clientH / 2));
            const int dropH      = std::min(totalListH, maxVisH);
            const int maxScroll  = std::max(0, totalListH - dropH);

            int dropY = y + h + S(4);
            const int bottomSafe = std::max(S(6), safeAreaBottom);
            const int topSafe    = std::max(S(6), safeAreaTop);
            if (dropY + dropH > clientH - bottomSafe && y - dropH - S(4) >= topSafe) {
                dropY = y - dropH - S(4);
            }

            interactiveRects.push_back({ x, dropY, x + w, dropY + dropH });

            float& scrollY = comboScrollMap.try_emplace(id, 0.0f).first->second;
            if (IsPointerInRect(x, dropY, w, dropH) && std::abs(input.scrollDeltaY) > 0.001f && maxScroll > 0) {
                scrollY -= input.scrollDeltaY * itemH;
            }
            scrollY = std::clamp(scrollY, 0.0f, static_cast<float>(maxScroll));

            const int scrollBarW = (maxScroll > 0) ? S(6) : 0;
            const int optW       = std::max(0, w - S(6) - scrollBarW);
            int hoveredOption    = -1;

            for (int i = 0; i < static_cast<int>(items.size()); ++i) {
                const int optY = dropY + S(3) + i * itemH - static_cast<int>(std::round(scrollY));
                if (optY + itemH < dropY || optY > dropY + dropH) continue;
                if (IsPointerInRect(x + S(3), std::max(dropY, optY), optW, std::min(itemH, dropY + dropH - optY))) {
                    hoveredOption = i;
                    const bool picked = style.touchMode ? (input.pointerReleased && !input.draggingScroll) : input.pointerClicked;
                    if (picked) {
                        if (currentIndex != i) {
                            currentIndex     = i;
                            selectionChanged = true;
                        }
                        openComboId = 0;
                        if (style.touchMode) input.pointerReleased = false;
                        else input.pointerClicked = false;
                    }
                }
            }

            const bool outsideClick = style.touchMode ? (input.pointerReleased && !input.draggingScroll) : input.pointerClicked;
            if (outsideClick && !IsPointerInRect(x, dropY, w, dropH) && !hovered) {
                openComboId = 0;
            }

            EmitRoundRectCmd(x + S(2), dropY + S(3), w, dropH, S(style.rounding), Color(10, 10, 14, 210), Color(10, 10, 14, 210), &comboCmds);
            EmitRoundRectCmd(x, dropY, w, dropH, S(style.rounding), style.popupBg, style.borderFocus, &comboCmds);

            DrawCmd clipIn{};
            clipIn.op = DrawOp::PushClip;
            clipIn.x  = x + 2;
            clipIn.y  = dropY + 2;
            clipIn.w  = std::max(0, w - 4);
            clipIn.h  = std::max(0, dropH - 4);
            comboCmds.push_back(clipIn);

            for (int i = 0; i < static_cast<int>(items.size()); ++i) {
                const int optY = dropY + S(3) + i * itemH - static_cast<int>(std::round(scrollY));
                if (optY + itemH < dropY || optY > dropY + dropH) continue;
                if (i == hoveredOption && (!style.touchMode || input.pointerDown)) {
                    EmitRoundRectCmd(x + S(3), optY, optW, itemH, S(4), style.buttonHover, style.buttonHover, &comboCmds);
                } else if (i == currentIndex) {
                    EmitRoundRectCmd(x + S(3), optY, optW, itemH, S(4), style.frameHover, style.frameHover, &comboCmds);
                }
                const std::string_view optLabel = StripIdSuffix(*std::next(items.begin(), static_cast<ptrdiff_t>(i)));
                EmitTextCmd(x + S(10), optY, std::max(0, optW - S(14)), itemH, optLabel, style.text, i == currentIndex, TextAlign::Left, 1.0f, &comboCmds);
            }

            if (maxScroll > 0) {
                const int barX = x + w - scrollBarW - S(2);
                const int barY = dropY + S(4);
                const int barH = dropH - S(8);
                const float visRatio = std::clamp(static_cast<float>(dropH) / static_cast<float>(totalListH), 0.15f, 1.0f);
                const int grabH      = std::max(S(14), static_cast<int>(std::round(barH * visRatio)));
                const int grabY      = barY + static_cast<int>(std::round((barH - grabH) * (scrollY / static_cast<float>(maxScroll))));
                EmitRoundRectCmd(barX, barY, S(4), barH, S(2), style.scrollbarBg, style.scrollbarBg, &comboCmds);
                EmitRoundRectCmd(barX, grabY, S(4), grabH, S(2), style.scrollbarGrab, style.scrollbarGrab, &comboCmds);
            }

            DrawCmd clipOut{};
            clipOut.op = DrawOp::PopClip;
            comboCmds.push_back(clipOut);
        }

        lastItemActive = isOpen;
        AdvanceCursor(w, h);
        return selectionChanged;
    }

    bool SliderFloat(float& value, float minVal, float maxVal, int customWidth = -1, int customHeight = 0,
                     std::string_view overlayUtf8 = "", bool* outIsDragging = nullptr) {
        const uint32_t id   = MakeWidgetId("sldf");
        const int availW    = GetAvailWidth();
        const int w         = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        const int h         = (customHeight > 0) ? S(customHeight) : S(style.touchMode ? 28 : 24);
        const int x         = cursorX;
        const int y         = cursorY;
        const bool disabled = IsDisabled();

        const bool hovered = RegisterInteractive(x, y, w, h, disabled);
        if (hovered && input.pointerClicked) {
            activeDragId         = id;
            activeScrollChildId  = 0;
            input.draggingScroll = false;
        }
        if (!input.pointerDown && activeDragId == id) {
            activeDragId = 0;
        }

        const bool dragging = (activeDragId == id);
        if (outIsDragging) *outIsDragging = dragging;

        bool changed = false;
        if (dragging && w > 0 && maxVal > minVal) {
            const float t      = std::clamp(static_cast<float>(input.pointerPos.x - x) / static_cast<float>(w), 0.0f, 1.0f);
            const float newVal = minVal + t * (maxVal - minVal);
            if (std::abs(newVal - value) > 0.0001f) {
                value   = newVal;
                changed = true;
            }
        }

        const float norm   = (maxVal > minVal) ? std::clamp((value - minVal) / (maxVal - minVal), 0.0f, 1.0f) : 0.0f;
        const float hoverT = Animate(id, 0, (hovered || dragging) ? 1.0f : 0.0f, 16.0f);

        const Color trackCol   = disabled ? style.disabledBg : Color::Lerp(style.frameBg, style.frameHover, hoverT);
        const Color fillCol    = disabled ? style.disabledText : style.sliderGrab;
        const Color knobCol    = disabled ? style.disabledText : Color::Lerp(fillCol, style.text, 0.55f);
        const Color overlayCol = (currentTheme == Theme::LightGlass && norm > 0.45f)
            ? Color(248, 250, 253, 255)
            : style.text;

        const int trackH   = std::max(S(style.touchMode ? 16 : 14), h);
        const int trackY   = y + (h - trackH) / 2;
        const int radius   = trackH / 2;
        const int pad      = S(3);
        const int grabSz   = std::max(S(style.touchMode ? 10 : 8), trackH - pad * 2);
        const int rawFillW = static_cast<int>(std::round(w * norm));
        const int grabX    = std::clamp(x + rawFillW - grabSz / 2, x + pad, x + std::max(pad, w - grabSz - pad));
        const int grabY    = trackY + (trackH - grabSz) / 2;
        const int fillW    = (norm <= 0.001f) ? 0 : std::min(w, (grabX - x) + grabSz + pad);

        EmitRoundRectCmd(x, trackY, w, trackH, radius, trackCol, style.border);
        if (fillW > 0) {
            EmitRoundRectCmd(x, trackY, fillW, trackH, radius, fillCol, fillCol);
        }
        EmitRoundRectCmd(grabX, grabY, grabSz, grabSz, grabSz / 2, knobCol, fillCol);

        if (!overlayUtf8.empty()) {
            EmitTextCmd(x, y, w, h, overlayUtf8, overlayCol, true, TextAlign::Center, 1.0f);
        }

        lastItemActive = dragging;
        AdvanceCursor(w, h);
        return changed;
    }

    bool SliderInt(int& value, int minVal, int maxVal, int customWidth = -1, int customHeight = 0,
                   std::string_view suffixUtf8 = "") {
        float fVal          = static_cast<float>(value);
        std::string overlay = std::to_string(value);
        overlay.append(suffixUtf8);
        const bool changed = SliderFloat(fVal, static_cast<float>(minVal), static_cast<float>(maxVal),
                                         customWidth, customHeight, overlay, nullptr);
        const int rounded  = static_cast<int>(std::round(fVal));
        if (rounded != value) {
            value = std::clamp(rounded, minVal, maxVal);
            return true;
        }
        return changed;
    }

    Derived& ProgressBar(float fraction, int customWidth = -1, int customHeight = 0,
                         Color fillCol = Color(0, 0, 0, 0), std::string_view overlayUtf8 = "") {
        fraction               = std::clamp(fraction, 0.0f, 1.0f);
        const int availW       = GetAvailWidth();
        const int w            = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        const int h            = (customHeight > 0) ? S(customHeight) : S(style.touchMode ? 18 : 16);
        const int x            = cursorX;
        const int y            = cursorY;
        const Color barCol     = (fillCol.a > 0) ? fillCol : style.button;
        const Color overlayCol = (currentTheme == Theme::LightGlass && fraction > 0.45f)
            ? Color(248, 250, 253, 255)
            : style.text;

        EmitRoundRectCmd(x, y, w, h, S(4), style.frameBg, style.border);
        const int fillW = static_cast<int>(std::round((w - 2) * fraction));
        if (fillW > 0) {
            EmitRoundRectCmd(x + 1, y + 1, fillW, h - 2, S(4), barCol, barCol);
        }
        if (!overlayUtf8.empty()) {
            EmitTextCmd(x, y, w, h, overlayUtf8, overlayCol, true, TextAlign::Center, 1.0f);
        }

        lastItemActive = false;
        AdvanceCursor(w, h);
        return Self();
    }

    Derived& Spinner(int diameter = 0, Color color = Color(0, 0, 0, 0)) {
        hasActiveAnimations = true;
        const int sz        = (diameter > 0) ? S(diameter) : S(style.touchMode ? 24 : 20);
        const int x         = cursorX;
        const int y         = cursorY;
        const Color col     = (color.a > 0) ? color : style.accent;
        constexpr float tau = 2.0f * std::numbers::pi_v<float>;
        const float angle   = static_cast<float>(NowMs() % 1000ULL) * (tau / 1000.0f);

        const float cx     = x + sz * 0.5f;
        const float cy     = y + sz * 0.5f;
        const float r      = sz * 0.38f;
        constexpr int dots = 8;

        for (int i = 0; i < dots; ++i) {
            const float a          = angle - i * 0.65f;
            const float alphaRatio = 1.0f - (static_cast<float>(i) / static_cast<float>(dots));
            const Color dotCol     = col.ScaleAlpha(alphaRatio);
            const int dotR         = std::max(2, sz / 9);
            const int dx           = static_cast<int>(std::round(cx + std::cos(a) * r)) - dotR;
            const int dy           = static_cast<int>(std::round(cy + std::sin(a) * r)) - dotR;
            EmitRoundRectCmd(dx, dy, dotR * 2, dotR * 2, dotR, dotCol, dotCol);
        }

        lastItemActive = false;
        AdvanceCursor(sz, sz);
        return Self();
    }
};

} // namespace KiraThorneUI
