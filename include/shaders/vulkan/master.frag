#version 450

layout(location = 0) in vec2 texcoord;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform sampler2D SamplerColor;

layout(std140, set = 0, binding = 1) uniform Params {
    vec2  PixelSize;            // 1.0 / width, 1.0 / height
    int   DEBUG_SKIN_MASK;
    float DEFOG_STRENGTH;

    float COLOR_VIBRANCY;
    float SKIN_PROTECTION;
    int   ENABLE_DEBAND;
    float fCurve;

    vec3  f3Offsets;
    float fIntensity;

    float HIGHLIGHT_REDUCTION;
    int   ENABLE_AA;
    float AA_STRENGTH;
    int   ENABLE_SHARP;

    float SHARP_STRENGTH;
    float SHARP_LIMIT;
    int   ENABLE_VIGNETTE;
    float VIGNETTE_STRENGTH;

    float VIGNETTE_RADIUS;
    int   ENABLE_CELSHADING;
    float CEL_OPACITY;
    float CEL_THRESHOLD;
} k;

float GetLumaOnly(vec3 rgb) {
    return dot(rgb, vec3(0.2126, 0.7152, 0.0722));
}

void main() {
    vec3 origCol = texture(SamplerColor, texcoord).rgb;
    vec3 col = origCol;

    float sharedLuma = GetLumaOnly(col);
    float pureWhiteMask = smoothstep(0.85, 0.98, sharedLuma);

    // PASSO 1: RESTAURACAO DE CORES & PROTECAO DE PELE COMPLETA
    vec3 filterTarget = vec3(0.04, 0.09, -0.02);
    vec3 cleanCol = clamp(col - (filterTarget * sharedLuma * u.DEFOG_STRENGTH), 0.0, 1.0);

    cleanCol = mix(cleanCol, origCol, pureWhiteMask);
    float cleanLuma = GetLumaOnly(cleanCol);

    // MODELO MATEMATICO DE DETECCAO MULTIETNICA UNIVERSAL
    float Cb = 0.5 - (0.168736 * origCol.r) - (0.331264 * origCol.g) + (0.5 * origCol.b);
    float Cr = 0.5 + (0.5 * origCol.r) - (0.418688 * origCol.g) - (0.081312 * origCol.b);

    float skinRegion = smoothstep(0.35, 0.40, Cb) * (1.0 - smoothstep(0.46, 0.51, Cb)) *
                       smoothstep(0.51, 0.55, Cr) * (1.0 - smoothstep(0.65, 0.70, Cr));

    float colorMax = max(origCol.r, max(origCol.g, origCol.b));
    float colorMin = min(origCol.r, min(origCol.g, origCol.b));
    float chromaVary = colorMax - colorMin;

    float excludeStructure = smoothstep(0.04, 0.45, chromaVary) * smoothstep(0.01, 0.92, sharedLuma);
    float rawSkin = clamp(skinRegion * excludeStructure, 0.0, 1.0);
    float skinMask = rawSkin * u.SKIN_PROTECTION;

    cleanCol = mix(cleanCol, origCol, skinMask * 0.85);
    cleanLuma = GetLumaOnly(cleanCol);

    float finalVibrancy = mix(u.COLOR_VIBRANCY, 1.0, skinMask);
    col = mix(vec3(cleanLuma), cleanCol, finalVibrancy);

    // FILTRO ADAPTATIVO CONTRA O BRILHO OPACO CINZA
    if (u.HIGHLIGHT_REDUCTION > 0.0) {
        float currentLuma = GetLumaOnly(col);
        float highlightMask = smoothstep(0.7, 0.9, currentLuma);
        col *= 1.0 - (highlightMask * u.HIGHLIGHT_REDUCTION * 0.35 * (1.0 - pureWhiteMask));
    }

    // PASSO 2: CURVA DE CONTRASTE EM LUMINANCIA
    if (u.fIntensity > 0.0) {
        float currentLuma = max(GetLumaOnly(col), 0.0001);
        float low;
        float high;

        if (u.fCurve > 1.0001) {
            float logLuma = log2(currentLuma);
            low = exp2(logLuma * u.fCurve) + u.f3Offsets.x;
            high = exp2(logLuma * (1.0 / u.fCurve)) + u.f3Offsets.y;
        } else {
            low = currentLuma + u.f3Offsets.x;
            high = currentLuma + u.f3Offsets.y;
        }

        float curvedLuma = clamp(mix(low, high, clamp(sharedLuma + u.f3Offsets.z, 0.0, 1.0)), 0.0, 1.0);
        float finalLuma = mix(currentLuma, curvedLuma, u.fIntensity);

        col *= (finalLuma / currentLuma);
        col = mix(col, max(col, origCol), pureWhiteMask * u.fIntensity);
    }

    if (u.ENABLE_VIGNETTE != 0 && u.VIGNETTE_STRENGTH > 0.0) {
        vec2 uvDist = texcoord - 0.5;
        float vignetteFactor = smoothstep(u.VIGNETTE_RADIUS * 0.5, u.VIGNETTE_RADIUS, dot(uvDist, uvDist));
        col *= 1.0 - (vignetteFactor * u.VIGNETTE_STRENGTH);
    }

    // PASSO 3: UNIFICACAO DE LEITURAS (FXAA + CAS + CEL-SHADING)
    bool doAA    = (u.ENABLE_AA != 0) && (u.AA_STRENGTH > 0.0);
    bool doSharp = (u.ENABLE_SHARP != 0) && (u.SHARP_STRENGTH > 0.0);
    bool doCel   = (u.ENABLE_CELSHADING != 0) && (u.CEL_OPACITY > 0.0);

    if (doAA || doSharp || doCel) {
        vec2 offset = u.PixelSize * 1.15;

        vec3 texTL     = textureLod(SamplerColor, texcoord - offset, 0.0).rgb;
        vec3 texTR     = textureLod(SamplerColor, texcoord + vec2( offset.x, -offset.y), 0.0).rgb;
        vec3 textureBL = textureLod(SamplerColor, texcoord + vec2(-offset.x,  offset.y), 0.0).rgb;
        vec3 texBR     = textureLod(SamplerColor, texcoord + offset, 0.0).rgb;

        float lumaTL = GetLumaOnly(texTL);
        float lumaTR = GetLumaOnly(texTR);
        float lumaBL = GetLumaOnly(textureBL);
        float lumaBR = GetLumaOnly(texBR);

        float maxLuma = max(sharedLuma, max(max(lumaTL, lumaTR), max(lumaBL, lumaBR)));
        float minLuma = min(sharedLuma, min(min(lumaTL, lumaTR), min(lumaBL, lumaBR)));
        float lumaDiff = maxLuma - minLuma;

        // 3.1 ANTI-ALIASING LEVE DIRECIONAL (FXAA COM TRAVA PARA TEXTOS/HUD)
        if (doAA) {
            float lumaThreshold = max(0.0312, maxLuma * 0.125);
            if (lumaDiff >= lumaThreshold) {
                vec2 dir;
                dir.x = -((lumaTL + lumaTR) - (lumaBL + lumaBR));
                dir.y =  ((lumaTL + lumaBL) - (lumaTR + lumaBR));

                float dirReduce = max((lumaTL + lumaTR + lumaBL + lumaBR) * 0.03125, 0.0078125);
                float rcpDirMin = 1.0 / (min(abs(dir.x), abs(dir.y)) + dirReduce);
                dir = clamp(dir * rcpDirMin, vec2(-4.0), vec2(4.0)) * u.PixelSize;

                vec3 aaSampleA = textureLod(SamplerColor, texcoord + dir * -0.1667, 0.0).rgb;
                vec3 aaSampleB = textureLod(SamplerColor, texcoord + dir *  0.1667, 0.0).rgb;
                vec3 aaResult  = (aaSampleA + aaSampleB) * 0.5;

                float textGuard = 1.0 - smoothstep(0.45, 0.75, lumaDiff);

                vec3 aaDelta = aaResult - origCol;
                col = mix(col, clamp(col + aaDelta, 0.0, 1.0), u.AA_STRENGTH * textGuard);
            }
        }

        // 3.2 NITIDEZ ADAPTATIVA ESTILO AMD CAS
        if (doSharp) {
            vec3 sharedBlur = (texTL + texTR + textureBL + texBR) * 0.25;

            float headroom = min(minLuma, 1.0 - maxLuma);
            float casWeight = sqrt(clamp(headroom / max(maxLuma, 0.0001), 0.0, 1.0));

            float edgeMask = smoothstep(u.SHARP_LIMIT, u.SHARP_LIMIT * 2.0, lumaDiff);
            vec3 sharpMask = col - sharedBlur;

            col += sharpMask * (u.SHARP_STRENGTH * casWeight * edgeMask);
        }

        // 3.3 SISTEMA CEL-SHADING DE ALTA PERFORMANCE
        if (doCel) {
            float edgeVal = (lumaTL + lumaTR + lumaBL + lumaBR) - (4.0 * sharedLuma);
            float edgeMask = smoothstep(u.CEL_THRESHOLD, u.CEL_THRESHOLD * 2.0, abs(edgeVal));

            col *= 1.0 - (edgeMask * u.CEL_OPACITY);
        }
    }

    if (u.DEBUG_SKIN_MASK != 0) {
        outColor = vec4(vec3(rawSkin), 1.0);
        return;
    }

    // PASSO 4: DITHERING / DEBAND DE CUSTO ZERO
    if (u.ENABLE_DEBAND != 0) {
        float dither = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
        col += (dither - 0.5) * (1.5 / 255.0);
    }

    outColor = vec4(clamp(col, 0.0, 1.0), 1.0);
}
