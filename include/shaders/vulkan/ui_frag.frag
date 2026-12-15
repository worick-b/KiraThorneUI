#version 450

struct UIInstance {
    vec2 pos; vec2 size; vec2 uvMin; vec2 uvMax;
    uint colTop; uint colBot; uint colBorder; float radius;
    uint mode; float borderW; float pad0; float pad1;
};

layout(std430, set = 0, binding = 0) readonly buffer InstanceBuffer { UIInstance instances[]; };
layout(set = 0, binding = 1) uniform sampler2D fontAtlas;

layout(location = 0) in vec2 inLocalPos;
layout(location = 1) in vec2 inUV;
layout(location = 2) flat in uint inIndex;

layout(location = 0) out vec4 outColor;

float sdRoundedBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + r;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r;
}

void main() {
    UIInstance inst = instances[inIndex];

    vec4 topCol = unpackUnorm4x8(inst.colTop);
    if (inst.mode == 1u) {
        outColor = vec4(topCol.rgb, topCol.a * texture(fontAtlas, inUV).r);
        return;
    }

    vec4 botCol = unpackUnorm4x8(inst.colBot);
    vec4 bdrCol = unpackUnorm4x8(inst.colBorder);

    float gradT = clamp(inLocalPos.y / max(inst.size.y, 1.0), 0.0, 1.0);
    vec4 fillCol = mix(topCol, botCol, gradT);

    vec2 halfSize = inst.size * 0.5;
    float dist = sdRoundedBox(inLocalPos - halfSize, halfSize, min(inst.radius, min(halfSize.x, halfSize.y)));
    float alpha = 1.0 - smoothstep(-0.75, 0.75, dist);

    vec4 col = vec4(fillCol.rgb, fillCol.a * alpha);
    if (bdrCol.a > 0.001 && inst.borderW > 0.0) {
        float bMask = alpha * smoothstep(-inst.borderW - 0.75, -inst.borderW + 0.75, dist);
        col = mix(col, bdrCol, bMask * bdrCol.a);
    }

    outColor = col;
}
