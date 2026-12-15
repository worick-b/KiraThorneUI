#version 450
struct UIInstance {
    vec2 pos; vec2 size; vec2 uvMin; vec2 uvMax;
    uint colTop; uint colBot; uint colBorder; float radius;
    uint mode; float borderW; float pad0; float pad1;
};
layout(std430, set = 0, binding = 0) readonly buffer InstanceBuffer { UIInstance instances[]; };
layout(push_constant) uniform PushConstants { vec2 screenSize; } pc;
layout(location = 0) out vec2 outLocalPos;
layout(location = 1) out vec2 outUV;
layout(location = 2) flat out uint outIndex;
void main() {
    uint idx = gl_InstanceIndex;
    UIInstance inst = instances[idx];
    vec2 corner = vec2((gl_VertexIndex == 1 || gl_VertexIndex == 4 || gl_VertexIndex == 5) ? 1.0 : 0.0,
                       (gl_VertexIndex == 2 || gl_VertexIndex == 3 || gl_VertexIndex == 5) ? 1.0 : 0.0);
    vec2 ndc = ((inst.pos + corner * inst.size) / pc.screenSize) * 2.0 - 1.0;
    gl_Position = vec4(ndc, 0.0, 1.0);
    outLocalPos = corner * inst.size;
    outUV = mix(inst.uvMin, inst.uvMax, corner);
    outIndex = idx;
}
