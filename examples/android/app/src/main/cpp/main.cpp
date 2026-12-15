#include <jni.h>
#include <GLES3/gl3.h>
#include "nanovg.h"
#define NANOVG_GLES3_IMPLEMENTATION
#include "nanovg_gl.h"

#ifndef KTUI_BACKEND_ANDROID
#define KTUI_BACKEND_ANDROID
#endif
#include "ktui/ktui.hpp"
#include "KiraThorneUI_Icons.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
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
    std::vector<std::string> themeNames{
        "Silver Fang (Default)",
        "Cyber Purple",
        "Velvet Rose",
        "Light Glass"
    };

    std::string username = "Thunderstruck";
    std::string password = "123456";
    bool gpuAccel = true;
    bool autoSave = false;
    int targetFps = 60;
    float opacity = 0.85f;
    int qualityMode = 1;
    bool showSpinner = false;

    std::vector<TaskItem> tasks{
        {"Frosted glass & 15 FPS cached backdrop", "GLES3", true},
        {"Load embedded TTF vector icon font", "Icons", true},
        {"Cached word-wrap & multiline text box", "Android", true},
        {"Publish automated APK workflow", "CI/CD", false}
    };
    int selectedTask = 0;
    std::string newTaskName{};
    std::string noteText =
        "KiraThorneUI Android!\n"
        "Toque aqui para editar textos longos com quebra automatica de linha (WrapTextCached) e barra de rolagem.\n\n"
        "Caminhos longos tambem quebram naturalmente: /storage/emulated/0/Download/KiraThorneUI/include/ktui/backend_android_nvg.hpp";
};

DemoState g_demo{};

[[nodiscard]] std::string IconLabel(std::string_view iconUtf8, std::string_view text) {
    return KTUI::JoinStr(iconUtf8, "  ", text);
}

