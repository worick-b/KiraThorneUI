#### *`~Sweet Dreams (Are Made of This)`*

| 🗡️ Who is Kira Thorne? — A UI Sexy Model. |
| :--- |
| Striking on the surface, ruthless under the hood. Pure, sharp **Modern C++20** for Android, and Vulkan. |

## ✨ Features

| Feature | What it does |
| :--- | :--- |
| **Header-Only** | *`~I've got to break free, I've fallen in love`* — drop `include` folder in, define one backend macro (`KTUI_BACKEND_*`), and compile with zero external dependencies. |
| **Android GLES3 + LRU Atlas** | Hardware-accelerated **NanoVG** backend with touch inertia, on-demand VSync, and a dynamic **2048×2048 LRU glyph atlas** for CJK/emojis. |
| **Frosted Glass & Backdrop** | Smoked-glass panels with specular rim-light borders over an animated ambient backdrop (cached at **15 FPS**, crisp **30+ FPS** UI). |
| **Responsive & Virtualized** | Cached word-wrap, adaptive `ButtonRow` / `SameLineWrap`, plus `ClipList` / `EndClipList` for zero-cost scrolling over huge lists. |
| **3D Gradients & Fluent API** | Vertical mesh gradients, chained modifiers, nestable RAII scopes (`Panel`, `Child`, `Modal`, `SideMenu`, `Disabled`, `ID`). |
| **Zero-Copy HUD Overlays** | Embeds directly into (DX11, Direct2D, Vulkan, Android OpenGL ES. |
| **Themes & Persistence** | One-line switching (`SilverFang`, `CyberPurple`, `VelvetRose`, `LightGlass`) with Windows Registry or cross-platform file persistence & DWM dark title-bar sync. |
| **[`Lucide`](https://github.com/lucide-icons/lucide) Icons** | PUA Unicode and zero-dependency GDI `R8` font atlas generation. |
| **It's** | `A personal project, don't expect a dev master blaster (12" Version)`. |

## 🖥️ Backends & Architecture

| Platform / Module | Header & Macro | Rendering / Role | Highlights |
| :--- | :--- | :--- | :--- |
| **Dispatcher & Core** | `ktui.hpp` + `types.hpp`<br>`context_core.hpp` + `widgets.hpp` | Platform Dispatch & Abstract `DrawCmd` Arena | Enforces C++20, single-arena string allocation per frame, FNV-1a IDs, and `KTUI_CORE_ONLY` headless mode. |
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

<details open>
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
- [x] Fluent API, cached word-wrap, responsive layouts, RAII scopes & 30+ core widgets
- [x] Zero-copy DXGI SwapChain & D2D HUD overlay mode
- [x] Android backend (OpenGL ES 3.0 + NanoVG) with 2048×2048 LRU glyph atlas & touch inertia
- [x] Vulkan instanced HUD overlay backend & GDI R8 atlas builder
- [x] Unified themes with Windows Registry & `key=value` file persistence + DWM title-bar sync
- [x] `Lucide Icons` TTF-to-C++20 header & searchable icon browser
- [ ] Screenshot gallery & theme showcase
- [ ] Direct `KTIcons` custom font collection binding in DirectWrite / Vulkan atlas
