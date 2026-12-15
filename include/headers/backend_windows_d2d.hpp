// ============================================================================
// Worick B. UIKit — include/ktui/backend_windows_d2d.hpp
// Windows Direct2D / DirectWrite + GDI Fallback & Registry Persistence (C++20)
// ============================================================================
#pragma once

#include "widgets.hpp"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <winreg.h>
#ifdef DrawText
#undef DrawText
#endif
#include <d2d1_1.h>
#include <dwrite.h>
#include <dxgi1_2.h>

#include <charconv>
#include <cstring>
#include <span>
#include <utility>

namespace KiraThorneUI {

template<typename T>
class ComPtr {
public:
    constexpr ComPtr() noexcept = default;
    constexpr ComPtr(std::nullptr_t) noexcept {}
    explicit ComPtr(T* raw) noexcept : ptr(raw) {
        if (ptr) ptr->AddRef();
    }
    ~ComPtr() noexcept { Reset(); }

    ComPtr(const ComPtr& other) noexcept : ptr(other.ptr) {
        if (ptr) ptr->AddRef();
    }
    ComPtr& operator=(const ComPtr& other) noexcept {
        if (this != &other) {
            Reset();
            ptr = other.ptr;
            if (ptr) ptr->AddRef();
        }
        return *this;
    }
    ComPtr(ComPtr&& other) noexcept : ptr(std::exchange(other.ptr, nullptr)) {}
    ComPtr& operator=(ComPtr&& other) noexcept {
        if (this != &other) {
            Reset();
            ptr = std::exchange(other.ptr, nullptr);
        }
        return *this;
    }
    ComPtr& operator=(std::nullptr_t) noexcept {
        Reset();
        return *this;
    }

    [[nodiscard]] T* Get() const noexcept { return ptr; }
    [[nodiscard]] T* operator->() const noexcept { return ptr; }
    [[nodiscard]] explicit operator bool() const noexcept { return ptr != nullptr; }
    [[nodiscard]] bool operator==(std::nullptr_t) const noexcept { return ptr == nullptr; }

    [[nodiscard]] T** GetAddressOf() noexcept { return &ptr; }
    [[nodiscard]] T** Put() noexcept {
        Reset();
        return &ptr;
    }