void ClearPendingJniException(JNIEnv* env) {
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

struct RequestRedrawCall {
    void operator()(JNIEnv* env) const {
        env->CallVoidMethod(g_demo.activityObj, g_demo.midRequestRender);
    }
};

struct ShowKeyboardCall {
    bool show = false;
    void operator()(JNIEnv* env) const {
        env->CallVoidMethod(g_demo.activityObj, g_demo.midShowKeyboard, static_cast<jboolean>(show));
    }
};

void OnRequestRedrawJNI() {
    if (g_demo.midRequestRender) {
        WithJNIEnv(RequestRedrawCall{});
    }
}

void OnShowKeyboardJNI(bool show) {
    if (g_demo.midShowKeyboard) {
        WithJNIEnv(ShowKeyboardCall{show});
    }
}

void ReleaseNativeResources(JNIEnv* env) {
    g_demo.ui.Shutdown();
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
        g_demo.ui.SegmentedControl(g_demo.qualityMode, {"Low", "Medium", "High"});

        g_demo.ui.SeparatorText("Fine Tuning");
        {
            auto dis = g_demo.ui.Disabled(!g_demo.gpuAccel);
            g_demo.ui.SliderInt(g_demo.targetFps, 24, 120, -1, 28, " FPS");
            const int pct = static_cast<int>(std::round(g_demo.opacity * 100.0f));
            g_demo.ui.SliderFloat(g_demo.opacity, 0.10f, 1.0f, -1, 28, KTUI::FmtInt("Glass Opacity: ", pct, "%"));
        }
        g_demo.ui.ProgressBar(g_demo.opacity, -1, 18, KTUI::Color(0, 0, 0, 0), "Synchronized Progress");
    }

    if (auto p2 = g_demo.ui.Panel("Vector Icons (KTUI_Icons.h) & Feedback")) {
        const int act = g_demo.ui.ButtonRow({
            IconLabel(KTUI_Icons::Play, "Play"),
            IconLabel(KTUI_Icons::Save, "Save"),
            "Spinner"
        }, 38);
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
        if (g_demo.ui.Button(IconLabel(KTUI_Icons::PlusSquare, "Add Task"), -1, 38) && !g_demo.newTaskName.empty()) {
            g_demo.tasks.push_back({g_demo.newTaskName, "New", false});
            g_demo.newTaskName.clear();
            g_demo.ui.Toast("Task added!", g_demo.ui.style.success);
        }

        g_demo.ui.SeparatorText("Scrollable Child Container");
        if (auto child = g_demo.ui.Child("task_list", -1, 220, true)) {
            int indexToDelete = -1;
            const int taskCount = static_cast<int>(g_demo.tasks.size());

            for (int i = 0; i < taskCount; ++i) {
                auto scopeId = g_demo.ui.ID(i);
                TaskItem& item = g_demo.tasks[static_cast<size_t>(i)];

                std::string statusTag = item.done ? "(Done)" : KTUI::JoinStr("(", item.tag, ")");
                if (g_demo.ui.SelectableRow(item.title, statusTag, g_demo.selectedTask == i, 44)) {
                    g_demo.selectedTask = i;
                }

                g_demo.ui.Checkbox("Completed##chk", item.done);
                g_demo.ui.SameLineRight(105);

                if (g_demo.ui.Button(IconLabel(KTUI_Icons::Trash2, "Remove##del"), 105, 30,
                                KTUI::Color(175, 35, 55, 230),
                                KTUI::Color(215, 45, 70, 250))) {
                    indexToDelete = i;
                }
                g_demo.ui.Separator();
            }

            if (indexToDelete >= 0) {
                g_demo.tasks.erase(g_demo.tasks.begin() + indexToDelete);
                if (g_demo.selectedTask >= static_cast<int>(g_demo.tasks.size())) {
                    g_demo.selectedTask = std::max(0, static_cast<int>(g_demo.tasks.size()) - 1);
                }
                g_demo.ui.Toast("Task removed.");
            }
        }
    }

    if (auto pNotes = g_demo.ui.Panel("Multiline Text Editor (Auto Word-Wrap)")) {
        g_demo.ui.InputTextMultiline("editor_notes", g_demo.noteText, -1, 140);
        g_demo.ui.Spacing(4);
        if (g_demo.ui.Button(IconLabel(KTUI_Icons::SquareLetterX, "Clear Notes"), -1, 36,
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
        g_demo.ui.KeyValue("C++ Standard", "Modern C++20 (Zero-Alloc Command Arena)");

        g_demo.ui.Spacing(4);
        g_demo.ui.TextWrapped("Biblioteca C++20 modular header-only com quebra automatica em cache (WrapTextCached), "
                         "controles responsivos ao toque e renderizacao OpenGL ES 3.0 + NanoVG.",
                         g_demo.ui.style.textDim);
        g_demo.ui.Spacing(6);
        g_demo.ui.Badge("Header-Only • C++20 • Touch Ready", g_demo.ui.style.success);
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
    if (g_demo.ui.Combo("theme_selector", g_demo.themeIndex, g_demo.themeNames, 175)) {
        g_demo.ui.ApplyTheme(static_cast<KTUI::Theme>(g_demo.themeIndex));
        const auto& themeName = g_demo.themeNames[static_cast<size_t>(g_demo.themeIndex)];
        g_demo.ui.Toast(KTUI::JoinStr("Theme: ", themeName));
    }

    const bool isLandscape = g_demo.ui.GetClientWidth() > g_demo.ui.GetClientHeight();
    if (isLandscape) {
        g_demo.ui.SameLineRight(125);
    } else {
        g_demo.ui.SameLineWrap(125);
    }
    g_demo.ui.Badge("C++20 • GLES3", g_demo.ui.style.accent);

    g_demo.ui.Spacing(isLandscape ? 12 : 6);
    g_demo.ui.TabBar(g_demo.currentTab, {"Controls", "Lists & Notes", "About & Modal"});
    g_demo.ui.Spacing(8);

    if (g_demo.currentTab == 0) RenderControlsTab();
    else if (g_demo.currentTab == 1) RenderListsAndNotesTab();
    else if (g_demo.currentTab == 2) RenderAboutTab();

    if (auto m = g_demo.ui.Modal("confirm_modal", 330, 175)) {
        g_demo.ui.Text("Confirm Action", true);
        g_demo.ui.Spacing(4);
        g_demo.ui.TextWrapped("This modal blocks touch events behind it.", g_demo.ui.style.textDim);
        g_demo.ui.Spacing(8);

        const int mAct = g_demo.ui.ButtonRow({"Confirm", "Cancel"}, 38);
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
    g_demo.ui.LoadIconFontFromMemory(std::span<const uint8_t>(KTUI::kIconFontTTF));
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

JNIEXPORT void JNICALL
Java_com_kirathorneui_demo_MainActivity_nativeBackPressed(JNIEnv*, jobject) {
    g_demo.ui.OnBackPressed();
}

} // extern "C"
