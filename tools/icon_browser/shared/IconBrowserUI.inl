#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <ranges>
#include <utility>

namespace IconBrowser::Detail {

struct LayoutMetrics {
    static constexpr int kThemeBtnWidthDp     = 145;
    static constexpr int kThemeBtnHeightDp    = 34;
    static constexpr int kBadgeWidthDp        = 120;
    static constexpr int kSectionSpacingDp    = 6;
    static constexpr float kBottomMarginDp    = 10.0f;
    static constexpr int kMinChildHeightDp    = 120;
    static constexpr int kDesktopBreakpointDp = 560;
    static constexpr int kColsDesktop         = 4;
    static constexpr int kColsMobile          = 2;
    static constexpr int kIconBtnHeightDp     = 44;
};

template <typename UiContext>
concept TouchCapableContext = requires(const UiContext& u) {
    { u.safeAreaTop } -> std::convertible_to<int>;
    { u.safeAreaBottom } -> std::convertible_to<int>;
};

template <typename UiContext>
[[nodiscard]] constexpr int GetSafeAreaTopPx(const UiContext& ui) noexcept {
    if constexpr (TouchCapableContext<UiContext>) {
        return ui.safeAreaTop;
    } else {
        return 0;
    }
}

template <typename UiContext>
[[nodiscard]] constexpr int GetSafeAreaBottomPx(const UiContext& ui) noexcept {
    if constexpr (TouchCapableContext<UiContext>) {
        return ui.safeAreaBottom;
    } else {
        return 0;
    }
}

[[nodiscard]] constexpr float SafeDpiScale(float dpiScale) noexcept {
    return (dpiScale > 0.01f) ? dpiScale : 1.0f;
}

[[nodiscard]] constexpr int PxToDp(float px, float dpiScale) noexcept {
    return static_cast<int>(px / SafeDpiScale(dpiScale));
}

template <typename UiContext>
[[nodiscard]] inline std::string FormatIconLabel(std::string_view iconUtf8, std::string_view text) {
    if constexpr (TouchCapableContext<UiContext>) {
        return KTUI::JoinStr(iconUtf8, "  ", text);
    } else {
        (void)iconUtf8;
        return std::string(text);
    }
}

[[nodiscard]] inline bool ContainsIgnoreCase(std::string_view haystack, std::string_view needle) noexcept {
    if (needle.empty()) {
        return true;
    }
    const auto res = std::ranges::search(
        haystack,
        needle,
        [](char a, char b) noexcept {
            return std::tolower(static_cast<unsigned char>(a)) ==
                   std::tolower(static_cast<unsigned char>(b));
        }
    );
    return !res.empty();
}

} // namespace IconBrowser::Detail

namespace IconBrowser {

inline void App::SetCallbacks(PlatformCallbacks callbacks) {
    callbacks_ = std::move(callbacks);
}

inline void App::UpdateFilteredIcons() {
    if (searchQuery_ == lastQuery_) {
        return;
    }
    lastQuery_ = searchQuery_;
    filtered_.clear();
    filtered_.reserve(KTIcons::kAllIcons.size());

    for (const auto& item : KTIcons::kAllIcons) {
        if (Detail::ContainsIgnoreCase(item.name, searchQuery_)) {
            filtered_.push_back(&item);
        }
    }
}

template <typename UiContext>
void App::RenderIconGrid(UiContext& ui) {
    using Metrics = Detail::LayoutMetrics;

    if (filtered_.empty()) {
        ui.TextColored(ui.style.textDim, KTUI::JoinStr("Nenhum ícone encontrado para \"", searchQuery_, "\""));
        return;
    }

    const float scale = Detail::SafeDpiScale(ui.dpiScale);
    const int availW_dp = Detail::PxToDp(static_cast<float>(ui.GetAvailWidth()), scale);
    const int cols = (availW_dp >= Metrics::kDesktopBreakpointDp)
        ? Metrics::kColsDesktop
        : Metrics::kColsMobile;

    const int totalItems = static_cast<int>(filtered_.size());
    const int totalRows = (totalItems + cols - 1) / cols;

    rowLabels_.reserve(static_cast<std::size_t>(cols));

    const auto clip = ui.ClipList(totalRows, Metrics::kIconBtnHeightDp);
    for (int row = clip.first; row < clip.last; ++row) {
        auto rowScope = ui.ID(row);
        rowLabels_.clear();

        const int startIdx = row * cols;
        const int countInRow = std::min(cols, totalItems - startIdx);

        for (int c = 0; c < countInRow; ++c) {
            const auto* icon = filtered_.at(static_cast<std::size_t>(startIdx + c));
            rowLabels_.push_back(Detail::FormatIconLabel<UiContext>(icon->utf8, icon->name));
        }

        const int clickedCol = ui.ButtonRow(rowLabels_, Metrics::kIconBtnHeightDp);
        if (clickedCol >= 0 && clickedCol < countInRow) {
            const auto* chosen = filtered_.at(static_cast<std::size_t>(startIdx + clickedCol));
            const std::string code = KTUI::JoinStr("KTIcons::", chosen->name);

            if (callbacks_.onCopyClipboard) {
                callbacks_.onCopyClipboard(code);
            }
            if (callbacks_.onShowKeyboard) {
                callbacks_.onShowKeyboard(false);
            }
            ui.Toast(KTUI::JoinStr("Copiado: ", code), ui.style.success);
        }
    }
    ui.EndClipList(totalRows, clip.last, Metrics::kIconBtnHeightDp);
}

template <typename UiContext>
void App::Render(UiContext& ui, int viewportWidthPx, int viewportHeightPx) {
    (void)viewportWidthPx;
    using Metrics = Detail::LayoutMetrics;

    const float scale = Detail::SafeDpiScale(ui.dpiScale);
    const int safeTopPx = Detail::GetSafeAreaTopPx(ui);
    if (safeTopPx > 0) {
        const int topDp = Detail::PxToDp(static_cast<float>(safeTopPx), scale);
        if (topDp > 0) {
            ui.Spacing(topDp);
        }
    }

    ui.ThemeSwitcherButton(Metrics::kThemeBtnWidthDp, Metrics::kThemeBtnHeightDp);
    ui.SameLineRight(Metrics::kBadgeWidthDp);
    ui.Badge(KTUI::FmtInt("", filtered_.size(), " icons"), ui.style.accent);
    ui.Spacing(Metrics::kSectionSpacingDp);

    ui.InputText("search_box", searchQuery_, "Buscar ícone (ex: Play, Gamepad, Save)...");
    UpdateFilteredIcons();
    ui.Spacing(Metrics::kSectionSpacingDp);

    const int gridTopPx = ui.GetCursorY();
    const int marginPx = static_cast<int>(Metrics::kBottomMarginDp * scale);
    const int safeBottomPx = Detail::GetSafeAreaBottomPx(ui);
    const int availHeightPx = viewportHeightPx - gridTopPx - safeBottomPx - marginPx;
    const int childHeightDp = std::max(
        Metrics::kMinChildHeightDp,
        Detail::PxToDp(static_cast<float>(availHeightPx), scale)
    );
    const std::string childId = KTUI::FmtInt("grid_view_", filtered_.size());

    if (auto child = ui.Child(childId, -1, childHeightDp, true)) {
        RenderIconGrid(ui);
    }
}

} // namespace IconBrowser
