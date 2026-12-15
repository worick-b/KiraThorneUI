// ============================================================================
// Worick B. UIKit — include/ktui/ktui.hpp
// Strict Explicit-Macro Platform Dispatch Header (C++20)
// ============================================================================
#pragma once

#if defined(_MSVC_LANG)
    #if _MSVC_LANG < 202002L
        #error "KTUI: Requer C++20 ou superior (/std:c++20)."
    #endif
#elif __cplusplus < 202002L
    #error "KTUI: Requer C++20 ou superior (-std=c++20)."
#endif

#include "types.hpp"
#include "context_core.hpp"
#include "widgets.hpp"

#if (defined(KTUI_BACKEND_VULKAN) + defined(KTUI_BACKEND_ANDROID) + defined(KTUI_BACKEND_WINDOWS) + defined(KTUI_CORE_ONLY)) > 1
    #error "KTUI: Defina apenas UM modo por unidade de traducao (KTUI_BACKEND_VULKAN, KTUI_BACKEND_ANDROID, KTUI_BACKEND_WINDOWS ou KTUI_CORE_ONLY)."
#endif

#if defined(KTUI_BACKEND_VULKAN)
    #include "backend_vulkan_instanced.hpp"
    #if defined(_WIN32) && defined(KTUI_ENABLE_GDI_FONT_BUILDER)
        #include "font_gdi.h"
    #endif

#elif defined(KTUI_BACKEND_ANDROID)
    #include "backend_android_nvg.hpp"

#elif defined(KTUI_BACKEND_WINDOWS)
    #include "backend_windows_d2d.hpp"

#elif defined(KTUI_CORE_ONLY)
    // Expõe apenas ContextBase e WidgetMixin (útil para testes unitários headless)

#else
    #error "KTUI: Nenhum backend definido. Defina KTUI_BACKEND_WINDOWS, KTUI_BACKEND_VULKAN, KTUI_BACKEND_ANDROID ou KTUI_CORE_ONLY antes de incluir ktui.hpp."
#endif
