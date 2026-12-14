#version 450
#extension GL_GOOGLE_include_directive : require

#define USE_VERTEX_INPUT
#define USE_SCENE_DATA
#define USE_RENDER_OPTIONS
#define USE_BONE_DATA
#define USE_DRAW_CONSTANTS
#include "resource.glsl"
#include "animation.glsl"

// 알파 마스크(나뭇잎 등) 판정용 UV
layout(location = 0) out vec2 fragTexCoord;

void main() {
    vec3 position = inPosition;
    vec3 normal = inNormal;
    vec3 tangent = inTangent;
    vec3 bitangent = inBitangent;

    skinVertex(inBoneIndices, inBoneWeights, position, normal, tangent, bitangent);

    // Transform vertex position from object space to world space
    vec4 worldPos = pushConstants.model * vec4(position, 1.0);
    
    // Transform world position to light space (light's view-projection)
    gl_Position = sceneData.lightSpaceMatrix * worldPos;
    fragTexCoord = inTexCoord;
}