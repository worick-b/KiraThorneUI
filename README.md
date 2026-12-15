#### *`~Sweet Dreams (Are Made of This)`*

| 🗡️ Who is Kira Thorne? — A UI Sexy Model. |
| :--- |
| Striking on the surface, ruthless under the hood. Pure, sharp **Modern C++20** for Windows, Android, and Vulkan. |

## ✨ Features

| Feature | What it does |
| :--- | :--- |
| **Header-Only C++20** | *`~I've got to break free, I've fallen in love`* — drop `include` folder in, define one backend macro (`KTUI_BACKEND_*`), and compile with zero external dependencies. |
| **Hybrid Windows Backend** | Dynamically loads **Direct2D + DirectWrite** at runtime with automatic **Win32 GDI** fallback for WinPE, Safe Mode, and legacy drivers (`SwitchBackend()`). |
| **Android GLES3 + LRU Atlas** | Hardware-accelerated **NanoVG** backend with touch inertia, on-demand VSync (`WantsVsync()`), and a dynamic **2048×2048 LRU glyph atlas** for CJK/emojis. |
| **Frosted Glass & Backdrop** | Smoked-glass panels with specular rim-light borders over an animated ambient backdrop (cached at **15 FPS**, crisp **30+ FPS** UI). |
| **Responsive & Virtualized** | Cached word-wrap (`WrapTextCached`), adaptive `ButtonRow` / `SameLineWrap`, plus `ClipList` / `EndClipList` for zero-cost scrolling over huge lists. |
| **3D Gradients & Fluent API** | Vertical mesh gradients, chained modifiers (`ctx.SameLine().Text(...)`), nestable RAII scopes (`Panel`, `Child`, `Modal`, `SideMenu`, `Disabled`, `ID`). |
| **Zero-Copy HUD Overlays** | Embeds directly into `IDXGISwapChain1` (DX11, Direct2D, Vulkan 64-byte instanced pipelines, or Android OpenGL ES video frames. |
| **Themes & Persistence** | One-line switching (`SilverFang`, `CyberPurple`, `VelvetRose`, `LightGlass`) with Windows Registry or cross-platform `key=value` file persistence & DWM dark title-bar sync. |
| **Embedded Lucide Icons** | [`Lucide Icons`](https://github.com/lucide-icons/lucide) font into `Icons.h`, PUA Unicode and zero-dependency GDI `R8` font atlas generation. |
| **Disclaimer** | `A personal project, don't expect a dev master blaster (12" Version)`. |

## 🖥️ Backends & Architecture

| Platform / Module | Header & Macro | Rendering / Role | Highlights |
| :--- | :--- | :--- | :--- |
| **Dispatcher & Core** | `ktui.hpp` + `types.hpp`<br>`context_core.hpp` + `widgets.hpp` | Platform Dispatch & Abstract `DrawCmd` Arena | Enforces C++20, single-arena string allocation per frame, FNV-1a IDs, and `KTUI_CORE_ONLY` headless mode. |
| **Windows** | `backend_windows_d2d.hpp`<br>*(Define `KTUI_BACKEND_WINDOWS`)* | Direct2D + DirectWrite *(Win32 GDI Fallback)* | Runtime `LoadLibraryW` loading, cached text/backdrop, file drag-and-drop, Registry settings, and `IDXGISwapChain1` hooks. |
| **Android** | `backend_android_nvg.hpp`<br>*(Define `KTUI_BACKEND_ANDROID`)* | OpenGL ES 3.0 + NanoVG | Touch metrics (`ApplyTouchMetrics`), inertial scrolling, safe-area insets, memory icon fonts, and 2048×2048 LRU glyph atlas. |
| **Vulkan** | `backend_vulkan_instanced.hpp`<br>*(Define `KTUI_BACKEND_VULKAN`)* | 64-byte Instanced Quads (`UIInstance`) | Zero-overhead overlay draw-list grouped into `ScissorBatch` ranges + optional `font_gdi.hpp` (`KTUI_ENABLE_GDI_FONT_BUILDER`). |

## 🧩 Widgets

| Category | Included |
| :--- | :--- |
| **Layout & Containers** | `Panel` *(RAII, nestable)*, `Child` *(scroll)*, `Modal` *(RAII)*, `SideMenu` *(RAII slide drawer)*, `Disabled` *(RAII)*, `ID` / `PushID`, `Columns`, `NextColumn`, `ClipList` / `EndClipList`, `SameLine`, `SameLineRight`, `SameLineWrap`, `Separator`, `SeparatorText` |
| **Inputs & Controls** | `Button`, `ButtonRow`, `ToggleButton`, `IconButton` *(Windows/Android)*, `ThemeSwitcherButton`, `Checkbox`, `ToggleSwitch`, `SliderFloat`, `SliderInt`, `InputText`, `InputTextMultiline`, `InputTextReadOnly`, `Combo` |
| **Navigation** | `TabBar`, `SegmentedControl`, `SelectableRow`, `CollapsingHeader` |
| **Display & Feedback** | `Text`, `TextColored`, `TextTitle`, `TextSmall`, `TextWrapped`, `Badge`, `KeyValue`, `ProgressBar`, `Spinner`, `Toast`, `Tooltip` / `SetTooltip` |

## 🚀 Quick Start

<details open>
<summary><b>Windows — Single-Command MinGW Build (D2D + GDI Fallback)</b></summary>

```cpp
#define KTUI_BACKEND_WINDOWS
#include "ktui.hpp"

int main() {
    KTUI::Context ui;
    ui.EnableThemePersistence(L"KiraThorneUI_Demo");
    if (!ui.Create("KiraThorneUI App", 640, 560)) return 1;

    ui.Run([](KTUI::Context& ctx) {
        if (auto p = ctx.Panel("Hello KiraThorneUI")) {
            ctx.TextWrapped("Runs on Direct2D + DirectWrite automatically, with seamless GDI fallback!");
            if (ctx.Button("Switch Theme")) {
                ctx.CycleTheme();
                ctx.Toast("Theme switched!");
            }
        }
    });
    return 0;
}
```

```bash
g++ -Os -std=c++20 -Iinclude KiraThorneUI_Demo.cpp -o KiraThorneUI_Demo.exe -lgdi32 -lmsimg32 -ldwmapi -lshell32 -ladvapi32 -lcomctl32 -mwindows -static -s
```
</details>

<details>
<summary><b>Android — OpenGL ES 3.0 + NanoVG</b></summary>

```cpp
#define KTUI_BACKEND_ANDROID
#include "ktui.hpp"
#include "icons.h"

// Initialization:
KTUI::Context ui;
ui.InitGLES3(vg, 2.5f);
ui.LoadIconFontFromMemory(KTUI::kIconFontTTF);

// Render loop:
ui.BeginHUDFrame(width, height);
if (auto p = ui.Panel("Android HUD")) {
    ui.Button(KTUI::JoinStr(KTIcons::Activity, " Activity"));
    ui.Text(KTIcons::CirclePower);
}
ui.EndHUDFrame();
```
</details>

<details>
<summary><b>Vulkan — Instanced HUD Overlay</b></summary>

```cpp
#define KTUI_BACKEND_VULKAN
#define KTUI_ENABLE_GDI_FONT_BUILDER
#include "ktui.hpp"

KTUI::Context ui;
int atlasW = 0, atlasH = 0;
auto r8Pixels = KTUI::FontAtlasBuilderGDI::BuildR8(ui, atlasW, atlasH);

ui.BeginHUDFrame(width, height);
if (auto p = ui.Panel("Vulkan Overlay")) {
    ui.Text("64-byte instanced quads + ScissorBatch");
}
const auto& instances = ui.EndHUDFrame();
const auto& batches   = ui.GetScissorBatches();
```
</details>

## 🗺️ Roadmap
- [x] Header-only C++20 modular split (`types`, `context_core`, `widgets`, and strict `KTUI_BACKEND_*` dispatch)
- [x] Windows Hybrid Direct2D + DirectWrite backend with Win32 GDI fallback & 15 FPS cached backdrop
- [x] Fluent API, cached word-wrap, responsive layouts, RAII scopes & 30+ core widgets
- [x] Zero-copy DXGI SwapChain & D2D HUD overlay mode
- [x] Android backend (OpenGL ES 3.0 + NanoVG) with 2048×2048 LRU glyph atlas & touch inertia
- [x] Vulkan instanced HUD overlay backend (`backend_vulkan_instanced.hpp`) & GDI R8 atlas builder
- [x] Unified themes with Windows Registry & `key=value` file persistence + DWM title-bar sync
- [x] `Lucide Icons` TTF-to-C++20 header & searchable icon browser
- [ ] Screenshot gallery & theme showcase
- [ ] Direct `KTIcons` custom font collection binding in DirectWrite / Vulkan atlas
