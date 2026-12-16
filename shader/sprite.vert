#version 450

struct Sprite {
    vec2 pos;
    vec2 size;
    vec4 color;
    vec2 uvMin;
    vec2 uvMax;
    uint textureIndex;
    uint pad0;
    uint pad1;
    uint pad2;
};

layout(std430, set = 0, binding = 0) readonly buffer SpriteBuffer {
    Sprite sprites[];
} spriteBuffer;

layout(push_constant) uniform SpritePush {
    vec2 scale;
    vec2 translate;
} push;

layout(location = 0) out vec2 outUV;
layout(location = 1) out vec4 outColor;
layout(location = 2) flat out uint outTextureIndex;

const vec2 corners[6] = vec2[](
    vec2(0.0, 0.0), vec2(1.0, 0.0), vec2(1.0, 1.0),
    vec2(0.0, 0.0), vec2(1.0, 1.0), vec2(0.0, 1.0));

void main()
{
    Sprite s = spriteBuffer.sprites[gl_InstanceIndex];
    vec2 c = corners[gl_VertexIndex];
    gl_Position = vec4((s.pos + c * s.size) * push.scale + push.translate, 0.0, 1.0);
    outUV = mix(s.uvMin, s.uvMax, c);
    outColor = s.color;
    outTextureIndex = s.textureIndex;
}
