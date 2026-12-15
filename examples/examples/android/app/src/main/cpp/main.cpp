#include <jni.h>
#include <GLES3/gl3.h>
#include "nanovg.h"
#define NANOVG_GLES3_IMPLEMENTATION
#include "nanovg_gl.h"

#define KTUI_BACKEND_ANDROID
#include "headers/ktui.hpp"
#include "headers/icons.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace {

enum class TouchAction : jint { Down = 0, Up = 1, Move = 2 };
enum class SpecialKey : jint { Backspace = 1, Enter = 2 };

struct TaskItem {
    std::string title;
    std::string tag;
    bool done = false;
};

struct DemoState {
    NVGcontext* vg = nullptr;
    KTUI::Context ui{};
    JavaVM* jvm = nullptr;
    jobject activityObj = nullptr;
    jmethodID midRequestRender = nullptr;
    jmethodID midShowKeyboard = nullptr;
    int width = 0;
    int height = 0;

    int currentTab = 0;
    int themeIndex = 0;
    bool sideMenuOpen = false;
    bool virtualStressMode = false;

    std::array<std::string, 4> themeNames{{
        "Silver Fang",
        "Cyber Purple",
        "Velvet Rose",
        "Light Glass"
    }};

    std::string username = "Thunderstruck";
    std::string password = "123456";
    bool gpuAccel = true;
    bool autoSave = false;
    int targetFps = 60;
    float opacity = 0.85f;
    int qualityMode = 1;
    bool showSpinner = false;

    std::vector<TaskItem> tasks{
        {"SideMenu drawer & CollapsingHeader", "New", true},
        {"O(1) ListClipper virtualization", "Perf", true},
        {"LRU 2048x2048 Glyph Atlas + Lucide TTF", "GLES3", true},
        {"Publish automated APK & EXE release", "CI/CD", false}
    };
    int selectedTask = 0;
    std::string newTaskName{};
    std::string noteText =
        "KiraThorneUI C++20 Android!\n"
        "Experimente abrir o SideMenu no topo direito, expandir os CollapsingHeaders ou testar a lista virtualizada com ClipList.\n\n"
        "Caminhos longos tambem quebram naturalmente: /storage/emulated/0/Download/KiraThorneUI/include/headers/ktui.hpp";
};

DemoState g_demo{};

[[nodiscard]] std::string IconLabel(std::string_view iconUtf8, std::string_view text) {
    return KTUI::JoinStr(iconUtf8, "  ", text);
}

void ClearPendingJniException(JNIEnv* env) noexcept {
    if (env && env->ExceptionCheck()) {
        env->ExceptionClear();
    }
}

template <typename Fn>
void WithJNIEnv(Fn&& fn) {
    if (!g_demo.jvm || !g_demo.activityObj) {
        return;
    }
    JNIEnv* env = nullptr;
    bool attached = false;
    void* rawEnv = nullptr;

    if (g_demo.jvm->GetEnv(&rawEnv, JNI_VERSION_1_6) != JNI_OK) {
        if (g_demo.jvm->AttachCurrentThread(&env, nullptr) != JNI_OK) {
            return;
        }
        attached = true;
    } else {
        env = static_cast<JNIEnv*>(rawEnv);
    }

    if (env) {
        fn(env);
        ClearPendingJniException(env);
    }
    if (attached) {
        g_demo.jvm->DetachCurrentThread();
    }
}

void OnRequestRedrawJNI() {
    if (g_demo.midRequestRender) {
        WithJNIEnv([](JNIEnv* env) {
            env->CallVoidMethod(g_demo.activityObj, g_demo.midRequestRender);
        });
    }
}

void OnShowKeyboardJNI(bool show) {
    if (g_demo.midShowKeyboard) {
        WithJNIEnv([show](JNIEnv* env) {
            env->CallVoidMethod(g_demo.activityObj, g_demo.midShowKeyboard, static_cast<jboolean>(show));
        });
    }
}

