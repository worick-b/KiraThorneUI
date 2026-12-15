cmake_minimum_required(VERSION 3.22.1)
project(LucideIconBrowser LANGUAGES C CXX)

set(KTUI_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")

if(ANDROID)
    add_library(
        LucideIconBrowser
        SHARED
        android/app/src/main/cpp/main_android.cpp
        "${KTUI_ROOT}/third_party/nanovg/nanovg.c"
    )

    target_include_directories(
        LucideIconBrowser
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/android/app/src/main/cpp"
            "${KTUI_ROOT}/include"
            "${KTUI_ROOT}/third_party/nanovg"
            "${KTUI_ROOT}/tools/icon_browser/shared"
    )

    target_compile_options(
        LucideIconBrowser
        PRIVATE
            $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra -Wno-unused-function -Wno-attributes -Wno-cast-function-type -Wno-ignored-qualifiers>
            $<$<CONFIG:Release>:-Os -flto=thin -ffunction-sections -fdata-sections -fno-math-errno -fno-trapping-math>
    )

    target_link_options(
        LucideIconBrowser
        PRIVATE
            -Wl,-z,max-page-size=16384
            $<$<CONFIG:Release>:-flto=thin -Wl,--gc-sections -Wl,--strip-all>
    )

    find_library(log-lib log REQUIRED)
    find_library(android-lib android REQUIRED)
    find_library(gles3-lib GLESv3 REQUIRED)
    find_library(egl-lib EGL REQUIRED)

    target_link_libraries(
        LucideIconBrowser
        PRIVATE
            ${log-lib}
            ${android-lib}
            ${gles3-lib}
            ${egl-lib}
    )

elseif(WIN32)
    add_executable(
        LucideIconBrowser
        WIN32
        windows/main_windows.cpp
    )

    target_compile_definitions(
        LucideIconBrowser
        PRIVATE
            UNICODE
            _UNICODE
            KTUI_BACKEND_WINDOWS
    )

    target_include_directories(
        LucideIconBrowser
        PRIVATE
            "${KTUI_ROOT}/include"
            "${KTUI_ROOT}/tools/icon_browser/shared"
    )

    if(MINGW)
        target_compile_options(
            LucideIconBrowser
            PRIVATE
                -Wall -Wextra -Wno-unused-function -Wno-attributes -Wno-cast-function-type -Wno-ignored-qualifiers
                $<$<CONFIG:Release>:-Os -fno-exceptions -fno-math-errno -fno-trapping-math -fno-rtti -ffunction-sections -fdata-sections>
        )
        target_link_options(
            LucideIconBrowser
            PRIVATE
                -static-libgcc
                -static-libstdc++
                -mwindows
                -Wl,-Bstatic -lstdc++ -lpthread -Wl,-Bdynamic
                $<$<CONFIG:Release>:-Wl,--gc-sections -Wl,--strip-all>
        )
    endif()

    target_link_libraries(
        LucideIconBrowser
        PRIVATE
            gdi32
            msimg32
            dwmapi
            shell32
            advapi32
            comctl32
    )
endif()

set_target_properties(
    ${PROJECT_NAME}
    PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        C_VISIBILITY_PRESET hidden
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
)
