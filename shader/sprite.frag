#version 450
#extension GL_EXT_nonuniform_qualifier : require
#extension GL_GOOGLE_include_directive : require

#include "struct.glsl"

layout(set = 0, binding = 1) uniform sampler2D textures[MAX_TEXTURE_COUNT];

layout(location = 0) in vec2 inUV;
layout(location = 1) in vec4 inColor;
layout(location = 2) flat in uint inTextureIndex;

layout(location = 0) out vec4 outFragColor;

void main()
{
    outFragColor = texture(textures[nonuniformEXT(inTextureIndex)], inUV) * inColor;
}