void ReleaseNativeResources(JNIEnv* env) {
    if (g_demo.vg) {
        nvgDeleteGLES3(g_demo.vg);
        g_demo.vg = nullptr;
    }
    if (env && g_demo.activityObj) {
        env->DeleteGlobalRef(g_demo.activityObj);
        g_demo.activityObj = nullptr;
    }
    g_demo.midRequestRender = nullptr;
    g_demo.midShowKeyboard = nullptr;
}

void DrawHamburgerIconNVG(NVGcontext* vg, int x, int y, int w, int h) {
    if (!vg) return;
    const float cx = x + w * 0.5f;
    const float cy = y + h * 0.5f;
    const float hw = w * 0.24f;
    const float dy = h * 0.16f;

    nvgBeginPath(vg);
    nvgMoveTo(vg, cx - hw, cy - dy);
    nvgLineTo(vg, cx + hw, cy - dy);
    nvgMoveTo(vg, cx - hw, cy);
    nvgLineTo(vg, cx + hw, cy);
    nvgMoveTo(vg, cx - hw, cy + dy);
    nvgLineTo(vg, cx + hw, cy + dy);
    nvgStrokeColor(vg, nvgRGBA(246, 243, 244, 255));
    nvgStrokeWidth(vg, 2.2f);
    nvgLineCap(vg, NVG_ROUND);
    nvgStroke(vg);
}

void RenderControlsTab() {
    if (auto p = g_demo.ui.Panel("General & Video Settings")) {
        g_demo.ui.Text("User Profile", true);
        g_demo.ui.InputText("inp_user", g_demo.username, "Enter username...");
        g_demo.ui.Tooltip("Hold finger for 450ms to view tooltips!");
        g_demo.ui.InputText("inp_pass", g_demo.password, "Password...", -1, true);

        g_demo.ui.Spacing(4);
        g_demo.ui.ToggleSwitch("AMediaCodec Hardware Accel (GPU)", g_demo.gpuAccel);
        g_demo.ui.Checkbox("Auto-save session state", g_demo.autoSave);
        g_demo.ui.Spacing(4);

        const std::array<std::string, 3> qualityOptions{{ "Low", "Medium", "High" }};
        g_demo.ui.SegmentedControl(g_demo.qualityMode, qualityOptions);

        g_demo.ui.Spacing(4);
        if (g_demo.ui.CollapsingHeader("Fine Tuning & Performance", true)) {
            auto dis = g_demo.ui.Disabled(!g_demo.gpuAccel);
            g_demo.ui.SliderInt(g_demo.targetFps, 24, 120, -1, 28, " FPS");
            const int pct = static_cast<int>(std::round(g_demo.opacity * 100.0f));
            g_demo.ui.SliderFloat(g_demo.opacity, 0.10f, 1.0f, -1, 28, KTUI::FmtInt("Glass Opacity: ", pct, "%"));
        }
        g_demo.ui.ProgressBar(g_demo.opacity, -1, 18, KTUI::Color(0, 0, 0, 0), "Synchronized Progress");
    }

    if (auto p2 = g_demo.ui.Panel("Vector Icons (icons.h) & Feedback")) {
        const std::array<std::string, 3> actionButtons{{
            IconLabel(KTIcons::Play, "Play"),
            IconLabel(KTIcons::Save, "Save"),
            "Spinner"
        }};
        const int act = g_demo.ui.ButtonRow(actionButtons, 38);
        if (act == 0) g_demo.ui.Toast("Playback started!", g_demo.ui.style.success);
        else if (act == 1) g_demo.ui.Toast("Settings saved!", g_demo.ui.style.warning);
        else if (act == 2) g_demo.showSpinner = !g_demo.showSpinner;

        if (g_demo.showSpinner) {
            g_demo.ui.Spacing(4);
            g_demo.ui.Spinner(28);
        }
    }
}

