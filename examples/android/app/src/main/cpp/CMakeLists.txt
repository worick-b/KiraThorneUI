cmake_minimum_required(VERSION 3.22.1)
project(kirathorneui_demo LANGUAGES C CXX)

set(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../..")

add_library(
    kirathorneui_demo
    SHARED
    main.cpp
    "${REPO_ROOT}/third_party/nanovg/nanovg.c"
)

target_compile_features(kirathorneui_demo PRIVATE cxx_std_20)
set_target_properties(
    kirathorneui_demo
    PROPERTIES
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        C_VISIBILITY_PRESET hidden
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
)

target_compile_definitions(
    kirathorneui_demo
    PRIVATE
        KTUI_BACKEND_ANDROID
)

target_include_directories(
    kirathorneui_demo
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${REPO_ROOT}/include"
        "${REPO_ROOT}/third_party/nanovg"
)

target_compile_options(
    kirathorneui_demo
    PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra -Wno-unused-function -Wno-attributes -Wno-cast-function-type -Wno-ignored-qualifiers>
        $<$<CONFIG:Release>:-Os -flto=thin -ffunction-sections -fdata-sections -fno-math-errno -fno-trapping-math>
)

target_link_options(
    kirathorneui_demo
    PRIVATE
        -Wl,-z,max-page-size=16384
        $<$<CONFIG:Release>:-flto=thin -Wl,--gc-sections -Wl,--strip-all>
)

find_library(log-lib log REQUIRED)
find_library(android-lib android REQUIRED)
find_library(gles3-lib GLESv3 REQUIRED)
find_library(egl-lib EGL REQUIRED)

target_link_libraries(
    kirathorneui_demo
    PRIVATE
        ${log-lib}
        ${android-lib}
        ${gles3-lib}
        ${egl-lib}
)
