## ✨ Features

| Feature | What it does |
| :--- | :--- |
| **Single-Header** | *`~I've got to break free, I've fallen in love`* — drop the header in and compile with zero external dependencies. |
| **Hybrid Windows Backend** | Dynamically loads **Direct2D + DirectWrite** at runtime with automatic **Win32 GDI** fallback for WinPE, Safe Mode, and legacy drivers (`SwitchBackend()`). |
| **Frosted Glass & Backdrop** | Smoked-glass panels with specular rim-light borders over an animated ambient backdrop (cached at **15 FPS**, crisp **30+ FPS** UI). |
| **Responsive Layouts** | Cached word-wrap (`WrapTextCached`) across text/inputs plus `ButtonRow` and `SameLineWrap` for adaptive portrait/landscape UIs. |
| **3D Gradients & Fluent API** | Vertical lighting gradients, chained modifiers (`ui.SameLine().Text(...)`), nestable RAII panels, and `ctx.ID(...)` scoping. |
| **Zero-Copy HUD Overlays** | Embeds directly into `IDXGISwapChain1` (DX11/ReShade), Direct2D, Vulkan instanced pipelines, or Android OpenGL ES video frames. |
| **Themes & Persistence** | One-line switching (`SilverFang`, `CyberPurple`, `VelvetRose`, `LightGlass`) with optional Registry saving and DWM title-bar sync. |
| **Embedded Icons & Font Atlas** | [`Lucide Icons`](https://github.com/lucide-icons/lucide) (See `Lucide Icon Browser` for easy search icons).<br>Zero-dependency GDI R8 font atlas generation. |
| **Disclaimer** | `A personal project, don't expect a dev master blaster (12" Version)`. |

## 🖥️ Backends

| Platform | Header | Rendering | Highlights |
| :--- | :--- | :--- | :--- |
| **Windows** | `KiraThorneUI.h` | Direct2D + DirectWrite *(GDI Fallback)* | Runtime `LoadLibraryW` loading with cached text/backdrop — zero extra linker flags, runs anywhere. |
| **Android** | `KiraThorneUI_Android.h` | OpenGL ES 3.0 + NanoVG | No Material Design or XML bloat, ~30 FPS throttled redraws, and memory icon fonts (`KiraThorneUI_Icons.h`). |
| **Vulkan** | `KiraThorneUI_VK.h` | 64-byte Instanced Quads | Zero-overhead overlay draw-list (`UIInstance`) with GDI bitmap font atlas (`KiraThorneUI_FontGDI.h`). |

## 🧩 Widgets

| Category | Included |
| :--- | :--- |
| **Layout** | `Panel` *(RAII, nestable)*, `Child` *(scroll)*, `Modal` *(RAII)*, `ID` / `PushID`, `Columns`, `SameLine`, `SameLineRight`, `SameLineWrap`, `Separator`, `SeparatorText` |
| **Inputs** | `Button`, `ButtonRow`, `ToggleButton`, `IconButton`, `ThemeSwitcherButton`, `Checkbox`, `ToggleSwitch`, `SliderFloat`, `SliderInt`, `InputText`, `InputTextMultiline`, `InputTextReadOnly`, `Combo` |
| **Navigation** | `TabBar`, `SegmentedControl`, `SelectableRow` |
| **Display** | `Text`, `TextColored`, `TextWrapped`, `Badge`, `KeyValue`, `ProgressBar`, `Spinner`, `Toast`, `Tooltip` |

## 🚀 Quick Start

<details open>
<summary><b>Windows — Single-Command MinGW Build (D2D + GDI Fallback)</b></summary>

```cpp
#include "KiraThorneUI.h"

int main() {
    KTUI::Context ui;
    ui.ApplyTheme(KTUI::Theme::SilverFang);
    if (!ui.Create("KiraThorneUI App", 640, 560)) return 1;

    ui.Run([](KTUI::Context& ctx) {
        if (auto p = ctx.Panel("Hello KiraThorneUI")) {
            ctx.TextWrapped("Runs on Direct2D + DirectWrite automatically, with seamless GDI fallback!");
            if (ctx.Button("Switch Theme")) ctx.CycleTheme();
        }
    });
    return 0;
}
```

```bash
g++ -Os -std=c++17 -Iinclude KiraThorneUI_Demo.cpp -o KiraThorneUI_Demo.exe -lgdi32 -lmsimg32 -ldwmapi -lshell32 -ladvapi32 -lcomctl32 -mwindows -static -s
```
</details>

<details>
<summary><b>Android — OpenGL ES 3.0 + NanoVG</b></summary>

```cpp
#include "KiraThorneUI_Android.h"
#include "KiraThorneUI_Icons.h" // Optional

ctx.IconButton(KTUI_Icons::Activity, "Activity");
ctx.Text(KTUI_Icons::CirclePower);
```
</details>

<details>
<summary><b>Vulkan — Instanced HUD Overlay</b></summary>

```cpp
#include "KiraThorneUI_VK.h"
#include "KiraThorneUI_FontGDI.h" // Optional

KTUI::Context ui;
int atlasW = 0, atlasH = 0;
auto r8Pixels = KTUI::FontAtlasBuilderGDI::BuildR8(ui, atlasW, atlasH);
```
</details>

## 🗺️ Roadmap
- [x] Windows Hybrid Direct2D + DirectWrite backend with Win32 GDI fallback & 15 FPS cached backdrop
- [x] Fluent API, cached word-wrap, responsive layouts, RAII scopes & 25+ core widgets
- [x] Zero-copy DXGI SwapChain & D2D HUD overlay mode
- [x] Android backend (OpenGL ES 3.0 + NanoVG)
- [x] Vulkan instanced HUD overlay backend (`KiraThorneUI_VK.h`)
- [x] Unified themes with Windows Registry persistence & DWM title-bar sync
- [ ] Screenshot gallery & theme showcase
- [ ] Cross-platform `Lucide Icons` (`KiraThorneUI_Icons.h`) support across Windows & Vulkan backends