void RenderListsAndNotesTab() {
    if (auto p = g_demo.ui.Panel("Dynamic Task List")) {
        g_demo.ui.InputText("inp_new_task", g_demo.newTaskName, "New task description...");
        if (g_demo.ui.Button(IconLabel(KTIcons::PlusSquare, "Add Task"), -1, 38) && !g_demo.newTaskName.empty()) {
            g_demo.tasks.push_back({g_demo.newTaskName, "New", false});
            g_demo.newTaskName.clear();
            g_demo.ui.Toast("Task added!", g_demo.ui.style.success);
        }

        g_demo.ui.SeparatorText("Scrollable Child Container");
        if (auto child = g_demo.ui.Child("task_list", -1, 210, true)) {
            int indexToDelete = -1;
            const int taskCount = static_cast<int>(g_demo.tasks.size());

            for (int i = 0; i < taskCount; ++i) {
                auto scopeId = g_demo.ui.ID(i);
                TaskItem& item = g_demo.tasks.at(static_cast<size_t>(i));

                const std::string statusTag = item.done ? "(Done)" : KTUI::JoinStr("(", item.tag, ")");
                if (g_demo.ui.SelectableRow(item.title, statusTag, g_demo.selectedTask == i, 44)) {
                    g_demo.selectedTask = i;
                }

                g_demo.ui.Checkbox("Completed##chk", item.done);
                g_demo.ui.SameLineRight(105);

                if (g_demo.ui.Button(IconLabel(KTIcons::Trash2, "Remove##del"), 105, 30,
                                     KTUI::Color(175, 35, 55, 230),
                                     KTUI::Color(215, 45, 70, 250))) {
                    indexToDelete = i;
                }
                g_demo.ui.Separator();
            }

            if (indexToDelete >= 0) {
                g_demo.tasks.erase(std::next(g_demo.tasks.begin(), static_cast<ptrdiff_t>(indexToDelete)));
                if (g_demo.selectedTask >= static_cast<int>(g_demo.tasks.size())) {
                    g_demo.selectedTask = std::max(0, static_cast<int>(g_demo.tasks.size()) - 1);
                }
                g_demo.ui.Toast("Task removed.");
            }
        }
    }

    if (auto pClip = g_demo.ui.Panel("Virtualized List (O(1) ListClipper)")) {
        g_demo.ui.ToggleSwitch("500-Item Virtual Stress Test", g_demo.virtualStressMode);
        if (g_demo.virtualStressMode) {
            constexpr int kTotalVirtual = 500;
            if (auto vChild = g_demo.ui.Child("virtual_list", -1, 160, true)) {
                const auto clip = g_demo.ui.ClipList(kTotalVirtual, 42);
                for (int i = clip.first; i < clip.last; ++i) {
                    auto idScope = g_demo.ui.ID(i);
                    const std::string rowTitle = KTUI::FmtInt("Virtual Node #", i + 1);
                    const std::string rowTag   = KTUI::FmtInt("Slot ", i % 16);
                    if (g_demo.ui.SelectableRow(rowTitle, rowTag, false, 42)) {
                        g_demo.ui.Toast(KTUI::FmtInt("Tapped item #", i + 1));
                    }
                }
                g_demo.ui.EndClipList(kTotalVirtual, clip.last, 42);
            }
        }
    }

    if (auto pNotes = g_demo.ui.Panel("Multiline Text Editor (Auto Word-Wrap)")) {
        g_demo.ui.InputTextMultiline("editor_notes", g_demo.noteText, -1, 140);
        g_demo.ui.Spacing(4);
        if (g_demo.ui.Button(IconLabel(KTIcons::SquareLetterX, "Clear Notes"), -1, 36,
                             g_demo.ui.style.secondaryBtn, g_demo.ui.style.secondaryBtnHover)) {
            g_demo.noteText.clear();
            g_demo.ui.Toast("Notes cleared!");
        }
    }
}