    void Reset() noexcept {
        if (T* old = std::exchange(ptr, nullptr)) {
            old->Release();
        }
    }

private:
    T* ptr = nullptr;
};

class MemoryFontLoader final : public IDWriteFontCollectionLoader,
                               public IDWriteFontFileLoader,
                               public IDWriteFontFileStream {
public:
    MemoryFontLoader(const uint8_t* data, UINT32 size) noexcept
        : fontData(data), fontSize(size) {}

    ULONG STDMETHODCALLTYPE AddRef() noexcept override { return 1; }
    ULONG STDMETHODCALLTYPE Release() noexcept override { return 1; }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) noexcept override {
        if (!ppv) return E_POINTER;
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IDWriteFontCollectionLoader)) {
            *ppv = static_cast<IDWriteFontCollectionLoader*>(this);
            return S_OK;
        }
        if (riid == __uuidof(IDWriteFontFileLoader)) {
            *ppv = static_cast<IDWriteFontFileLoader*>(this);
            return S_OK;
        }
        if (riid == __uuidof(IDWriteFontFileStream)) {
            *ppv = static_cast<IDWriteFontFileStream*>(this);
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    HRESULT STDMETHODCALLTYPE CreateEnumeratorFromKey(
        IDWriteFactory* factory, const void*, UINT32, IDWriteFontFileEnumerator** outEnum) noexcept override;

    HRESULT STDMETHODCALLTYPE CreateStreamFromKey(
        const void*, UINT32, IDWriteFontFileStream** outStream) noexcept override {
        if (!outStream) return E_POINTER;
        *outStream = this;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE ReadFileFragment(
        const void** fragmentStart, UINT64 fileOffset, UINT64 fragmentSize, void** context) noexcept override {
        if (!fragmentStart || !context) return E_POINTER;
        *context = nullptr;
        if (fileOffset + fragmentSize > fontSize) return E_FAIL;
        *fragmentStart = std::next(fontData, static_cast<ptrdiff_t>(fileOffset));
        return S_OK;
    }

    void STDMETHODCALLTYPE ReleaseFileFragment(void*) noexcept override {}

    HRESULT STDMETHODCALLTYPE GetFileSize(UINT64* outSize) noexcept override {
        if (!outSize) return E_POINTER;
        *outSize = fontSize;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetLastWriteTime(UINT64* outTime) noexcept override {
        if (!outTime) return E_POINTER;
        *outTime = 0;
        return S_OK;
    }

private:
    const uint8_t* fontData = nullptr;
    UINT32         fontSize = 0;
};

class MemoryFontEnumerator final : public IDWriteFontFileEnumerator {
public:
    MemoryFontEnumerator(IDWriteFactory* f, IDWriteFontFileLoader* l) noexcept
        : factory(f), loader(l) {}

    ULONG STDMETHODCALLTYPE AddRef() noexcept override {
        return static_cast<ULONG>(InterlockedIncrement(&refCount));
    }
    ULONG STDMETHODCALLTYPE Release() noexcept override {
        const ULONG r = static_cast<ULONG>(InterlockedDecrement(&refCount));
        if (r == 0) delete this;
        return r;
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) noexcept override {
        if (!ppv) return E_POINTER;
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IDWriteFontFileEnumerator)) {
            *ppv = static_cast<IDWriteFontFileEnumerator*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE MoveNext(BOOL* hasCurrentFile) noexcept override {
        if (!hasCurrentFile) return E_POINTER;
        if (index == 0) {
            index = 1;
            const UINT32 key = 1;
            if (SUCCEEDED(factory->CreateCustomFontFileReference(&key, sizeof(key), loader, currentFile.Put()))) {
                *hasCurrentFile = TRUE;
                return S_OK;
            }
        }
        *hasCurrentFile = FALSE;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetCurrentFontFile(IDWriteFontFile** outFile) noexcept override {
        if (!outFile || !currentFile) return E_FAIL;
        *outFile = currentFile.Get();
        (*outFile)->AddRef();
        return S_OK;
    }

private:
    LONG refCount = 1;
    int  index    = 0;
    IDWriteFactory*         factory = nullptr;
    IDWriteFontFileLoader*  loader  = nullptr;
    ComPtr<IDWriteFontFile> currentFile;
};

inline HRESULT STDMETHODCALLTYPE MemoryFontLoader::CreateEnumeratorFromKey(
    IDWriteFactory* factory, const void*, UINT32, IDWriteFontFileEnumerator** outEnum) noexcept {
    if (!outEnum) return E_POINTER;
    *outEnum = new MemoryFontEnumerator(factory, this);
    return S_OK;
}

class Context : public WidgetMixin<Context> {
public:
    bool preferD2D = true;
    HWND hwnd      = nullptr;
    int  minW      = 280;
    int  minH      = 180;
    std::function<void(const std::string&)> onFileDrop;
    std::function<void()>                   onTimer;

    Context() {
        onRequestRedraw = [this]() { InvalidateWindowRect(true); };
    }

    ~Context() override {
        CleanupResources();
        if (hGdiIconFont) RemoveFontMemResourceEx(hGdiIconFont);
        if (hModD2D1) FreeLibrary(hModD2D1);
        if (hModDWrite) FreeLibrary(hModDWrite);
    }

    [[nodiscard]] bool IsUsingD2D() const noexcept { return activeD2D; }

    void EnableThemePersistence(std::wstring_view appName) {
        themeRegSubKey = L"Software\\KiraThorneUI\\";
        themeRegSubKey.append(appName);
        const std::string saved = LoadSetting("theme", "");
        int val = 0;
        if (!saved.empty() &&
            std::from_chars(saved.data(), std::next(saved.data(), static_cast<ptrdiff_t>(saved.size())), val).ec == std::errc{}) {
            if (val >= 0 && val < static_cast<int>(Theme::Count)) {
                ApplyTheme(static_cast<Theme>(val));
            }
        }
    }

    [[nodiscard]] std::string LoadSetting(std::string_view key, std::string_view defaultVal) const override {
        if (themeRegSubKey.empty()) return ContextBase::LoadSetting(key, defaultVal);
        HKEY hKey = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, themeRegSubKey.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
            return std::string(defaultVal);
        }
        const std::wstring wKey = Utf8ToWide(key);
        DWORD type = 0;
        DWORD size = 0;
        std::string result(defaultVal);
        if (RegQueryValueExW(hKey, wKey.c_str(), nullptr, &type, nullptr, &size) == ERROR_SUCCESS && size > 0) {
            if (type == REG_DWORD && size == sizeof(DWORD)) {
                DWORD val = 0;
                if (RegQueryValueExW(hKey, wKey.c_str(), nullptr, nullptr, reinterpret_cast<BYTE*>(&val), &size) == ERROR_SUCCESS) {
                    result = std::to_string(val);
                }
            } else if (type == REG_SZ) {
                std::wstring buf(size / sizeof(wchar_t), L'\0');
                if (RegQueryValueExW(hKey, wKey.c_str(), nullptr, nullptr, reinterpret_cast<BYTE*>(buf.data()), &size) == ERROR_SUCCESS) {
                    while (!buf.empty() && buf.back() == L'\0') buf.pop_back();
                    result = WideToUtf8(buf);
                }
            }
        }
        RegCloseKey(hKey);
        return result;
    }

    bool SaveSetting(std::string_view key, std::string_view val) override {
        ContextBase::SaveSetting(key, val);
        if (themeRegSubKey.empty()) return false;
        HKEY hKey = nullptr;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, themeRegSubKey.c_str(), 0, nullptr,
                            REG_OPTION_NON_VOLATILE, KEY_WRITE, nullptr, &hKey, nullptr) != ERROR_SUCCESS) {
            return false;
        }
        const std::wstring wKey = Utf8ToWide(key);
        const std::wstring wVal = Utf8ToWide(val);
        const DWORD bytes = static_cast<DWORD>((wVal.size() + 1) * sizeof(wchar_t));
        const LSTATUS st  = RegSetValueExW(hKey, wKey.c_str(), 0, REG_SZ,
                                           reinterpret_cast<const BYTE*>(wVal.c_str()), bytes);
        RegCloseKey(hKey);
        return (st == ERROR_SUCCESS);
    }

    void OnThemeChanged(Theme theme) override {
        if (hwnd) {
            const BOOL useDark = (theme != Theme::LightGlass) ? TRUE : FALSE;
            DwmSetWindowAttribute(hwnd, 20, &useDark, sizeof(useDark));
            DwmSetWindowAttribute(hwnd, 19, &useDark, sizeof(useDark));
        }
    }

    bool LoadIconFontFromMemory(std::span<const uint8_t> ttfData) {
        if (ttfData.empty()) return false;
        iconFontData.assign(ttfData.begin(), ttfData.end());
        DWORD installed = 0;
        if (hGdiIconFont) RemoveFontMemResourceEx(hGdiIconFont);
        hGdiIconFont = AddFontMemResourceEx(iconFontData.data(), static_cast<DWORD>(iconFontData.size()), nullptr, &installed);
        if (activeD2D) RebuildDWriteFormats();
        else RebuildGdiFonts();
        return (hGdiIconFont != nullptr);
    }

    bool Create(std::string_view titleUtf8, int baseW, int baseH, HICON customIcon = nullptr) {
        EnableDPIAwareness();
        dpiScale = GetSystemDpiScale();

        WNDCLASSEXW wc{};
        wc.cbSize        = sizeof(wc);
        wc.style         = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
        wc.lpfnWndProc   = StaticWndProc;
        wc.hInstance     = GetModuleHandleW(nullptr);
        wc.hIcon         = customIcon;
        wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = L"KiraThorneUI_WindowClass";
        wc.hIconSm       = customIcon;
        RegisterClassExW(&wc);

        RECT workArea{};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
        const int screenW = workArea.right - workArea.left;
        const int screenH = workArea.bottom - workArea.top;

        const int winW = std::min(static_cast<int>(baseW * dpiScale), screenW - 40);
        const int winH = std::min(static_cast<int>(baseH * dpiScale), screenH - 40);
        const int posX = workArea.left + (screenW - winW) / 2;
        const int posY = workArea.top + (screenH - winH) / 2;

        const std::wstring titleW = Utf8ToWide(titleUtf8);
        hwnd = CreateWindowW(wc.lpszClassName, titleW.c_str(),
                             WS_OVERLAPPEDWINDOW,
                             posX, posY, winW, winH, nullptr, nullptr, wc.hInstance, this);
        if (!hwnd) return false;

        DragAcceptFiles(hwnd, TRUE);
        OnThemeChanged(currentTheme);
        InitGraphicsBackend();

        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);
        return true;
    }

    void SwitchBackend(bool wantD2D) {
        pendingWantD2D       = wantD2D;
        pendingBackendSwitch = true;
        InvalidateWindowRect(true);
    }

    void Run(std::function<void(Context&)> onRender) {
        renderCallback = std::move(onRender);
        InvalidateWindowRect(true);
        MSG msg{};
        while (GetMessageW(&msg, nullptr, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    bool IconButton(int customW, int customH, std::function<void(int x, int y, int w, int h)> onDrawIcon,
                    Color customBg = Color(0, 0, 0, 0), Color customHover = Color(0, 0, 0, 0)) {
        const uint32_t id = MakeWidgetId("iconbtn");
        const int w = S(customW);
        const int h = S(customH);
        const int x = cursorX;
        const int y = cursorY;
        const bool disabled = IsDisabled();

        const bool hovered = RegisterInteractive(x, y, w, h, disabled);
        const bool pressed = hovered && input.pointerDown;
        const bool clicked = hovered && input.pointerClicked;

        const float hoverT    = Animate(id, 0, (hovered || pressed) ? 1.0f : 0.0f, 15.0f);
        const float pressT    = Animate(id, 1, pressed ? 1.0f : 0.0f, 22.0f);
        const Color cNormal   = (customBg.a > 0) ? customBg : style.button;
        const Color cHover    = (customHover.a > 0) ? customHover : style.buttonHover;
        const Color activeCol = Color::Lerp(Color::Lerp(cNormal, cHover, hoverT), style.buttonActive, pressT);
        const Color bgCol     = disabled ? style.disabledBg : activeCol;

        const uint32_t cbIdx = static_cast<uint32_t>(iconCallbacks.size());
        iconCallbacks.push_back(std::move(onDrawIcon));

        DrawCmd cmd{};
        cmd.x = x; cmd.y = y; cmd.w = w; cmd.h = h;
        cmd.radius    = S(style.rounding);
        cmd.strOffset = cbIdx + 1u;
        if (!disabled) {
            cmd.op   = DrawOp::MeshRect;
            cmd.col1 = bgCol;
            cmd.col2 = (customBg.a == 0) ? Color::Lerp(style.buttonGradEnd, style.buttonHover, hoverT)
                                         : Color::Lerp(bgCol, Color(0, 0, 0, bgCol.a), 0.25f);
            cmd.col3 = style.buttonRimTop;
        } else {
            cmd.op   = DrawOp::RoundRect;
            cmd.col1 = bgCol;
            cmd.col2 = style.border;
        }
        ActiveDrawList().push_back(cmd);

        lastItemActive = pressed;
        AdvanceCursor(w, h);
        return clicked;
    }

    // --- HOOKS PARA SWAPCHAIN / D2D EXTERNO ---

    bool AttachDXGISwapChain(HWND targetHwnd, IDXGISwapChain1* swapChain) {
        hwnd              = targetHwnd;
        dpiScale          = GetSystemDpiScale();
        externalSwapChain = swapChain;
        if (InitD2DFromSwapChain(swapChain)) {
            activeD2D = true;
            return true;
        }
        return false;
    }

    void ReleaseDXGISwapChain() {
        d2dBgBitmap.Reset();
        d2dBgTarget.Reset();
        d2dBgW = 0;
        d2dBgH = 0;
        if (!d2dContext) return;
        d2dContext->SetTarget(nullptr);
        d2dTargetBitmap.Reset();
    }

    void OnResizeDXGISwapChain() {
        if (!d2dContext || !externalSwapChain) return;
        CreateD2DTargetFromSwapChain(externalSwapChain);
    }

    void AttachD2DHwndTarget(HWND targetHwnd, ID2D1HwndRenderTarget* externalRT) {
        hwnd          = targetHwnd;
        dpiScale      = GetSystemDpiScale();
        d2dHwndTarget = ComPtr<ID2D1HwndRenderTarget>(externalRT);
        if (!d2dFactory || !dwriteFactory) {
            TryLoadD2DRuntime();
            RebuildDWriteFormats();
        }
        if (d2dHwndTarget && !d2dBrush) {
            d2dHwndTarget->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1), d2dBrush.Put());
        }
        activeD2D = (d2dHwndTarget != nullptr);
    }

    void ReleaseD2DHwndTarget() {
        d2dBgBitmap.Reset();
        d2dBgTarget.Reset();
        d2dBgW = 0;
        d2dBgH = 0;
        textLayoutCache.clear();
        d2dBrush.Reset();
        d2dHwndTarget.Reset();
        activeD2D = false;
    }

    void BeginExternalFrame(int width, int height) {
        if (!d2dContext) {
            clientW = width;
            clientH = height;
            return;
        }
        d2dContext->BeginDraw();
        d2dContext->SetTransform(D2D1::Matrix3x2F::Identity());
        BeginFrameCore(width, height);
        DrawGlassBackdrop(width, height);
    }

    void EndExternalFrame() {
        if (!d2dContext) return;
        EndFrameCore();
        FlushAllLayers();
        d2dContext->EndDraw();
    }

    void BeginHUDFrame(int width, int height) {
        BeginFrameCore(width, height);
    }

    void EndHUDFrame() {
        EndFrameCore();
        FlushAllLayers();
    }

    [[nodiscard]] ID2D1RenderTarget* GetActiveD2DRenderTarget() const noexcept { return ActiveD2DTarget(); }

    bool HandleExternalMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
            case WM_MOUSEMOVE:
                input.pointerPos = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
                return IsAnyItemHovered() || activeDragId != 0 || openComboId != 0;
            case WM_MOUSELEAVE:
                input.pointerPos = { -1, -1 };
                return false;
            case WM_MOUSEWHEEL:
                if (hoveredChildId != 0 || openComboId != 0) {
                    input.scrollDeltaY += static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / static_cast<float>(WHEEL_DELTA);
                    return true;
                }
                return false;
            case WM_LBUTTONDOWN:
                input.pointerDown    = true;
                input.pointerClicked = true;
                input.pointerDownPos = input.pointerPos;
                return IsAnyItemHovered() || activeDragId != 0 || openComboId != 0;
            case WM_LBUTTONUP: {
                const bool wasDragging = (activeDragId != 0);
                input.pointerDown      = false;
                input.pointerReleased  = true;
                activeDragId           = 0;
                return IsAnyItemHovered() || wasDragging || openComboId != 0;
            }
            case WM_LBUTTONDBLCLK:
                input.doubleClicked  = true;
                input.pointerClicked = true;
                return IsAnyItemHovered() || activeDragId != 0 || openComboId != 0;
            case WM_RBUTTONDOWN:
                input.rightClicked = true;
                return IsAnyItemHovered();
            case WM_CHAR:
                if (focusedInputId != 0) {
                    const wchar_t ch = static_cast<wchar_t>(wParam);
                    if (ch == L'\b') {
                        ++input.backspaceCount;
                    } else if (ch >= 32) {
                        const std::wstring ws(1, ch);
                        input.textCommit.append(WideToUtf8(ws));
                    }
                    return true;
                }
                return false;
            case WM_KEYDOWN:
            case WM_SYSKEYDOWN:
                if (wParam < keyDown.size()) {
                    if (!keyDown.at(wParam)) keyPressed.at(wParam) = true;
                    keyDown.at(wParam) = true;
                }
                ProcessNavKey(static_cast<UINT>(wParam));
                if (focusedInputId != 0) {
                    return true;
                }
                if ((openComboId != 0 || !activePopupId.empty() || sideMenuBlocking) && wParam == VK_ESCAPE) {
                    input.cancelPressed = true;
                    return true;
                }
                return false;
            case WM_KEYUP:
            case WM_SYSKEYUP:
                if (wParam < keyDown.size()) {
                    keyDown.at(wParam) = false;
                }
                return false;
            case WM_KILLFOCUS:
                input.pointerDown = false;
                activeDragId      = 0;
                focusedInputId    = 0;
                openComboId       = 0;
                input.pointerPos  = { -1, -1 };
                std::ranges::fill(keyDown, false);
                std::ranges::fill(keyPressed, false);
                return false;
        }
        return false;
    }

    int pendingAutoResizeH = 0;

    void AutoResizeWindowHeight(int minHeightLogical = 150) {
        if (!hwnd) return;
        int desiredClientH   = cursorY + S(style.windowPadding);
        const int minClientH = S(minHeightLogical);
        if (desiredClientH < minClientH) desiredClientH = minClientH;

        RECT rcClient{}, rcWin{};
        GetClientRect(hwnd, &rcClient);
        GetWindowRect(hwnd, &rcWin);
        const int curClientH = rcClient.bottom - rcClient.top;

        if (std::abs(curClientH - desiredClientH) > 2) {
            const int nonClientH = (rcWin.bottom - rcWin.top) - curClientH;
            pendingAutoResizeH   = desiredClientH + nonClientH;
        }
    }

    [[nodiscard]] static std::wstring Utf8ToWide(std::string_view utf8) {
        if (utf8.empty()) return L"";
        const int len = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
        if (len <= 0) return L"";
        std::wstring wide(static_cast<size_t>(len), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), wide.data(), len);
        return wide;
    }

    [[nodiscard]] static std::string WideToUtf8(std::wstring_view wide) {
        if (wide.empty()) return "";
        const int len = WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
        if (len <= 0) return "";
        std::string utf8(static_cast<size_t>(len), '\0');
        WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), utf8.data(), len, nullptr, nullptr);
        return utf8;
    }

    [[nodiscard]] std::string GetClipboardUtf8() const override {
        std::wstring result;
        if (OpenClipboard(hwnd)) {
            HANDLE hData = GetClipboardData(CF_UNICODETEXT);
            if (hData) {
                const auto* psz = static_cast<const wchar_t*>(GlobalLock(hData));
                if (psz) {
                    result = psz;
                    GlobalUnlock(hData);
                }
            }
            CloseClipboard();
        }
        return WideToUtf8(result);
    }

    void SetClipboardUtf8(std::string_view utf8) const override {
        const std::wstring text = Utf8ToWide(utf8);
        if (!OpenClipboard(hwnd)) return;
        EmptyClipboard();
        const size_t bytes = (text.size() + 1) * sizeof(wchar_t);
        HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (hMem) {
            void* dst = GlobalLock(hMem);
            if (dst) {
                std::memcpy(dst, text.data(), text.size() * sizeof(wchar_t));
                *std::next(static_cast<wchar_t*>(dst), static_cast<ptrdiff_t>(text.size())) = L'\0';
                GlobalUnlock(hMem);
                SetClipboardData(CF_UNICODETEXT, hMem);
            } else {
                GlobalFree(hMem);
            }
        }
        CloseClipboard();
    }

    [[nodiscard]] int CalcTextWidthRaw(std::string_view textUtf8, bool bold, float fontScale) override {
        if (textUtf8.empty()) return 0;
        const int raw = activeD2D ? CalcTextWidthD2D(textUtf8, bold) : CalcTextWidthGDI(textUtf8, bold);
        return (std::abs(fontScale - 1.0f) > 0.01f) ? static_cast<int>(std::round(raw * fontScale)) : raw;
    }

