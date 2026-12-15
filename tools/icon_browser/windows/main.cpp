#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#define KTUI_BACKEND_WINDOWS
#include "headers/ktui.hpp"
#include "IconBrowserUI.hpp"

#include <string_view>
#include <windows.h>

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int) {
    KTUI::Context ui{};
    ui.ApplyTheme(KTUI::Theme::SilverFang);
    ui.EnableThemePersistence(L"LucideIconBrowser");

    HICON hAppIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(1));
    if (!ui.Create("Lucide Icon Browser — KiraThorneUI", 840, 640, hAppIcon)) {
        return 1;
    }

    IconBrowser::App browser{};
    browser.SetCallbacks({
        .onCopyClipboard = [&ui](std::string_view text) {
            ui.SetClipboardUtf8(text);
        },
        .onShowKeyboard = nullptr
    });

    ui.Run([&browser](KTUI::Context& ctx) {
        browser.Render(ctx, ctx.GetClientWidth(), ctx.GetClientHeight());
    });

    return 0;
}