void RenderAboutTab() {
    if (auto p = g_demo.ui.Panel("KiraThorneUI Android")) {
        g_demo.ui.KeyValue("Backend", "OpenGL ES 3.0 + NanoVG");
        g_demo.ui.KeyValue("Render Mode", "RENDERMODE_WHEN_DIRTY (0% Idle CPU)");
        g_demo.ui.KeyValue("C++ Standard", "Modern C++20 (Zero C-Arrays)");

        g_demo.ui.Spacing(4);
        g_demo.ui.TextWrapped("Biblioteca C++20 header-only com quebra automatica em cache (WrapTextCached), "
                              "SideMenu animado, CollapsingHeader, ClipList O(1) e OpenGL ES 3.0 + NanoVG.",
                              g_demo.ui.style.textDim);
        g_demo.ui.Spacing(6);
        g_demo.ui.Badge("C++20 • Touch & SideMenu Ready", g_demo.ui.style.success);
        g_demo.ui.Spacing(8);

        if (g_demo.ui.Button("Open Modal Dialog", -1, 40)) {
            g_demo.ui.OpenPopup("confirm_modal");
        }
    }
}

void RenderDemoUI() {
    g_demo.themeIndex = static_cast<int>(g_demo.ui.currentTheme);

    g_demo.ui.AlignText().Text("Theme:", true);
    g_demo.ui.SameLine();
    if (g_demo.ui.Combo("theme_selector", g_demo.themeIndex, g_demo.themeNames, 165)) {
        g_demo.ui.ApplyTheme(static_cast<KTUI::Theme>(g_demo.themeIndex));
        const auto& themeName = g_demo.themeNames.at(static_cast<size_t>(g_demo.themeIndex));
        g_demo.ui.Toast(KTUI::JoinStr("Theme: ", themeName));
    }

    g_demo.ui.SameLineRight(44);
    if (g_demo.ui.IconButton(44, 38, DrawHamburgerIconNVG)) {
        g_demo.sideMenuOpen = !g_demo.sideMenuOpen;
    }

    g_demo.ui.Spacing(6);
    const std::array<std::string, 3> tabLabels{{ "Controls", "Lists & Notes", "About & Modal" }};
    g_demo.ui.TabBar(g_demo.currentTab, tabLabels);
    g_demo.ui.Spacing(8);

    if (g_demo.currentTab == 0) RenderControlsTab();
    else if (g_demo.currentTab == 1) RenderListsAndNotesTab();
    else if (g_demo.currentTab == 2) RenderAboutTab();

    if (auto drawer = g_demo.ui.SideMenu("main_drawer", g_demo.sideMenuOpen, 275)) {
        g_demo.ui.TextTitle("Quick Drawer");
        g_demo.ui.TextSmall("Tap outside or press Back to dismiss");
        g_demo.ui.Separator();

        g_demo.ui.Text("Quick Theme Cycle:", true);
        if (g_demo.ui.ThemeSwitcherButton(-1, 38)) {
            g_demo.ui.Toast(KTUI::JoinStr("Theme: ", g_demo.ui.GetCurrentThemeName()));
        }

        g_demo.ui.Spacing(6);
        g_demo.ui.ToggleSwitch("Animated Glass Orbs", g_demo.ui.style.enableBackdropAnim);
        g_demo.ui.Separator();

        g_demo.ui.KeyValue("Active Tab", tabLabels.at(static_cast<size_t>(g_demo.currentTab)));
        g_demo.ui.KeyValue("Next Frame Delay", KTUI::FmtInt("", g_demo.ui.GetNextFrameDelayMs(), " ms"));
        g_demo.ui.Spacing(10);

        if (g_demo.ui.Button("Close Drawer", -1, 38,
                             g_demo.ui.style.secondaryBtn, g_demo.ui.style.secondaryBtnHover)) {
            g_demo.sideMenuOpen = false;
        }
    }

    if (auto m = g_demo.ui.Modal("confirm_modal", 330, 175)) {
        g_demo.ui.Text("Confirm Action", true);
        g_demo.ui.Spacing(4);
        g_demo.ui.TextWrapped("This modal blocks touch events behind it.", g_demo.ui.style.textDim);
        g_demo.ui.Spacing(8);

        const std::array<std::string, 2> modalButtons{{ "Confirm", "Cancel" }};
        const int mAct = g_demo.ui.ButtonRow(modalButtons, 38);
        if (mAct == 0) {
            g_demo.ui.Toast("Confirmed!", g_demo.ui.style.success);
            g_demo.ui.CloseCurrentPopup();
        } else if (mAct == 1) {
            g_demo.ui.CloseCurrentPopup();
        }
    }
}

} // namespace

