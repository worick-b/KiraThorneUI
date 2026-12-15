#include <jni.h>
#include <GLES3/gl3.h>

#define NANOVG_GLES3_IMPLEMENTATION
#define KTUI_BACKEND_ANDROID
#include "headers/ktui.hpp"
#include "IconBrowserUI.hpp"

#include <string>
#include <string_view>

namespace {

enum class TouchAction : jint {
    Down = 0,
    Up   = 1,
    Move = 2
};

enum class SpecialKey : jint {
    Backspace = 1,
    Enter     = 2
};

struct AppState {
    NVGcontext* vg = nullptr;
    KTUI::Context ui{};
    IconBrowser::App browser{};
    JavaVM* jvm = nullptr;
    jobject activityObj = nullptr;
    jmethodID midRequestRender = nullptr;
    jmethodID midShowKeyboard = nullptr;
    jmethodID midCopyClipboard = nullptr;
    int width = 0;
    int height = 0;
};

AppState g_app{};

void ClearPendingJniException(JNIEnv* env) noexcept {
    if (env && env->ExceptionCheck()) {
        env->ExceptionClear();
    }
}

template <typename Fn>
void WithJNIEnv(Fn&& fn) {
    if (!g_app.jvm || !g_app.activityObj) {
        return;
    }
    JNIEnv* env = nullptr;
    bool attached = false;
    void* rawEnv = nullptr;

    if (g_app.jvm->GetEnv(&rawEnv, JNI_VERSION_1_6) != JNI_OK) {
        if (g_app.jvm->AttachCurrentThread(&env, nullptr) != JNI_OK) {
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
        g_app.jvm->DetachCurrentThread();
    }
}

void OnRequestRedrawJNI() {
    if (g_app.midRequestRender) {
        WithJNIEnv([](JNIEnv* env) {
            env->CallVoidMethod(g_app.activityObj, g_app.midRequestRender);
        });
    }
}

void OnShowKeyboardJNI(bool show) {
    if (g_app.midShowKeyboard) {
        WithJNIEnv([show](JNIEnv* env) {
            env->CallVoidMethod(
                g_app.activityObj,
                g_app.midShowKeyboard,
                static_cast<jboolean>(show)
            );
        });
    }
}

void OnCopyClipboardJNI(std::string_view text) {
    if (g_app.midCopyClipboard) {
        const std::string owned(text);
        WithJNIEnv([&owned](JNIEnv* env) {
            if (jstring jStr = env->NewStringUTF(owned.c_str())) {
                env->CallVoidMethod(g_app.activityObj, g_app.midCopyClipboard, jStr);
                env->DeleteLocalRef(jStr);
            }
        });
    }
}

void ReleaseNativeResources(JNIEnv* env) {
    if (g_app.vg) {
        nvgDeleteGLES3(g_app.vg);
        g_app.vg = nullptr;
    }
    if (env && g_app.activityObj) {
        env->DeleteGlobalRef(g_app.activityObj);
        g_app.activityObj = nullptr;
    }
    g_app.midRequestRender = nullptr;
    g_app.midShowKeyboard = nullptr;
    g_app.midCopyClipboard = nullptr;
}

} // namespace

extern "C" {

JNIEXPORT void JNICALL
Java_com_kirathorneui_lucideiconbrowser_MainActivity_nativeInit(JNIEnv* env, jobject thiz, jfloat density) {
    if (!env || !thiz) {
        return;
    }
    ReleaseNativeResources(env);

    env->GetJavaVM(&g_app.jvm);
    g_app.activityObj = env->NewGlobalRef(thiz);

    if (jclass cls = env->GetObjectClass(thiz)) {
        g_app.midRequestRender = env->GetMethodID(cls, "requestRenderFromNative", "()V");
        g_app.midShowKeyboard  = env->GetMethodID(cls, "setKeyboardVisible", "(Z)V");
        g_app.midCopyClipboard = env->GetMethodID(cls, "copyToClipboardFromNative", "(Ljava/lang/String;)V");
        env->DeleteLocalRef(cls);
        ClearPendingJniException(env);
    }

    g_app.vg = nvgCreateGLES3(NVG_ANTIALIAS | NVG_STENCIL_STROKES);
    g_app.ui.ApplyTheme(KTUI::Theme::SilverFang);
    g_app.ui.InitGLES3(g_app.vg, density);
    g_app.ui.LoadIconFontFromMemory(KTUI::kIconFontTTF);

    g_app.ui.onRequestRedraw = OnRequestRedrawJNI;
    g_app.ui.onShowKeyboard  = OnShowKeyboardJNI;

    g_app.browser.SetCallbacks({
        .onCopyClipboard = OnCopyClipboardJNI,
        .onShowKeyboard  = OnShowKeyboardJNI
    });
}

JNIEXPORT void JNICALL
Java_com_kirathorneui_lucideiconbrowser_MainActivity_nativeDestroy(JNIEnv* env, jobject) {
    ReleaseNativeResources(env);
}

JNIEXPORT void JNICALL
Java_com_kirathorneui_lucideiconbrowser_MainActivity_nativeResize(JNIEnv*, jobject, jint w, jint h, jint topInset, jint bottomInset) {
    g_app.width = w;
    g_app.height = h;
    g_app.ui.SetSafeAreaInsets(topInset, bottomInset);
}

JNIEXPORT jint JNICALL
Java_com_kirathorneui_lucideiconbrowser_MainActivity_nativeRender(JNIEnv*, jobject) {
    if (g_app.width <= 0 || g_app.height <= 0 || !g_app.vg) {
        return 0;
    }
    g_app.ui.BeginFrame(g_app.width, g_app.height);
    g_app.browser.Render(g_app.ui, g_app.width, g_app.height);
    g_app.ui.EndFrame();
    return static_cast<jint>(g_app.ui.GetNextFrameDelayMs());
}

JNIEXPORT void JNICALL
Java_com_kirathorneui_lucideiconbrowser_MainActivity_nativeTouch(JNIEnv*, jobject, jint action, jint x, jint y) {
    switch (static_cast<TouchAction>(action)) {
        case TouchAction::Down: g_app.ui.OnTouchDown(x, y); break;
        case TouchAction::Up:   g_app.ui.OnTouchUp(x, y);   break;
        case TouchAction::Move: g_app.ui.OnTouchMove(x, y); break;
        default: break;
    }
}

JNIEXPORT void JNICALL
Java_com_kirathorneui_lucideiconbrowser_MainActivity_nativeTextCommit(JNIEnv* env, jobject, jstring text) {
    if (!env || !text) {
        return;
    }
    if (const char* utf = env->GetStringUTFChars(text, nullptr)) {
        g_app.ui.OnTextCommit(utf);
        env->ReleaseStringUTFChars(text, utf);
    }
}

JNIEXPORT void JNICALL
Java_com_kirathorneui_lucideiconbrowser_MainActivity_nativeKeySpecial(JNIEnv*, jobject, jint code) {
    switch (static_cast<SpecialKey>(code)) {
        case SpecialKey::Backspace: g_app.ui.OnKeyBackspace(); break;
        case SpecialKey::Enter:     g_app.ui.OnKeyEnter();     break;
        default: break;
    }
}

} // extern "C"
