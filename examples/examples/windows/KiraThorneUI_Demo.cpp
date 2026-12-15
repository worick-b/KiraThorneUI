#include "headers/ktui.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct TaskItem {
    std::string title;
    std::string tag;
    bool done = false;
};

struct ShowcaseState {
    int currentTab = 0;
    int themeIndex = 0;
    bool sideMenuOpen = false;
    bool virtualStressMode = false;

    const std::array<std::string, 4> themeNames{{
        "Silver Fang",
        "Cyber Purple",
        "Velvet Rose",
        "Light Glass"
    }};

    std::string username = "Thunderstruck";
    std::string password = "123456";
    std::string droppedFile = "Drag and drop any file onto this window";
    bool enableTurbo = true;
    bool autoSave = false;
    int targetFps = 30;
    float opacity = 0.85f;
    int qualityMode = 1;
    bool showSpinner = false;

    std::vector<TaskItem> tasks{
        {"Hybrid Direct2D + GDI runtime fallback", "C++20", true},
        {"SideMenu drawer & CollapsingHeader", "New", true},
        {"O(1) ListClipper virtualization", "Perf", true},
        {"Test release build on GitHub Actions", "CI/CD", false}
    };
    int selectedTask = 0;
    std::string newTaskName{};

    std::string multilineNote =
        "Digite ou cole textos longos aqui! Esta caixa possui quebra automatica de linha (WrapTextCached), "
        "rolagem com a roda do mouse e atalhos Ctrl+C / Ctrl+V.\n\n"
        "Experimente tambem o SideMenu no canto superior direito, o CollapsingHeader e a lista virtualizada com ClipList.\n"
        "Caminho longo: C:\\Users\\Thunderstruck\\Documents\\Projetos\\KiraThorneUI\\include\\headers\\ktui.hpp";
};

ShowcaseState g_demo{};
KTUI::Context g_ui{};

void OnFileDropDemo(std::string_view filePath) {
    g_demo.droppedFile.assign(filePath);
    g_ui.Toast("File received via Drag & Drop!", g_ui.style.success);
}

void DrawHamburgerIconWin(int x, int y, int w, int h) {
    if (g_ui.IsUsingD2D()) {
        if (auto* rt = g_ui.GetActiveD2DRenderTarget()) {
            ID2D1SolidColorBrush* rawBrush = nullptr;
            if (SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(0.96f, 0.95f, 0.96f, 1.0f), &rawBrush)) && rawBrush) {
                const float cx = x + w * 0.5f;
                const float cy = y + h * 0.5f;
                const float hw = w * 0.24f;
                const float dy = h * 0.16f;
                rt->DrawLine(D2D1::Point2F(cx - hw, cy - dy), D2D1::Point2F(cx + hw, cy - dy), rawBrush, 2.0f);
                rt->DrawLine(D2D1::Point2F(cx - hw, cy),      D2D1::Point2F(cx + hw, cy),      rawBrush, 2.0f);
                rt->DrawLine(D2D1::Point2F(cx - hw, cy + dy), D2D1::Point2F(cx + hw, cy + dy), rawBrush, 2.0f);
                rawBrush->Release();
            }
        }
    } else if (HDC hdc = GetDC(g_ui.hwnd)) {
        const int cx = x + w / 2;
        const int cy = y + h / 2;
        const int hw = static_cast<int>(w * 0.24f);
        const int dy = static_cast<int>(h * 0.16f);
        HPEN pen = CreatePen(PS_SOLID, 2, RGB(246, 243, 244));
        HGDIOBJ oldP = SelectObject(hdc, pen);
        MoveToEx(hdc, cx - hw, cy - dy, nullptr); LineTo(hdc, cx + hw, cy - dy);
        MoveToEx(hdc, cx - hw, cy,      nullptr); LineTo(hdc, cx + hw, cy);
        MoveToEx(hdc, cx - hw, cy + dy, nullptr); LineTo(hdc, cx + hw, cy + dy);
        SelectObject(hdc, oldP);
        DeleteObject(pen);
        ReleaseDC(g_ui.hwnd, hdc);
    }
}