extern "C" {

JNIEXPORT void JNICALL
Java_com_kirathorneui_demo_MainActivity_nativeInit(JNIEnv* env, jobject thiz, jfloat density) {
    if (!env || !thiz) return;
    ReleaseNativeResources(env);

    env->GetJavaVM(&g_demo.jvm);
    g_demo.activityObj = env->NewGlobalRef(thiz);

    if (jclass cls = env->GetObjectClass(thiz)) {
        g_demo.midRequestRender = env->GetMethodID(cls, "requestRenderFromNative", "()V");
        g_demo.midShowKeyboard  = env->GetMethodID(cls, "setKeyboardVisible", "(Z)V");
        env->DeleteLocalRef(cls);
        ClearPendingJniException(env);
    }

    g_demo.vg = nvgCreateGLES3(NVG_ANTIALIAS | NVG_STENCIL_STROKES);
    g_demo.ui.InitGLES3(g_demo.vg, density);
    g_demo.ui.LoadIconFontFromMemory(KTUI::kIconFontTTF);
    g_demo.ui.ApplyTheme(KTUI::Theme::SilverFang);

    g_demo.ui.onRequestRedraw = OnRequestRedrawJNI;
    g_demo.ui.onShowKeyboard  = OnShowKeyboardJNI;
}

JNIEXPORT void JNICALL
Java_com_kirathorneui_demo_MainActivity_nativeDestroy(JNIEnv* env, jobject) {
    ReleaseNativeResources(env);
}

JNIEXPORT void JNICALL
Java_com_kirathorneui_demo_MainActivity_nativeResize(JNIEnv*, jobject, jint w, jint h, jint topInset, jint bottomInset) {
    g_demo.width = w;
    g_demo.height = h;
    g_demo.ui.SetSafeAreaInsets(topInset, bottomInset);
}

JNIEXPORT jint JNICALL
Java_com_kirathorneui_demo_MainActivity_nativeRender(JNIEnv*, jobject) {
    if (g_demo.width <= 0 || g_demo.height <= 0 || !g_demo.vg) return 0;
    g_demo.ui.BeginFrame(g_demo.width, g_demo.height);
    RenderDemoUI();
    g_demo.ui.EndFrame();
    return static_cast<jint>(g_demo.ui.GetNextFrameDelayMs());
}

JNIEXPORT void JNICALL
Java_com_kirathorneui_demo_MainActivity_nativeTouch(JNIEnv*, jobject, jint action, jint x, jint y) {
    switch (static_cast<TouchAction>(action)) {
        case TouchAction::Down: g_demo.ui.OnTouchDown(x, y); break;
        case TouchAction::Up:   g_demo.ui.OnTouchUp(x, y);   break;
        case TouchAction::Move: g_demo.ui.OnTouchMove(x, y); break;
        default: break;
    }
}

JNIEXPORT void JNICALL
Java_com_kirathorneui_demo_MainActivity_nativeTextCommit(JNIEnv* env, jobject, jstring text) {
    if (!env || !text) return;
    if (const char* utf = env->GetStringUTFChars(text, nullptr)) {
        g_demo.ui.OnTextCommit(utf);
        env->ReleaseStringUTFChars(text, utf);
    }
}

JNIEXPORT void JNICALL
Java_com_kirathorneui_demo_MainActivity_nativeKeySpecial(JNIEnv*, jobject, jint code) {
    switch (static_cast<SpecialKey>(code)) {
        case SpecialKey::Backspace: g_demo.ui.OnKeyBackspace(); break;
        case SpecialKey::Enter:     g_demo.ui.OnKeyEnter();     break;
        default: break;
    }
}

} // extern "C"
