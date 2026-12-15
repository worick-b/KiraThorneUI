#ifndef KTUI_BACKEND_WINDOWS
#define KTUI_BACKEND_WINDOWS
#endif
#include "ktui/ktui.hpp"

#include <algorithm>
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
    const std::vector<std::string> themeNames{
        "Silver Fang",
        "Cyber Purple",
        "Velvet Rose",
        "Light Glass"
    };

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
        {"Cached word-wrap & multiline text box", "Win32", true},
        {"Dynamic 30 FPS UI / 15 FPS backdrop", "Perf", true},
        {"Test release build on GitHub Actions", "CI/CD", false}
    };
    int selectedTask = 0;
    std::string newTaskName{};

    std::string multilineNote =
        "Digite ou cole textos longos aqui! Esta caixa possui quebra automatica de linha (WrapTextCached), "
        "rolagem com a roda do mouse e atalhos Ctrl+C / Ctrl+V.\n\n"
        "Caminhos longos tambem quebram naturalmente: C:\\Users\\Thunderstruck\\Documents\\Projetos\\KiraThorneUI\\include\\ktui\\ktui.hpp";
};

ShowcaseState g_demo{};
KTUI::Context g_ui{};

void OnFileDropDemo(std::string_view filePath) {
    g_demo.droppedFile.assign(filePath);
    g_ui.Toast("File received via Drag & Drop!", g_ui.style.success);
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
        ctx.SegmentedControl(g_demo.qualityMode, {"Low", "Medium", "High"});

        ctx.Columns(1);
        ctx.SeparatorText("Fine Tuning");

        {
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

        if (auto child = ctx.Child("task_list", -1, 230, true)) {
            int indexToDelete = -1;
            const int taskCount = static_cast<int>(g_demo.tasks.size());

            for (int i = 0; i < taskCount; ++i) {
                auto scopeId = ctx.ID(i);
                TaskItem& item = g_demo.tasks[static_cast<size_t>(i)];

                std::string statusTag = item.done ? "(Done)" : KTUI::JoinStr("(", item.tag, ")");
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
                g_demo.tasks.erase(g_demo.tasks.begin() + indexToDelete);
                if (g_demo.selectedTask >= static_cast<int>(g_demo.tasks.size())) {
                    g_demo.selectedTask = std::max(0, static_cast<int>(g_demo.tasks.size()) - 1);
                }
                ctx.Toast("Item safely removed.");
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

        const int act = ctx.ButtonRow({isD2D ? "Test GDI Fallback" : "Switch to Direct2D", "Open Modal Window"}, 30);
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
    if (ctx.Combo("theme_selector", g_demo.themeIndex, g_demo.themeNames, 195)) {
        ctx.ApplyTheme(static_cast<KTUI::Theme>(g_demo.themeIndex));
        const auto& themeName = g_demo.themeNames[static_cast<size_t>(g_demo.themeIndex)];
        ctx.Toast(KTUI::JoinStr("Theme switched: ", themeName));
    }
    ctx.SameLineWrap(185);
    ctx.Badge(isD2D ? "C++20 • Direct2D Active" : "C++20 • GDI Fallback",
              isD2D ? ctx.style.success : ctx.style.warning);

    ctx.Spacing();
    ctx.TabBar(g_demo.currentTab, {"Controls", "Lists", "Wrap & D2D"});
    ctx.Spacing();

    if (g_demo.currentTab == 0) RenderControlsTab(ctx);
    else if (g_demo.currentTab == 1) RenderListsTab(ctx);
    else if (g_demo.currentTab == 2) RenderBackendTab(ctx, isD2D);

    if (auto m = ctx.Modal("confirm_modal", 400, 140)) {
        ctx.Text("Confirm Action", true);
        ctx.Spacing(4);
        ctx.TextColored(ctx.style.textDim, "This modal blocks clicks on widgets behind it.");
        ctx.Spacing();

        const int mAct = ctx.ButtonRow({"Confirm", "Cancel"}, 30);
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
    if (!g_ui.Create("KTUI - Hybrid Direct2D + GDI Showcase (C++20)", 640, 580, hAppIcon)) {
        return 1;
    }

    g_ui.onFileDrop = OnFileDropDemo;
    g_ui.Run(RenderShowcase);
    return 0;
}