void RenderControlsTab(KTUI::Context& ctx) {
    if (auto p = ctx.Panel("General Settings")) {
        ctx.Columns(2);

        ctx.Text("User Profile", true);
        ctx.InputText("inp_user", g_demo.username, "Enter your name");
        ctx.Tooltip("Text input with UTF-8, Ctrl+C, and Ctrl+V support");

        ctx.InputText("inp_pass", g_demo.password, "Password", -1, true);
        ctx.Tooltip("Password mode (masks characters with *)");

        ctx.NextColumn();

        ctx.Text("Switches & States", true);
        ctx.ToggleSwitch("Turbo Mode (30 FPS)", g_demo.enableTurbo);
        ctx.Checkbox("Auto-save changes", g_demo.autoSave);

        ctx.Spacing(4);
        const std::array<std::string, 3> qualityOptions{{ "Low", "Medium", "High" }};
        ctx.SegmentedControl(g_demo.qualityMode, qualityOptions);

        ctx.Columns(1);
        ctx.Spacing(4);

        if (ctx.CollapsingHeader("Fine Tuning & Opacity", true)) {
            auto dis = ctx.Disabled(!g_demo.enableTurbo);
            ctx.SliderInt(g_demo.targetFps, 15, 144, -1, 22, " FPS");

            const int pct = static_cast<int>(std::round(g_demo.opacity * 100.0f));
            ctx.SliderFloat(g_demo.opacity, 0.10f, 1.0f, -1, 22, KTUI::FmtInt("Glass Opacity: ", pct, "%"));
        }

        ctx.ProgressBar(g_demo.opacity, -1, 16, KTUI::Color(0, 0, 0, 0), "Synchronized Progress Bar");
    }

    if (auto p2 = ctx.Panel("Drag & Drop and Feedback")) {
        ctx.InputTextReadOnly(g_demo.droppedFile);
        ctx.Spacing(4);

        if (ctx.Button("Show Toast")) {
            ctx.Toast("Floating notification triggered!", ctx.style.warning);
        }
        ctx.SameLine();
        if (ctx.ToggleButton("Toggle Spinner", g_demo.showSpinner)) {
            g_demo.showSpinner = !g_demo.showSpinner;
        }
        if (g_demo.showSpinner) {
            ctx.SameLine();
            ctx.Spinner(24);
        }
    }
}

void RenderListsTab(KTUI::Context& ctx) {
    if (auto p = ctx.Panel("Parent Panel (Nesting + Scroll)")) {
        if (auto sub = ctx.Panel("Add New Task (Nested Panel)", ctx.style.warning)) {
            ctx.InputText("inp_new_task", g_demo.newTaskName, "Task description", 360);
            ctx.SameLineWrap(64);
            if (ctx.Button("Add##add_task", -1, 30) && !g_demo.newTaskName.empty()) {
                g_demo.tasks.push_back({g_demo.newTaskName, "New", false});
                g_demo.newTaskName.clear();
                ctx.Toast("Task added!", ctx.style.success);
            }
        }

        ctx.SeparatorText("Dynamic List with ctx.ID() and ## Suffix");

        if (auto child = ctx.Child("task_list", -1, 210, true)) {
            int indexToDelete = -1;
            const int taskCount = static_cast<int>(g_demo.tasks.size());

            for (int i = 0; i < taskCount; ++i) {
                auto scopeId = ctx.ID(i);
                TaskItem& item = g_demo.tasks.at(static_cast<size_t>(i));

                const std::string statusTag = item.done ? "(Done)" : KTUI::JoinStr("(", item.tag, ")");
                if (ctx.SelectableRow(item.title, statusTag, g_demo.selectedTask == i, 36)) {
                    g_demo.selectedTask = i;
                }

                ctx.Checkbox("Done##chk", item.done);
                ctx.SameLineRight(95);
                if (ctx.Button("Remove##del", 95, 26,
                               KTUI::Color(175, 35, 55, 220),
                               KTUI::Color(215, 45, 70, 250))) {
                    indexToDelete = i;
                }
                ctx.Separator();
            }

            if (indexToDelete >= 0) {
                g_demo.tasks.erase(std::next(g_demo.tasks.begin(), static_cast<ptrdiff_t>(indexToDelete)));
                if (g_demo.selectedTask >= static_cast<int>(g_demo.tasks.size())) {
                    g_demo.selectedTask = std::max(0, static_cast<int>(g_demo.tasks.size()) - 1);
                }
                ctx.Toast("Item safely removed.");
            }
        }

        ctx.Spacing(4);
        ctx.ToggleSwitch("Virtualized List Stress Test (500 Items via ClipList)", g_demo.virtualStressMode);
        if (g_demo.virtualStressMode) {
            constexpr int kTotalVirtual = 500;
            if (auto vChild = ctx.Child("virtual_list", -1, 145, true)) {
                const auto clip = ctx.ClipList(kTotalVirtual, 34);
                for (int i = clip.first; i < clip.last; ++i) {
                    auto idScope = ctx.ID(i);
                    const std::string rowTitle = KTUI::FmtInt("Virtual Node #", i + 1);
                    const std::string rowTag   = KTUI::FmtInt("Bucket ", i % 16);
                    if (ctx.SelectableRow(rowTitle, rowTag, false, 34)) {
                        ctx.Toast(KTUI::FmtInt("Clicked virtual item #", i + 1));
                    }
                }
                ctx.EndClipList(kTotalVirtual, clip.last, 34);
            }
        }
    }
}

