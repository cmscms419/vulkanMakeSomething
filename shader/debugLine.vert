#version 450
#extension GL_GOOGLE_include_directive : require

#define USE_SCENE_DATA
#include "resource.glsl"

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inColor;

layout(location = 0) out vec3 outColor;

void main() {
    gl_Position = sceneData.projection * sceneData.view * vec4(inPos, 1.0);
    outColor = inColor;
}
