#version 450
#extension GL_GOOGLE_include_directive : require

#define USE_VERTEX_INPUT
#define USE_SCENE_DATA
#define USE_DRAW_CONSTANTS
#include "resource.glsl"

layout(set = 0, binding = 1) readonly buffer InstanceBuffer {
    InstanceData instances[];
} instanceBuffer;

layout(location = 0) out vec3 fragPos;
layout(location = 1) out vec3 fragNormal;
layout(location = 2) out vec2 fragTexCoord;
layout(location = 3) out vec3 fragTangent;
layout(location = 4) out vec3 fragBitangent;

void main() {
    InstanceData inst = instanceBuffer.instances[gl_InstanceIndex];

    mat4 modelMatrix = pushConstants.model;

    modelMatrix[3][0] = inst.position.x;
    modelMatrix[3][1] = inst.position.y;
    modelMatrix[3][2] = inst.position.z;
    
    vec4 worldPos = modelMatrix * vec4(inPosition, 1.0);

    fragPos = worldPos.xyz;

    // pbrdeferred.vert와 동일한 노멀 변환(비균일 스케일 대비 역전치 행렬)
    mat3 normalMatrix = mat3(modelMatrix);

    fragNormal = normalMatrix * inNormal;
    fragTangent = normalMatrix * inTangent;
    fragBitangent = normalMatrix * inBitangent;
    fragTexCoord = inTexCoord;

    gl_Position = sceneData.projection * sceneData.view * worldPos;
}
