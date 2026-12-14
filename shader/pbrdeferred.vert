#version 450
#extension GL_GOOGLE_include_directive : require

#define USE_VERTEX_INPUT
#define USE_SCENE_DATA
#define USE_RENDER_OPTIONS
#define USE_BONE_DATA
#define USE_DRAW_CONSTANTS
#include "resource.glsl"
#include "animation.glsl"

layout(location = 0) out vec3 fragPos;
layout(location = 1) out vec3 fragNormal;
layout(location = 2) out vec2 fragTexCoord;
layout(location = 3) out vec3 fragTangent;
layout(location = 4) out vec3 fragBitangent;
layout(location = 5) out vec3 fragCameraPos;
layout(location = 6) out vec4 fragPosLightSpace;

void main() {
    vec3 position = inPosition;
    vec3 normal = inNormal;
    vec3 tangent = inTangent;
    vec3 bitangent = inBitangent;

    skinVertex(inBoneIndices, inBoneWeights, position, normal, tangent, bitangent);

    // Transform vertex position to world space
    vec4 worldPos = pushConstants.model * vec4(position, 1.0);
    fragPos = worldPos.xyz;
    
    // Transform to light space for shadow mapping
    fragPosLightSpace = SHADOW_SCALE_BIAS * sceneData.lightSpaceMatrix * worldPos;
    
    // Transform normal, tangent, and bitangent to world space
    mat3 normalMatrix = transpose(inverse(mat3(pushConstants.model)));
    fragNormal = normalMatrix * normal;
    fragTangent = normalMatrix * tangent;
    fragBitangent = normalMatrix * bitangent;
    
    // Pass through texture coordinates and camera position
    fragTexCoord = inTexCoord;
    fragCameraPos = sceneData.cameraPos;
    
    // Transform vertex to clip space
    gl_Position = sceneData.projection * sceneData.view * worldPos;
}