void RenderBackendTab(KTUI::Context& ctx, bool isD2D) {
    if (auto p = ctx.Panel("Hybrid Graphics & Multiline Text Box")) {
        ctx.KeyValue("Active Backend",
                     isD2D ? "Direct2D + DirectWrite (Hardware / WARP)" : "Win32 GDI Fallback (WinPE Ready)",
                     isD2D ? ctx.style.success : ctx.style.warning);

        ctx.TextWrapped("Este paragrafo usa ctx.TextWrapped() com cache automatico (WrapTextCached), "
                        "ajustando-se perfeitamente a largura da janela sem vazar para a direita.",
                        ctx.style.textDim);

        ctx.Spacing(4);
        ctx.InputTextMultiline("demo_multiline", g_demo.multilineNote, -1, 130);
        ctx.Spacing(6);

        const std::array<std::string, 2> backendButtons{{
            isD2D ? "Test GDI Fallback" : "Switch to Direct2D",
            "Open Modal Window"
        }};
        const int act = ctx.ButtonRow(backendButtons, 30);
        if (act == 0) {
            ctx.SwitchBackend(!isD2D);
            ctx.Toast(isD2D ? "Switched to GDI Fallback" : "Switched to Direct2D");
        } else if (act == 1) {
            ctx.OpenPopup("confirm_modal");
        }
    }
}

void RenderShowcase(KTUI::Context& ctx) {
    g_demo.themeIndex = static_cast<int>(ctx.currentTheme);
    const bool isD2D = ctx.IsUsingD2D();

    ctx.AlignText().Text("Theme:", true);
    ctx.SameLine();
    if (ctx.Combo("theme_selector", g_demo.themeIndex, g_demo.themeNames, 175)) {
        ctx.ApplyTheme(static_cast<KTUI::Theme>(g_demo.themeIndex));
        const auto& themeName = g_demo.themeNames.at(static_cast<size_t>(g_demo.themeIndex));
        ctx.Toast(KTUI::JoinStr("Theme switched: ", themeName));
    }

    ctx.SameLineWrap(185);
    ctx.Badge(isD2D ? "C++20 • Direct2D Active" : "C++20 • GDI Fallback",
              isD2D ? ctx.style.success : ctx.style.warning);

    ctx.SameLineRight(36);
    if (ctx.IconButton(36, 30, DrawHamburgerIconWin)) {
        g_demo.sideMenuOpen = !g_demo.sideMenuOpen;
    }

    ctx.Spacing();
    const std::array<std::string, 3> tabLabels{{ "Controls", "Lists", "Wrap & D2D" }};
    ctx.TabBar(g_demo.currentTab, tabLabels);
    ctx.Spacing();

    if (g_demo.currentTab == 0) RenderControlsTab(ctx);
    else if (g_demo.currentTab == 1) RenderListsTab(ctx);
    else if (g_demo.currentTab == 2) RenderBackendTab(ctx, isD2D);

    if (auto drawer = ctx.SideMenu("main_drawer", g_demo.sideMenuOpen, 285)) {
        ctx.TextTitle("Quick Settings Drawer");
        ctx.TextSmall("Click outside or press ESC to dismiss");
        ctx.Separator();

        ctx.Text("Cycle Active Theme:", true);
        if (ctx.ThemeSwitcherButton(-1, 32)) {
            ctx.Toast(KTUI::JoinStr("Theme: ", ctx.GetCurrentThemeName()));
        }

        ctx.Spacing(6);
        ctx.ToggleSwitch("Animated Glass Orbs", ctx.style.enableBackdropAnim);
        ctx.Separator();

        ctx.KeyValue("Graphics API", isD2D ? "Direct2D 1.1" : "Win32 GDI");
        ctx.KeyValue("Active Tab", tabLabels.at(static_cast<size_t>(g_demo.currentTab)));
        ctx.KeyValue("Frame Timer", KTUI::FmtInt("", ctx.GetNextFrameDelayMs(), " ms"));
        ctx.Spacing(10);

        if (ctx.Button("Close Drawer", -1, 32,
                       ctx.style.secondaryBtn, ctx.style.secondaryBtnHover)) {
            g_demo.sideMenuOpen = false;
        }
    }

    if (auto m = ctx.Modal("confirm_modal", 400, 140)) {
        ctx.Text("Confirm Action", true);
        ctx.Spacing(4);
        ctx.TextColored(ctx.style.textDim, "This modal blocks clicks on widgets behind it.");
        ctx.Spacing();

        const std::array<std::string, 2> modalButtons{{ "Confirm", "Cancel" }};
        const int mAct = ctx.ButtonRow(modalButtons, 30);
        if (mAct == 0) {
            ctx.Toast("Confirmed!", ctx.style.success);
            ctx.CloseCurrentPopup();
        } else if (mAct == 1) {
            ctx.CloseCurrentPopup();
        }
    }
}

} // namespace

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    g_ui.ApplyTheme(KTUI::Theme::SilverFang);
    g_ui.EnableThemePersistence(L"KTUIShowcaseHybrid");

    HICON hAppIcon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1));
    if (!g_ui.Create("KTUI - Hybrid Direct2D + GDI Showcase (C++20)", 640, 620, hAppIcon)) {
        return 1;
    }

    g_ui.onFileDrop = OnFileDropDemo;
    g_ui.Run(RenderShowcase);
    return 0;
}

