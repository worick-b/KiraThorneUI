#pragma once

#include "headers/icons.h"
#include "headers/types.hpp"

#include <concepts>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace IconBrowser {

struct PlatformCallbacks {
    std::function<void(std::string_view)> onCopyClipboard;
    std::function<void(bool)> onShowKeyboard;
};

class App {
public:
    void SetCallbacks(PlatformCallbacks callbacks);

    template <typename UiContext>
    void Render(UiContext& ui, int viewportWidthPx, int viewportHeightPx);

private:
    void UpdateFilteredIcons();

    template <typename UiContext>
    void RenderIconGrid(UiContext& ui);

    PlatformCallbacks callbacks_{};
    std::string searchQuery_{};
    std::string lastQuery_{"\x01"};
    std::vector<const KTIcons::IconEntry*> filtered_{};
    std::vector<std::string> rowLabels_{};
};

} // namespace IconBrowser

#include "IconBrowserUI.inl"
