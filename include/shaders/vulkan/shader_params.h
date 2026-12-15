#pragma once
#include <array>
#include <cstdint>

namespace KiraThorneUI {

struct alignas(16) ShaderParams {
    std::array<float, 2> pixelSize          = {{ 1.0f / 1920.0f, 1.0f / 1080.0f }};
    int32_t              debugSkinMask      = 0;
    float                defogStrength      = 0.70f;

    float                colorVibrancy      = 1.12f;
    float                skinProtection     = 0.75f;
    int32_t              enableDeband       = 1;
    float                fCurve             = 1.00f;

    std::array<float, 3> f3Offsets          = {{ -0.025f, 0.050f, 0.0f }};
    float                fIntensity         = 0.50f;

    float                highlightReduction = 0.00f;
    int32_t              enableAA           = 1;
    float                aaStrength         = 0.75f;
    int32_t              enableSharp        = 1;

    float                sharpStrength      = 0.40f;
    float                sharpLimit         = 0.05f;
    int32_t              enableVignette     = 1;
    float                vignetteStrength   = 0.40f;

    float                vignetteRadius     = 0.63f;
    int32_t              enableCelShading   = 1;
    float                celOpacity         = 0.07f;
    float                celThreshold       = 0.17f;
};
static_assert(sizeof(ShaderParams) == 96, "Alinhamento std140 incorreto!");

} // namespace KiraThorneUI

namespace KTUI = KiraThorneUI;