private:
    std::wstring themeRegSubKey;
    std::vector<uint8_t> iconFontData;
    HANDLE hGdiIconFont = nullptr;
    std::vector<std::function<void(int, int, int, int)>> iconCallbacks;

    HMODULE hModD2D1             = nullptr;
    HMODULE hModDWrite           = nullptr;
    bool    activeD2D            = false;
    bool    pendingBackendSwitch = false;
    bool    pendingWantD2D       = true;

    ComPtr<ID2D1Factory1>           d2dFactory;
    ComPtr<ID2D1Device>             d2dDevice;
    ComPtr<ID2D1DeviceContext>      d2dContext;
    ComPtr<ID2D1Bitmap1>            d2dTargetBitmap;
    ComPtr<ID2D1HwndRenderTarget>   d2dHwndTarget;
    ComPtr<ID2D1SolidColorBrush>    d2dBrush;
    ComPtr<ID2D1BitmapRenderTarget> d2dBgTarget;
    ComPtr<ID2D1Bitmap>             d2dBgBitmap;
    int   d2dBgW             = 0;
    int   d2dBgH             = 0;
    DWORD lastD2dBgTime      = 0;
    DWORD d2dBackdropStartMs = 0;
    Theme lastD2dBgTheme     = Theme::SilverFang;

    ComPtr<IDWriteFactory>        dwriteFactory;
    ComPtr<IDWriteFontCollection> dwriteCustomFonts;
    ComPtr<IDWriteTextFormat>     dwriteRegular;
    ComPtr<IDWriteTextFormat>     dwriteBold;
    IDXGISwapChain1* externalSwapChain = nullptr;

    struct TextLayoutKey {
        std::string text;
        int         w          = 0;
        int         h          = 0;
        int         scaleMilli = 1000;
        bool        bold       = false;
        TextAlign   align      = TextAlign::Left;
        [[nodiscard]] bool operator==(const TextLayoutKey&) const noexcept = default;
    };
    struct TextLayoutKeyHash {
        [[nodiscard]] size_t operator()(const TextLayoutKey& k) const noexcept {
            size_t h = std::hash<std::string>{}(k.text);
            h ^= (static_cast<size_t>(k.w) << 16) ^ static_cast<size_t>(k.h) ^
                 (static_cast<size_t>(k.scaleMilli) << 8) ^
                 (static_cast<size_t>(k.bold) << 1) ^ (static_cast<size_t>(k.align) << 2);
            return h;
        }
    };
    std::unordered_map<TextLayoutKey, ComPtr<IDWriteTextLayout>, TextLayoutKeyHash> textLayoutCache;

    HDC     hdc         = nullptr;
    HDC     backDC      = nullptr;
    HBITMAP backBM      = nullptr;
    HGDIOBJ oldBackBM   = nullptr;
    int     backW       = 0;
    int     backH       = 0;

    HDC     bgDC               = nullptr;
    HBITMAP bgBM               = nullptr;
    HGDIOBJ oldBgBM            = nullptr;
    int     bgW                = 0;
    int     bgH                = 0;
    DWORD   lastBgDrawTime     = 0;
    DWORD   gdiBackdropStartMs = 0;
    Theme   lastBgTheme        = Theme::SilverFang;

    HDC     checkDC          = nullptr;
    HBITMAP checkBM          = nullptr;
    HGDIOBJ oldCheckBM       = nullptr;
    int     cachedCheckBigSz = 0;
    HDC     pixelDC          = nullptr;
    HBITMAP pixelBM          = nullptr;
    HGDIOBJ oldPixelBM       = nullptr;

    HFONT fontRegular = nullptr;
    HFONT fontBold    = nullptr;
    std::unordered_map<uint32_t, HBRUSH> brushCache;
    std::unordered_map<uint64_t, HPEN>   penCache;
    std::unordered_map<std::string, int, TransparentStringHash, std::equal_to<>> textWidthCacheRegular;
    std::unordered_map<std::string, int, TransparentStringHash, std::equal_to<>> textWidthCacheBold;

    std::function<void(Context&)> renderCallback;
    bool  trackingMouse          = false;
    bool  animTimerRunning       = false;
    UINT  currentTimerIntervalMs = 0;

    void InvalidateWindowRect(bool force) {
        if (!hwnd) return;
        const DWORD now        = GetTickCount();
        const DWORD intervalMs = (style.animFps > 0) ? (1000u / static_cast<UINT>(style.animFps)) : 33u;
        if (force || (now - lastRedrawRequestMs >= intervalMs)) {
            lastRedrawRequestMs = now;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
    }

    void ProcessNavKey(UINT vk) noexcept {
        const bool ctrlDown = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        if (vk == VK_ESCAPE) input.cancelPressed = true;
        else if (vk == VK_RETURN) input.confirmPressed = true;
        else if (vk == VK_LEFT) input.navLeft = true;
        else if (vk == VK_RIGHT) input.navRight = true;
        else if (vk == VK_UP) input.navUp = true;
        else if (vk == VK_DOWN) input.navDown = true;
        else if (vk == VK_TAB) {
            if ((GetKeyState(VK_SHIFT) & 0x8000) != 0) input.navPrev = true;
            else input.navNext = true;
        } else if (ctrlDown && vk == 'V') input.pasteRequested = true;
        else if (ctrlDown && vk == 'C') input.copyRequested = true;
    }

    [[nodiscard]] ID2D1RenderTarget* ActiveD2DTarget() const noexcept {
        return d2dContext ? static_cast<ID2D1RenderTarget*>(d2dContext.Get())
                          : static_cast<ID2D1RenderTarget*>(d2dHwndTarget.Get());
    }

    [[nodiscard]] static D2D1_COLOR_F ToD2D(Color c) noexcept {
        return D2D1::ColorF(c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f);
    }

    bool TryLoadD2DRuntime() {
        if (!hModD2D1) hModD2D1 = LoadLibraryW(L"d2d1.dll");
        if (!hModDWrite) hModDWrite = LoadLibraryW(L"dwrite.dll");
        if (!hModD2D1 || !hModDWrite) return false;

        using D2D1CreateFactoryFn   = HRESULT(WINAPI*)(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS*, void**);
        using DWriteCreateFactoryFn = HRESULT(WINAPI*)(DWRITE_FACTORY_TYPE, REFIID, IUnknown**);

        auto pD2D1Create = reinterpret_cast<D2D1CreateFactoryFn>(
            reinterpret_cast<void*>(GetProcAddress(hModD2D1, "D2D1CreateFactory")));
        auto pDWriteCreate = reinterpret_cast<DWriteCreateFactoryFn>(
            reinterpret_cast<void*>(GetProcAddress(hModDWrite, "DWriteCreateFactory")));

        if (!pD2D1Create || !pDWriteCreate) return false;

        if (!d2dFactory && FAILED(pD2D1Create(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), nullptr,
                                              reinterpret_cast<void**>(d2dFactory.Put())))) {
            return false;
        }
        if (!dwriteFactory && FAILED(pDWriteCreate(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                                  reinterpret_cast<IUnknown**>(dwriteFactory.Put())))) {
            return false;
        }
        return true;
    }

    void InitGraphicsBackend() {
        activeD2D = false;
        textWidthCacheRegular.clear();
        textWidthCacheBold.clear();

        if (preferD2D && TryLoadD2DRuntime()) {
            RebuildDWriteFormats();
            if (hwnd && d2dFactory && !externalSwapChain && !d2dHwndTarget) {
                RECT rc{};
                GetClientRect(hwnd, &rc);
                const D2D1_SIZE_U sz = D2D1::SizeU(std::max<LONG>(1, rc.right - rc.left), std::max<LONG>(1, rc.bottom - rc.top));
                if (SUCCEEDED(d2dFactory->CreateHwndRenderTarget(
                        D2D1::RenderTargetProperties(),
                        D2D1::HwndRenderTargetProperties(hwnd, sz),
                        d2dHwndTarget.Put())) && d2dHwndTarget) {
                    d2dHwndTarget->SetDpi(96.0f, 96.0f);
                    d2dHwndTarget->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_CLEARTYPE);
                    d2dHwndTarget->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                    if (SUCCEEDED(d2dHwndTarget->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1), d2dBrush.Put()))) {
                        activeD2D = true;
                    }
                }
            } else if (ActiveD2DTarget() != nullptr) {
                activeD2D = true;
            }
        }

        if (!activeD2D) {
            CleanupD2DResources();
            RebuildGdiFonts();
        }
    }

    void RebuildDWriteFormats() {
        dwriteRegular.Reset();
        dwriteBold.Reset();
        textLayoutCache.clear();
        textWidthCacheRegular.clear();
        textWidthCacheBold.clear();
        wrapTextCache.clear();

        const float fontSize = 14.0f * dpiScale;
        if (dwriteFactory) {
            dwriteFactory->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
                                            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                            fontSize, L"", dwriteRegular.Put());
            dwriteFactory->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_BOLD,
                                            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                            fontSize, L"", dwriteBold.Put());
            auto setupFmt = [&](IDWriteTextFormat* fmt) {
                if (!fmt) return;
                fmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                fmt->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
                ComPtr<IDWriteInlineObject> ellipsis;
                if (SUCCEEDED(dwriteFactory->CreateEllipsisTrimmingSign(fmt, ellipsis.Put()))) {
                    DWRITE_TRIMMING trim{ DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
                    fmt->SetTrimming(&trim, ellipsis.Get());
                }
            };
            setupFmt(dwriteRegular.Get());
            setupFmt(dwriteBold.Get());
        }
    }

    bool InitD2DFromSwapChain(IDXGISwapChain1* swapChain) {
        if (!TryLoadD2DRuntime()) return false;
        RebuildDWriteFormats();
        ComPtr<IDXGIDevice> dxgiDevice;
        if (FAILED(swapChain->GetDevice(IID_PPV_ARGS(dxgiDevice.Put())))) return false;
        if (FAILED(d2dFactory->CreateDevice(dxgiDevice.Get(), d2dDevice.Put()))) return false;
        if (FAILED(d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, d2dContext.Put()))) return false;
        d2dContext->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1), d2dBrush.Put());
        return CreateD2DTargetFromSwapChain(swapChain);
    }

    bool CreateD2DTargetFromSwapChain(IDXGISwapChain1* swapChain) {
        ComPtr<IDXGISurface> dxgiBackBuffer;
        if (FAILED(swapChain->GetBuffer(0, IID_PPV_ARGS(dxgiBackBuffer.Put())))) return false;
        const D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(
            D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)
        );
        if (FAILED(d2dContext->CreateBitmapFromDxgiSurface(dxgiBackBuffer.Get(), &bp, d2dTargetBitmap.Put()))) return false;
        d2dContext->SetTarget(d2dTargetBitmap.Get());
        d2dContext->SetDpi(96.0f, 96.0f);
        return true;
    }

    void CleanupD2DResources() {
        d2dBgBitmap.Reset();
        d2dBgTarget.Reset();
        d2dBgW = 0;
        d2dBgH = 0;
        textLayoutCache.clear();
        d2dBrush.Reset();
        d2dTargetBitmap.Reset();
        d2dContext.Reset();
        d2dDevice.Reset();
        d2dHwndTarget.Reset();
        dwriteRegular.Reset();
        dwriteBold.Reset();
        dwriteFactory.Reset();
        d2dFactory.Reset();
    }

    void CleanupGdiResources() {
        for (const auto& [_, brush] : brushCache) DeleteObject(brush);
        for (const auto& [_, pen] : penCache) DeleteObject(pen);
        brushCache.clear();
        penCache.clear();
        if (fontRegular) { DeleteObject(fontRegular); fontRegular = nullptr; }
        if (fontBold) { DeleteObject(fontBold); fontBold = nullptr; }
        if (checkDC) { SelectObject(checkDC, oldCheckBM); DeleteObject(checkBM); DeleteDC(checkDC); checkDC = nullptr; }
        if (backDC) { SelectObject(backDC, oldBackBM); DeleteObject(backBM); DeleteDC(backDC); backDC = nullptr; backW = backH = 0; }
        if (bgDC) { SelectObject(bgDC, oldBgBM); DeleteObject(bgBM); DeleteDC(bgDC); bgDC = nullptr; bgW = bgH = 0; }
        if (pixelDC) { SelectObject(pixelDC, oldPixelBM); DeleteObject(pixelBM); DeleteDC(pixelDC); pixelDC = nullptr; }
    }

    void CleanupResources() {
        CleanupD2DResources();
        CleanupGdiResources();
    }

    int CalcTextWidthD2D(std::string_view textUtf8, bool bold) {
        if (textUtf8.empty() || !dwriteFactory) return 0;
        auto& cache = bold ? textWidthCacheBold : textWidthCacheRegular;
        if (const auto it = cache.find(textUtf8); it != cache.end()) return it->second;
        if (cache.size() > 512) cache.clear();

        const std::wstring w = Utf8ToWide(textUtf8);
        IDWriteTextFormat* fmt = bold ? dwriteBold.Get() : dwriteRegular.Get();
        ComPtr<IDWriteTextLayout> layout;
        if (SUCCEEDED(dwriteFactory->CreateTextLayout(w.c_str(), static_cast<UINT32>(w.size()), fmt, 4096.0f, 100.0f, layout.Put()))) {
            DWRITE_TEXT_METRICS metrics{};
            layout->GetMetrics(&metrics);
            const int width = static_cast<int>(std::ceil(metrics.widthIncludingTrailingWhitespace));
            cache.emplace(std::string(textUtf8), width);
            return width;
        }
        return 0;
    }

    void DrawGlassBackdropD2D(int w, int h) {
        ID2D1RenderTarget* mainRt = ActiveD2DTarget();
        if (!mainRt || w <= 0 || h <= 0) return;

        hasBackdropAnimation = style.enableBackdropAnim;
        const DWORD now        = GetTickCount();
        const DWORD intervalMs = (style.backdropFps > 0) ? (1000u / static_cast<UINT>(style.backdropFps)) : 66u;
        const bool sizeChanged = (!d2dBgTarget || d2dBgW != w || d2dBgH != h);
        const bool themeChg    = (lastD2dBgTheme != currentTheme);
        const bool timeElapsed = style.enableBackdropAnim && (now - lastD2dBgTime >= intervalMs);

        if (sizeChanged) {
            d2dBgBitmap.Reset();
            d2dBgTarget.Reset();
            const D2D1_SIZE_F sz = D2D1::SizeF(static_cast<float>(w), static_cast<float>(h));
            if (SUCCEEDED(mainRt->CreateCompatibleRenderTarget(sz, d2dBgTarget.Put()))) {
                d2dBgTarget->GetBitmap(d2dBgBitmap.Put());
                d2dBgW = w;
                d2dBgH = h;
            }
        }

        if (d2dBgTarget && (sizeChanged || themeChg || timeElapsed)) {
            lastD2dBgTime  = now;
            lastD2dBgTheme = currentTheme;

            d2dBgTarget->BeginDraw();
            d2dBgTarget->SetTransform(D2D1::Matrix3x2F::Identity());
            ID2D1RenderTarget* rt = d2dBgTarget.Get();

            if (d2dBackdropStartMs == 0) {
                d2dBackdropStartMs = now;
                backdropSeed       = static_cast<float>(now % 10000u) * 0.137f;
            }
            const float t = ((now - d2dBackdropStartMs) * 0.0014f) + backdropSeed;

            const D2D1_RECT_F fullRect = D2D1::RectF(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));
            const std::array<D2D1_GRADIENT_STOP, 2> stops = {{
                { 0.0f, ToD2D(style.backdropTop) },
                { 1.0f, ToD2D(style.backdropBot) }
            }};
            ComPtr<ID2D1GradientStopCollection> stopCol;
            if (SUCCEEDED(rt->CreateGradientStopCollection(stops.data(), static_cast<UINT32>(stops.size()), stopCol.Put()))) {
                ComPtr<ID2D1LinearGradientBrush> gradBrush;
                if (SUCCEEDED(rt->CreateLinearGradientBrush(
                    D2D1::LinearGradientBrushProperties(D2D1::Point2F(0.0f, 0.0f), D2D1::Point2F(static_cast<float>(w), static_cast<float>(h))),
                    stopCol.Get(), gradBrush.Put()))) {
                    rt->FillRectangle(fullRect, gradBrush.Get());
                }
            }

            if (style.enableBackdropAnim) {
                const float minDim = static_cast<float>(std::min(w, h));
                const float maxDim = static_cast<float>(std::max(w, h));

                auto drawRadialOrb = [&](float cx, float cy, float r, Color col) {
                    const std::array<D2D1_GRADIENT_STOP, 2> orbStops = {{
                        { 0.0f, ToD2D(col) },
                        { 1.0f, ToD2D(col.WithAlpha(0)) }
                    }};
                    ComPtr<ID2D1GradientStopCollection> orbCol;
                    if (SUCCEEDED(rt->CreateGradientStopCollection(orbStops.data(), static_cast<UINT32>(orbStops.size()), orbCol.Put()))) {
                        ComPtr<ID2D1RadialGradientBrush> radBrush;
                        if (SUCCEEDED(rt->CreateRadialGradientBrush(
                            D2D1::RadialGradientBrushProperties(D2D1::Point2F(cx, cy), D2D1::Point2F(0.0f, 0.0f), r, r),
                            orbCol.Get(), radBrush.Put()))) {
                            rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r, r), radBrush.Get());
                        }
                    }
                };

                const float ox1 = (std::sin(t * 0.73f) * 0.6f + std::cos(t * 0.31f) * 0.4f) * S(75);
                const float oy1 = (std::cos(t * 0.61f) * 0.6f + std::sin(t * 0.27f) * 0.4f) * S(60);
                const float ox2 = (std::cos(t * 0.53f + 1.4f) * 0.6f + std::sin(t * 0.23f) * 0.4f) * S(85);
                const float oy2 = (std::sin(t * 0.67f + 0.8f) * 0.6f + std::cos(t * 0.29f) * 0.4f) * S(65);
                const float ox3 = std::sin(t * 0.41f + 2.1f) * S(65);
                const float oy3 = std::cos(t * 0.37f + 1.1f) * S(55);

                drawRadialOrb(w * 0.80f + ox1, h * 0.22f + oy1, minDim * 0.46f, style.backdropOrb1);
                drawRadialOrb(w * 0.66f + ox2, h * 0.72f + oy2, minDim * 0.43f, style.backdropOrb2);
                drawRadialOrb(w * 0.14f + ox3, h * 0.54f + oy3, maxDim * 0.36f, style.backdropOrb3);
            }

            d2dBgTarget->EndDraw();
        }

        if (d2dBgBitmap) {
            mainRt->DrawBitmap(d2dBgBitmap.Get(), D2D1::RectF(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h)));
        }
    }

    void DrawRoundRectD2D(int x, int y, int w, int h, int radius, Color fill, Color borderCol) {
        ID2D1RenderTarget* rt = ActiveD2DTarget();
        if (!rt || !d2dBrush || w <= 0 || h <= 0) return;
        const D2D1_ROUNDED_RECT rr = {
            D2D1::RectF(static_cast<float>(x), static_cast<float>(y), static_cast<float>(x + w), static_cast<float>(y + h)),
            static_cast<float>(radius), static_cast<float>(radius)
        };
        if (fill.a > 0) {
            d2dBrush->SetColor(ToD2D(fill));
            rt->FillRoundedRectangle(&rr, d2dBrush.Get());
        }
        if (borderCol.a > 0 && borderCol != fill) {
            d2dBrush->SetColor(ToD2D(borderCol));
            rt->DrawRoundedRectangle(&rr, d2dBrush.Get(), 1.0f);
        }
    }

    void DrawMeshRectD2D(int x, int y, int w, int h, int radius, Color c1, Color c2, Color rimOverride) {
        ID2D1RenderTarget* rt = ActiveD2DTarget();
        if (!rt || w <= 0 || h <= 0) return;
        const D2D1_ROUNDED_RECT rr = {
            D2D1::RectF(static_cast<float>(x), static_cast<float>(y), static_cast<float>(x + w), static_cast<float>(y + h)),
            static_cast<float>(radius), static_cast<float>(radius)
        };

        if (c1.a > 0) {
            const std::array<D2D1_GRADIENT_STOP, 2> stops = {{ { 0.0f, ToD2D(c1) }, { 1.0f, ToD2D(c2) } }};
            ComPtr<ID2D1GradientStopCollection> stopCol;
            if (SUCCEEDED(rt->CreateGradientStopCollection(stops.data(), static_cast<UINT32>(stops.size()), stopCol.Put()))) {
                ComPtr<ID2D1LinearGradientBrush> gradBrush;
                if (SUCCEEDED(rt->CreateLinearGradientBrush(
                    D2D1::LinearGradientBrushProperties(D2D1::Point2F(static_cast<float>(x), static_cast<float>(y)),
                                                        D2D1::Point2F(static_cast<float>(x), static_cast<float>(y + h))),
                    stopCol.Get(), gradBrush.Put()))) {
                    rt->FillRoundedRectangle(&rr, gradBrush.Get());
                }
            }
        }

        const Color rimTop = (rimOverride.a > 0) ? rimOverride : style.buttonRimTop;
        const Color rimBot = (rimOverride.a > 0 && rimOverride != style.buttonRimTop)
            ? rimOverride.ScaleAlpha(0.35f)
            : style.buttonRimBot;
        if (rimTop.a > 0) {
            const std::array<D2D1_GRADIENT_STOP, 2> rimStops = {{ { 0.0f, ToD2D(rimTop) }, { 1.0f, ToD2D(rimBot) } }};
            ComPtr<ID2D1GradientStopCollection> rimCol;
            if (SUCCEEDED(rt->CreateGradientStopCollection(rimStops.data(), static_cast<UINT32>(rimStops.size()), rimCol.Put()))) {
                ComPtr<ID2D1LinearGradientBrush> rimBrush;
                if (SUCCEEDED(rt->CreateLinearGradientBrush(
                    D2D1::LinearGradientBrushProperties(D2D1::Point2F(static_cast<float>(x), static_cast<float>(y)),
                                                        D2D1::Point2F(static_cast<float>(x), static_cast<float>(y + h))),
                    rimCol.Get(), rimBrush.Put()))) {
                    const D2D1_ROUNDED_RECT borderRR = {
                        D2D1::RectF(x + 0.5f, y + 0.5f, std::max(0.0f, static_cast<float>(x + w) - 0.5f), std::max(0.0f, static_cast<float>(y + h) - 0.5f)),
                        static_cast<float>(radius), static_cast<float>(radius)
                    };
                    rt->DrawRoundedRectangle(&borderRR, rimBrush.Get(), 1.0f);
                }
            }
        }
    }

    void DrawGlassPanelRectD2D(int x, int y, int w, int h, int radius, Color fill, Color borderCol) {
        ID2D1RenderTarget* rt = ActiveD2DTarget();
        if (!rt || w <= 0 || h <= 0) return;

        DrawRoundRectD2D(x, y, w, h, radius, fill, Color(0, 0, 0, 0));

        const Color topRim = (borderCol.a > 0) ? borderCol : Color(255, 255, 255, 75);
        const Color botRim = topRim.ScaleAlpha(0.35f);
        const std::array<D2D1_GRADIENT_STOP, 2> glassStops = {{ { 0.0f, ToD2D(topRim) }, { 1.0f, ToD2D(botRim) } }};
        ComPtr<ID2D1GradientStopCollection> glassCol;
        if (SUCCEEDED(rt->CreateGradientStopCollection(glassStops.data(), static_cast<UINT32>(glassStops.size()), glassCol.Put()))) {
            ComPtr<ID2D1LinearGradientBrush> glassBrush;
            if (SUCCEEDED(rt->CreateLinearGradientBrush(
                D2D1::LinearGradientBrushProperties(D2D1::Point2F(static_cast<float>(x), static_cast<float>(y)),
                                                    D2D1::Point2F(static_cast<float>(x), static_cast<float>(y + h))),
                glassCol.Get(), glassBrush.Put()))) {
                const D2D1_ROUNDED_RECT borderRR = {
                    D2D1::RectF(x + 0.5f, y + 0.5f, std::max(0.0f, static_cast<float>(x + w) - 0.5f), std::max(0.0f, static_cast<float>(y + h) - 0.5f)),
                    static_cast<float>(radius), static_cast<float>(radius)
                };
                rt->DrawRoundedRectangle(&borderRR, glassBrush.Get(), 1.0f);
            }
        }
    }

    void DrawTextD2D(int x, int y, int w, int h, std::string_view textUtf8, Color col, bool bold, TextAlign align, float fontScale) {
        ID2D1RenderTarget* rt  = ActiveD2DTarget();
        IDWriteTextFormat* fmt = bold ? dwriteBold.Get() : dwriteRegular.Get();
        if (!rt || !d2dBrush || !dwriteFactory || !fmt || textUtf8.empty() || w <= 0) return;

        const int scaleMilli = static_cast<int>(std::round(fontScale * 1000.0f));
        TextLayoutKey key{ std::string(textUtf8), w, h, scaleMilli, bold, align };
        auto it = textLayoutCache.find(key);
        IDWriteTextLayout* layoutPtr = nullptr;

        if (it != textLayoutCache.end()) {
            layoutPtr = it->second.Get();
        } else {
            if (textLayoutCache.size() > 256) textLayoutCache.clear();
            const std::wstring textW = Utf8ToWide(textUtf8);
            ComPtr<IDWriteTextLayout> newLayout;
            if (SUCCEEDED(dwriteFactory->CreateTextLayout(textW.c_str(), static_cast<UINT32>(textW.size()), fmt,
                                                          static_cast<float>(w), static_cast<float>(h), newLayout.Put()))) {
                if (align == TextAlign::Center) newLayout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                else if (align == TextAlign::Right) newLayout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
                else newLayout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

                if (std::abs(fontScale - 1.0f) > 0.01f && !textW.empty()) {
                    const DWRITE_TEXT_RANGE fullRange{ 0, static_cast<UINT32>(textW.size()) };
                    newLayout->SetFontSize(14.0f * dpiScale * fontScale, fullRange);
                }

                layoutPtr = newLayout.Get();
                textLayoutCache.emplace(std::move(key), std::move(newLayout));
            }
        }

        if (layoutPtr) {
            d2dBrush->SetColor(ToD2D(col));
            rt->DrawTextLayout(D2D1::Point2F(static_cast<float>(x), static_cast<float>(y)),
                               layoutPtr, d2dBrush.Get(), D2D1_DRAW_TEXT_OPTIONS_NONE);
        }
    }

    // --- HELPERS & PRIMITIVAS GDI (FALLBACK) ---

    void RebuildGdiFonts() {
        if (fontRegular) { DeleteObject(fontRegular); fontRegular = nullptr; }
        if (fontBold) { DeleteObject(fontBold); fontBold = nullptr; }
        textWidthCacheRegular.clear();
        textWidthCacheBold.clear();
        wrapTextCache.clear();

        fontRegular = CreateFontW(static_cast<int>(16 * dpiScale), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        fontBold = CreateFontW(static_cast<int>(16 * dpiScale), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                               DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                               CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    }

    void EnsureBackBuffer(HDC realDC, int w, int h) {
        if (backDC && backW == w && backH == h) return;
        if (backDC) { SelectObject(backDC, oldBackBM); DeleteObject(backBM); DeleteDC(backDC); }
        backDC    = CreateCompatibleDC(realDC);
        backBM    = CreateCompatibleBitmap(realDC, w, h);
        oldBackBM = SelectObject(backDC, backBM);
        backW     = w;
        backH     = h;
    }

    void EnsureCheckBuffer(int bigSz) {
        if (checkDC && cachedCheckBigSz == bigSz) return;
        if (checkDC) { SelectObject(checkDC, oldCheckBM); DeleteObject(checkBM); DeleteDC(checkDC); }
        checkDC          = CreateCompatibleDC(hdc);
        checkBM          = CreateCompatibleBitmap(hdc, bigSz, bigSz);
        oldCheckBM       = SelectObject(checkDC, checkBM);
        cachedCheckBigSz = bigSz;
    }

    HDC GetSolidPixelDC(Color col) {
        if (!pixelDC) {
            pixelDC    = CreateCompatibleDC(hdc);
            pixelBM    = CreateCompatibleBitmap(hdc, 1, 1);
            oldPixelBM = SelectObject(pixelDC, pixelBM);
        }
        SetPixel(pixelDC, 0, 0, RGB(col.r, col.g, col.b));
        return pixelDC;
    }

    HBRUSH GetBrush(Color c) {
        const uint32_t key = c.PackARGB();
        if (const auto it = brushCache.find(key); it != brushCache.end()) return it->second;
        HBRUSH b = CreateSolidBrush(RGB(c.r, c.g, c.b));
        brushCache.insert_or_assign(key, b);
        return b;
    }

    HPEN GetPen(Color c, int width = 1) {
        const uint64_t key = (static_cast<uint64_t>(width) << 32) | c.PackARGB();
        if (const auto it = penCache.find(key); it != penCache.end()) return it->second;
        HPEN p = CreatePen(PS_SOLID, width, RGB(c.r, c.g, c.b));
        penCache.insert_or_assign(key, p);
        return p;
    }

    int CalcTextWidthGDI(std::string_view textUtf8, bool bold) {
        if (!hdc || textUtf8.empty()) return 0;
        auto& cache = bold ? textWidthCacheBold : textWidthCacheRegular;
        if (const auto it = cache.find(textUtf8); it != cache.end()) return it->second;
        if (cache.size() > 512) cache.clear();

        const std::wstring w = Utf8ToWide(textUtf8);
        SelectObject(hdc, bold ? fontBold : fontRegular);
        SIZE sz{};
        GetTextExtentPoint32W(hdc, w.c_str(), static_cast<int>(w.size()), &sz);
        cache.emplace(std::string(textUtf8), sz.cx);
        return sz.cx;
    }

    void DrawGlassBackdropGDI(int w, int h) {
        if (!hdc || w <= 0 || h <= 0) return;
        hasBackdropAnimation = style.enableBackdropAnim;

        const DWORD now        = GetTickCount();
        const DWORD intervalMs = (style.backdropFps > 0) ? (1000u / static_cast<UINT>(style.backdropFps)) : 66u;
        const bool sizeChanged = (!bgDC || bgW != w || bgH != h);
        const bool themeChg    = (lastBgTheme != currentTheme);
        const bool timeElapsed = style.enableBackdropAnim && (now - lastBgDrawTime >= intervalMs);

        if (sizeChanged) {
            if (bgDC) { SelectObject(bgDC, oldBgBM); DeleteObject(bgBM); DeleteDC(bgDC); }
            bgDC    = CreateCompatibleDC(hdc);
            bgBM    = CreateCompatibleBitmap(hdc, w, h);
            oldBgBM = SelectObject(bgDC, bgBM);
            bgW     = w;
            bgH     = h;
        }

        if (sizeChanged || themeChg || timeElapsed) {
            lastBgDrawTime = now;
            lastBgTheme    = currentTheme;
            HDC prevHdc    = hdc;
            hdc            = bgDC;

            if (gdiBackdropStartMs == 0) {
                gdiBackdropStartMs = now;
                backdropSeed       = static_cast<float>(now % 10000u) * 0.137f;
            }
            const float t = ((now - gdiBackdropStartMs) * 0.0014f) + backdropSeed;

            std::array<TRIVERTEX, 2> verts = {{
                { 0, 0, static_cast<COLOR16>(style.backdropTop.r << 8), static_cast<COLOR16>(style.backdropTop.g << 8), static_cast<COLOR16>(style.backdropTop.b << 8), 0xFF00 },
                { w, h, static_cast<COLOR16>(style.backdropBot.r << 8), static_cast<COLOR16>(style.backdropBot.g << 8), static_cast<COLOR16>(style.backdropBot.b << 8), 0xFF00 }
            }};
            GRADIENT_RECT gRect{ 0, 1 };
            GradientFill(hdc, verts.data(), static_cast<ULONG>(verts.size()), &gRect, 1, GRADIENT_FILL_RECT_V);

            if (style.enableBackdropAnim) {
                auto drawSoftOrb = [&](int cx, int cy, int r, Color col) {
                    HDC orbDC = GetSolidPixelDC(col);
                    for (int step = 4; step >= 1; --step) {
                        const int curR   = (r * step) / 4;
                        const BYTE alpha = static_cast<BYTE>(col.a / 4);
                        BLENDFUNCTION bf{ AC_SRC_OVER, 0, alpha, 0 };
                        AlphaBlend(hdc, cx - curR, cy - curR, curR * 2, curR * 2, orbDC, 0, 0, 1, 1, bf);
                    }
                };

                const float ox1 = (std::sin(t * 0.73f) * 0.6f + std::cos(t * 0.31f) * 0.4f) * S(75);
                const float oy1 = (std::cos(t * 0.61f) * 0.6f + std::sin(t * 0.27f) * 0.4f) * S(60);
                const float ox2 = (std::cos(t * 0.53f + 1.4f) * 0.6f + std::sin(t * 0.23f) * 0.4f) * S(85);
                const float oy2 = (std::sin(t * 0.67f + 0.8f) * 0.6f + std::cos(t * 0.29f) * 0.4f) * S(65);
                const int minDim = std::min(w, h);
                drawSoftOrb(static_cast<int>(w * 0.80f + ox1), static_cast<int>(h * 0.22f + oy1), static_cast<int>(minDim * 0.35f), style.backdropOrb1);
                drawSoftOrb(static_cast<int>(w * 0.66f + ox2), static_cast<int>(h * 0.72f + oy2), static_cast<int>(minDim * 0.32f), style.backdropOrb2);
            }

            hdc = prevHdc;
        }

        BitBlt(hdc, 0, 0, w, h, bgDC, 0, 0, SRCCOPY);
    }

    void DrawGlassBackdrop(int w, int h) {
        if (activeD2D) DrawGlassBackdropD2D(w, h);
        else DrawGlassBackdropGDI(w, h);
    }

    void DrawRoundRect(int x, int y, int w, int h, int radius, Color fill, Color borderCol) {
        if (activeD2D) { DrawRoundRectD2D(x, y, w, h, radius, fill, borderCol); return; }
        if (!hdc || w <= 0 || h <= 0) return;
        HGDIOBJ oldB = SelectObject(hdc, GetBrush(fill));
        HGDIOBJ oldP = SelectObject(hdc, GetPen(borderCol, 1));
        if (radius > 0) RoundRect(hdc, x, y, x + w, y + h, radius, radius);
        else Rectangle(hdc, x, y, x + w, y + h);
        SelectObject(hdc, oldB);
        SelectObject(hdc, oldP);
    }

    void DrawMeshRect(int x, int y, int w, int h, int radius, Color c1, Color c2, Color rimOverride) {
        if (activeD2D) { DrawMeshRectD2D(x, y, w, h, radius, c1, c2, rimOverride); return; }
        if (!hdc || w <= 0 || h <= 0) return;
        const int saved = SaveDC(hdc);
        HRGN rgn = CreateRoundRectRgn(x, y, x + w + 1, y + h + 1, radius, radius);
        SelectClipRgn(hdc, rgn);
        std::array<TRIVERTEX, 2> verts = {{
            { x, y, static_cast<COLOR16>(c1.r << 8), static_cast<COLOR16>(c1.g << 8), static_cast<COLOR16>(c1.b << 8), 0xFF00 },
            { x + w, y + h, static_cast<COLOR16>(c2.r << 8), static_cast<COLOR16>(c2.g << 8), static_cast<COLOR16>(c2.b << 8), 0xFF00 }
        }};
        GRADIENT_RECT gRect{ 0, 1 };
        GradientFill(hdc, verts.data(), static_cast<ULONG>(verts.size()), &gRect, 1, GRADIENT_FILL_RECT_V);
        RestoreDC(hdc, saved);
        DeleteObject(rgn);

        const Color rimCol = (rimOverride.a > 0) ? rimOverride : Color::Lerp(c1, Color(255, 255, 255, 255), 0.25f);
        HGDIOBJ oldB = SelectObject(hdc, GetStockObject(NULL_BRUSH));
        HGDIOBJ oldP = SelectObject(hdc, GetPen(rimCol, 1));
        RoundRect(hdc, x, y, x + w, y + h, radius, radius);
        SelectObject(hdc, oldB);
        SelectObject(hdc, oldP);
    }

    void DrawGlassPanelRect(int x, int y, int w, int h, int radius, Color fill, Color borderCol) {
        if (activeD2D) { DrawGlassPanelRectD2D(x, y, w, h, radius, fill, borderCol); return; }
        if (!hdc || w <= 0 || h <= 0) return;
        DrawRoundRect(x, y, w, h, radius, fill, Color::Lerp(borderCol, Color(255, 255, 255, 255), 0.18f));
    }

    void DrawLine(int x1, int y1, int x2, int y2, Color col) {
        if (activeD2D) {
            ID2D1RenderTarget* rt = ActiveD2DTarget();
            if (!rt || !d2dBrush) return;
            d2dBrush->SetColor(ToD2D(col));
            rt->DrawLine(D2D1::Point2F(static_cast<float>(x1), static_cast<float>(y1)),
                         D2D1::Point2F(static_cast<float>(x2), static_cast<float>(y2)), d2dBrush.Get(), 1.0f);
            return;
        }
        HGDIOBJ oldP = SelectObject(hdc, GetPen(col, 1));
        MoveToEx(hdc, x1, y1, nullptr);
        LineTo(hdc, x2, y2);
        SelectObject(hdc, oldP);
    }

    void ExecuteCmdList(std::span<const DrawCmd> cmds) {
        using enum DrawOp;
        for (const auto& cmd : cmds) {
            switch (cmd.op) {
                case RoundRect:
                    DrawRoundRect(cmd.x, cmd.y, cmd.w, cmd.h, cmd.radius, cmd.col1, cmd.col2);
                    if (cmd.strOffset > 0 && cmd.strOffset <= iconCallbacks.size()) {
                        const auto& cb = iconCallbacks.at(cmd.strOffset - 1u);
                        if (cb) cb(cmd.x, cmd.y, cmd.w, cmd.h);
                    }
                    break;
                case MeshRect:
                    DrawMeshRect(cmd.x, cmd.y, cmd.w, cmd.h, cmd.radius, cmd.col1, cmd.col2, cmd.col3);
                    if (cmd.strOffset > 0 && cmd.strOffset <= iconCallbacks.size()) {
                        const auto& cb = iconCallbacks.at(cmd.strOffset - 1u);
                        if (cb) cb(cmd.x, cmd.y, cmd.w, cmd.h);
                    }
                    break;
                case GlassPanel:
                    DrawGlassPanelRect(cmd.x, cmd.y, cmd.w, cmd.h, cmd.radius, cmd.col1, cmd.col2);
                    break;
                case Line:
                    DrawLine(cmd.x, cmd.y, cmd.w, cmd.h, cmd.col1);
                    break;
                case Text:
                    if (activeD2D) {
                        DrawTextD2D(cmd.x, cmd.y, cmd.w, cmd.h, ResolveCmdString(cmd), cmd.col1, cmd.bold, cmd.align, cmd.fontScale);
                    } else if (hdc && cmd.w > 0) {
                        const std::wstring textW = Utf8ToWide(ResolveCmdString(cmd));
                        if (!textW.empty()) {
                            SetBkMode(hdc, TRANSPARENT);
                            SetTextColor(hdc, RGB(cmd.col1.r, cmd.col1.g, cmd.col1.b));
                            SelectObject(hdc, cmd.bold ? fontBold : fontRegular);
                            UINT uAlign = DT_LEFT;
                            if (cmd.align == TextAlign::Center) uAlign = DT_CENTER;
                            else if (cmd.align == TextAlign::Right) uAlign = DT_RIGHT;
                            RECT rc{ cmd.x, cmd.y, cmd.x + cmd.w, cmd.y + cmd.h };
                            DrawTextW(hdc, textW.c_str(), -1, &rc, uAlign | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
                        }
                    }
                    break;
                case Checkmark:
                    DrawCheckmarkCmd(cmd.x, cmd.y, cmd.w, cmd.col1, cmd.col2);
                    break;
                case ComboArrow:
                    DrawComboArrowCmd(cmd.x, cmd.y, cmd.w, cmd.h, cmd.flag, cmd.col1);
                    break;
                case DimOverlay:
                    if (activeD2D) {
                        DrawRoundRectD2D(0, 0, cmd.w, cmd.h, 0, cmd.col1, cmd.col1);
                    } else if (hdc && cmd.w > 0 && cmd.h > 0) {
                        HDC dimDC = GetSolidPixelDC(cmd.col1);
                        BLENDFUNCTION bf{ AC_SRC_OVER, 0, cmd.col1.a, 0 };
                        AlphaBlend(hdc, 0, 0, cmd.w, cmd.h, dimDC, 0, 0, 1, 1, bf);
                    }
                    break;
                case PushClip:
                    if (activeD2D) {
                        if (auto* rt = ActiveD2DTarget()) {
                            rt->PushAxisAlignedClip(
                                D2D1::RectF(static_cast<float>(cmd.x), static_cast<float>(cmd.y),
                                            static_cast<float>(cmd.x + cmd.w), static_cast<float>(cmd.y + cmd.h)),
                                D2D1_ANTIALIAS_MODE_ALIASED
                            );
                        }
                    } else if (hdc) {
                        SaveDC(hdc);
                        IntersectClipRect(hdc, cmd.x, cmd.y, cmd.x + cmd.w, cmd.y + cmd.h);
                    }
                    break;
                case PopClip:
                    if (activeD2D) {
                        if (auto* rt = ActiveD2DTarget()) rt->PopAxisAlignedClip();
                    } else if (hdc) {
                        RestoreDC(hdc, -1);
                    }
                    break;
            }
        }
    }

    void FlushAllLayers() {
        ExecuteCmdList(baseCmds);
        ExecuteCmdList(panelCmds);
        ExecuteCmdList(sideMenuCmds);
        ExecuteCmdList(modalCmds);
        ExecuteCmdList(comboCmds);
        ExecuteCmdList(overlayCmds);
        iconCallbacks.clear();
    }

    void DrawCheckmarkCmd(int x, int y, int boxSz, Color bgCol, Color chkCol) {
        if (activeD2D) {
            ID2D1RenderTarget* rt = ActiveD2DTarget();
            if (!rt || !d2dBrush) return;
            d2dBrush->SetColor(ToD2D(chkCol));
            const float stroke = std::max(1.8f, boxSz * 0.13f);
            rt->DrawLine(D2D1::Point2F(x + boxSz * 0.24f, y + boxSz * 0.52f),
                         D2D1::Point2F(x + boxSz * 0.43f, y + boxSz * 0.72f), d2dBrush.Get(), stroke);
            rt->DrawLine(D2D1::Point2F(x + boxSz * 0.43f, y + boxSz * 0.72f),
                         D2D1::Point2F(x + boxSz * 0.76f, y + boxSz * 0.30f), d2dBrush.Get(), stroke);
            return;
        }
        if (!hdc) return;
        constexpr int scale = 3;
        const int bigSz     = boxSz * scale;
        EnsureCheckBuffer(bigSz);

        RECT r{ 0, 0, bigSz, bigSz };
        FillRect(checkDC, &r, GetBrush(bgCol));

        LOGBRUSH lb{ BS_SOLID, RGB(chkCol.r, chkCol.g, chkCol.b), 0 };
        HPEN pen = ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_ROUND | PS_JOIN_ROUND,
                                std::max(3, static_cast<int>(bigSz * 0.13f)), &lb, 0, nullptr);
        HGDIOBJ oldP = SelectObject(checkDC, pen);
        MoveToEx(checkDC, static_cast<int>(bigSz * 0.24f), static_cast<int>(bigSz * 0.52f), nullptr);
        LineTo(checkDC, static_cast<int>(bigSz * 0.43f), static_cast<int>(bigSz * 0.72f));
        LineTo(checkDC, static_cast<int>(bigSz * 0.76f), static_cast<int>(bigSz * 0.30f));
        SelectObject(checkDC, oldP);
        DeleteObject(pen);

        SetStretchBltMode(hdc, HALFTONE);
        SetBrushOrgEx(hdc, 0, 0, nullptr);
        constexpr int pad = 2;
        StretchBlt(hdc, x + pad, y + pad, boxSz - pad * 2, boxSz - pad * 2,
                   checkDC, pad * scale, pad * scale, bigSz - pad * 2 * scale, bigSz - pad * 2 * scale, SRCCOPY);
    }

    void DrawComboArrowCmd(int x, int y, int w, int h, bool isOpen, Color col) {
        if (activeD2D) {
            ID2D1RenderTarget* rt = ActiveD2DTarget();
            if (!rt || !d2dBrush) return;
            d2dBrush->SetColor(ToD2D(col));
            const float cx     = x + w * 0.5f;
            const float cy     = y + h * 0.5f;
            const float sz     = static_cast<float>(S(4));
            const float stroke = std::max(1.5f, 1.4f * dpiScale);
            const float dy     = sz * 0.55f;
            if (isOpen) {
                rt->DrawLine(D2D1::Point2F(cx - sz, cy + dy), D2D1::Point2F(cx, cy - dy), d2dBrush.Get(), stroke);
                rt->DrawLine(D2D1::Point2F(cx, cy - dy), D2D1::Point2F(cx + sz, cy + dy), d2dBrush.Get(), stroke);
            } else {
                rt->DrawLine(D2D1::Point2F(cx - sz, cy - dy), D2D1::Point2F(cx, cy + dy), d2dBrush.Get(), stroke);
                rt->DrawLine(D2D1::Point2F(cx, cy + dy), D2D1::Point2F(cx + sz, cy - dy), d2dBrush.Get(), stroke);
            }
            return;
        }
        if (!hdc) return;
        const int cx = x + w / 2;
        const int cy = y + h / 2;
        const int sz = S(4);
        const int dy = static_cast<int>(std::round(sz * 0.55f));
        LOGBRUSH lb{ BS_SOLID, RGB(col.r, col.g, col.b), 0 };
        HPEN pen = ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_ROUND | PS_JOIN_ROUND,
                                std::max(2, static_cast<int>(1.4f * dpiScale)), &lb, 0, nullptr);
        HGDIOBJ oldP = SelectObject(hdc, pen);
        if (isOpen) {
            MoveToEx(hdc, cx - sz, cy + dy, nullptr);
            LineTo(hdc, cx, cy - dy);
            LineTo(hdc, cx + sz, cy + dy);
        } else {
            MoveToEx(hdc, cx - sz, cy - dy, nullptr);
            LineTo(hdc, cx, cy + dy);
            LineTo(hdc, cx + sz, cy - dy);
        }
        SelectObject(hdc, oldP);
        DeleteObject(pen);
    }

    static void EnableDPIAwareness() {
        HMODULE user32 = GetModuleHandleW(L"user32.dll");
        if (user32) {
            using SetProcessDpiAwarenessContextFn = BOOL(WINAPI*)(HANDLE);
            auto fn = reinterpret_cast<SetProcessDpiAwarenessContextFn>(
                reinterpret_cast<void*>(GetProcAddress(user32, "SetProcessDpiAwarenessContext")));
            if (fn) { fn(reinterpret_cast<HANDLE>(-4)); return; }
        }
        SetProcessDPIAware();
    }

    static float GetSystemDpiScale() {
        HDC screenDC  = GetDC(nullptr);
        const int dpi = GetDeviceCaps(screenDC, LOGPIXELSX);
        ReleaseDC(nullptr, screenDC);
        return static_cast<float>(dpi) / 96.0f;
    }

    static LRESULT CALLBACK StaticWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        Context* ctx = nullptr;
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
            ctx      = reinterpret_cast<Context*>(cs->lpCreateParams);
            SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ctx));
        } else {
            ctx = reinterpret_cast<Context*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
        }
        if (ctx) return ctx->WndProc(hWnd, msg, wParam, lParam);
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }

    LRESULT WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
            case WM_ERASEBKGND:
                return 1;

            case WM_DPICHANGED: {
                const UINT newDpi = HIWORD(wParam);
                dpiScale          = (newDpi > 0) ? (newDpi / 96.0f) : 1.0f;
                if (activeD2D) RebuildDWriteFormats();
                else RebuildGdiFonts();

                auto* suggested = reinterpret_cast<RECT*>(lParam);
                if (suggested) {
                    SetWindowPos(hWnd, nullptr, suggested->left, suggested->top,
                                 suggested->right - suggested->left,
                                 suggested->bottom - suggested->top,
                                 SWP_NOZORDER | SWP_NOACTIVATE);
                }
                InvalidateWindowRect(true);
                return 0;
            }

            case WM_GETMINMAXINFO: {
                auto* mmi            = reinterpret_cast<MINMAXINFO*>(lParam);
                mmi->ptMinTrackSize.x = S(minW);
                mmi->ptMinTrackSize.y = S(minH);
                return 0;
            }

            case WM_SIZE:
                clientW = LOWORD(lParam);
                clientH = HIWORD(lParam);
                if (activeD2D && d2dHwndTarget && clientW > 0 && clientH > 0) {
                    d2dHwndTarget->Resize(D2D1::SizeU(clientW, clientH));
                    d2dHwndTarget->SetDpi(96.0f, 96.0f);
                    d2dHwndTarget->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_CLEARTYPE);
                    d2dHwndTarget->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                }
                InvalidateWindowRect(true);
                return 0;

            case WM_TIMER:
                if (wParam == 1) {
                    InvalidateWindowRect(true);
                } else if (wParam == 2 && onTimer) {
                    onTimer();
                    InvalidateWindowRect(true);
                }
                return 0;

            case WM_DROPFILES: {
                HDROP hDrop      = reinterpret_cast<HDROP>(wParam);
                const UINT count = DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0);
                for (UINT i = 0; i < count; ++i) {
                    const UINT len = DragQueryFileW(hDrop, i, nullptr, 0);
                    if (len > 0 && onFileDrop) {
                        std::wstring path(len + 1, L'\0');
                        if (DragQueryFileW(hDrop, i, path.data(), len + 1) > 0) {
                            onFileDrop(WideToUtf8(path.c_str()));
                        }
                    }
                }
                DragFinish(hDrop);
                InvalidateWindowRect(true);
                return 0;
            }

            case WM_MOUSEMOVE: {
                const Vec2i pt{ static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
                if (pt == input.pointerPos) return 0;
                input.pointerPos = pt;

                if (!trackingMouse) {
                    TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hWnd, 0 };
                    TrackMouseEvent(&tme);
                    trackingMouse = true;
                }

                const int currentHover = GetHoveredRectIndex(input.pointerPos);
                if (currentHover != lastHoveredIndex || activeDragId != 0 || openComboId != 0 || !pendingTooltipText.empty()) {
                    lastHoveredIndex = currentHover;
                    InvalidateWindowRect(false);
                }
                return 0;
            }

            case WM_MOUSELEAVE:
                trackingMouse    = false;
                input.pointerPos = { -1, -1 };
                if (lastHoveredIndex != -1) {
                    lastHoveredIndex = -1;
                    InvalidateWindowRect(true);
                }
                return 0;

            case WM_MOUSEWHEEL:
                input.scrollDeltaY += static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / static_cast<float>(WHEEL_DELTA);
                InvalidateWindowRect(true);
                return 0;

            case WM_LBUTTONDOWN:
                input.pointerDown    = true;
                input.pointerClicked = true;
                input.pointerDownPos = input.pointerPos;
                SetCapture(hWnd);
                InvalidateWindowRect(true);
                return 0;

            case WM_LBUTTONUP:
                input.pointerDown     = false;
                input.pointerReleased = true;
                activeDragId          = 0;
                ReleaseCapture();
                InvalidateWindowRect(true);
                return 0;

            case WM_LBUTTONDBLCLK:
                input.doubleClicked  = true;
                input.pointerClicked = true;
                InvalidateWindowRect(true);
                return 0;

            case WM_RBUTTONDOWN:
                input.rightClicked = true;
                InvalidateWindowRect(true);
                return 0;

            case WM_CHAR:
                if (focusedInputId != 0) {
                    const wchar_t ch = static_cast<wchar_t>(wParam);
                    if (ch == L'\b') ++input.backspaceCount;
                    else if (ch >= 32) {
                        const std::wstring ws(1, ch);
                        input.textCommit.append(WideToUtf8(ws));
                    }
                    InvalidateWindowRect(true);
                    return 0;
                }
                break;

            case WM_KEYDOWN:
            case WM_SYSKEYDOWN:
                if (wParam < keyDown.size()) {
                    if (!keyDown.at(wParam)) keyPressed.at(wParam) = true;
                    keyDown.at(wParam) = true;
                }
                ProcessNavKey(static_cast<UINT>(wParam));
                if (focusedInputId != 0 || openComboId != 0 || !activePopupId.empty() || sideMenuBlocking) {
                    InvalidateWindowRect(true);
                    return 0;
                }
                break;

            case WM_KEYUP:
            case WM_SYSKEYUP:
                if (wParam < keyDown.size()) keyDown.at(wParam) = false;
                break;

            case WM_KILLFOCUS:
                input.pointerDown = false;
                activeDragId      = 0;
                focusedInputId    = 0;
                openComboId       = 0;
                input.pointerPos  = { -1, -1 };
                lastHoveredIndex  = -1;
                std::ranges::fill(keyDown, false);
                std::ranges::fill(keyPressed, false);
                InvalidateWindowRect(true);
                return 0;

            case WM_PAINT: {
                PAINTSTRUCT ps{};
                HDC realDC = BeginPaint(hWnd, &ps);
                RECT rc{};
                GetClientRect(hWnd, &rc);
                clientW = rc.right - rc.left;
                clientH = rc.bottom - rc.top;

                if (clientW > 0 && clientH > 0) {
                    if (activeD2D && d2dHwndTarget) {
                        d2dHwndTarget->BeginDraw();
                        d2dHwndTarget->SetTransform(D2D1::Matrix3x2F::Identity());
                        BeginFrameCore(clientW, clientH);
                        DrawGlassBackdrop(clientW, clientH);
                        if (renderCallback) renderCallback(*this);
                        EndFrameCore();
                        FlushAllLayers();
                        const HRESULT hr = d2dHwndTarget->EndDraw();
                        if (hr == D2DERR_RECREATE_TARGET || FAILED(hr)) {
                            CleanupResources();
                            InitGraphicsBackend();
                            if (!activeD2D) InvalidateWindowRect(true);
                        }
                        if (pendingAutoResizeH > 0 && hwnd) {
                            const int targetH  = pendingAutoResizeH;
                            pendingAutoResizeH = 0;
                            RECT rcWin{};
                            GetWindowRect(hwnd, &rcWin);
                            SetWindowPos(hwnd, nullptr, 0, 0, rcWin.right - rcWin.left, targetH,
                                         SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
                        }
                    } else {
                        EnsureBackBuffer(realDC, clientW, clientH);
                        hdc = backDC;
                        BeginFrameCore(clientW, clientH);
                        DrawGlassBackdrop(clientW, clientH);
                        if (renderCallback) renderCallback(*this);
                        EndFrameCore();
                        FlushAllLayers();
                        BitBlt(realDC, 0, 0, clientW, clientH, backDC, 0, 0, SRCCOPY);
                    }

                    if (pendingBackendSwitch) {
                        pendingBackendSwitch = false;
                        preferD2D            = pendingWantD2D;
                        CleanupResources();
                        InitGraphicsBackend();
                        InvalidateWindowRect(true);
                    }

                    const UINT nextDelayMs = GetNextFrameDelayMs();
                    if (nextDelayMs > 0) {
                        if (!animTimerRunning || currentTimerIntervalMs != nextDelayMs) {
                            SetTimer(hWnd, 1, nextDelayMs, nullptr);
                            animTimerRunning       = true;
                            currentTimerIntervalMs = nextDelayMs;
                        }
                    } else if (animTimerRunning) {
                        KillTimer(hWnd, 1);
                        animTimerRunning       = false;
                        currentTimerIntervalMs = 0;
                        lastFrameTimeMs        = 0;
                    }
                }

                EndPaint(hWnd, &ps);
                return 0;
            }

            case WM_DESTROY:
                if (animTimerRunning) {
                    KillTimer(hWnd, 1);
                    animTimerRunning       = false;
                    currentTimerIntervalMs = 0;
                }
                PostQuitMessage(0);
                return 0;
        }
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }
};

} // namespace KiraThorneUI

namespace KTUI = KiraThorneUI;