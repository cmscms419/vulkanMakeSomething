#ifndef RESOURCE_GLSL
#define RESOURCE_GLSL

#include "struct.glsl"

#ifdef USE_VERTEX_INPUT
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inTexCoord;
layout(location = 3) in vec3 inTangent;
layout(location = 4) in vec3 inBitangent;
layout(location = 5) in vec4 inBoneWeights;
layout(location = 6) in ivec4 inBoneIndices;
#endif

#ifdef USE_SCENE_DATA
layout(set = 0, binding = 0) uniform SceneDataUBO {
    mat4 projection;
    mat4 view;
    vec3 cameraPos;
    float padding1;
    vec3 directionalLightDir;
    float padding2;
    vec3 directionalLightColor;
    float padding3;
    mat4 lightSpaceMatrix;
} sceneData;
#endif

#ifdef USE_RENDER_OPTIONS
layout(set = 0, binding = 1) uniform OptionsUBO {
    int textureOn;
    int shadowOn;
    int discardOn;
    int animationOn;
    float specularWeight;
    float diffuseWeight;
    float emissiveWeight;
    float shadowOffset;
} options;
#endif

#ifdef USE_BONE_DATA
layout(set = 0, binding = 2) uniform BoneDataUBO {
    mat4 boneMatrices[MAX_BONE_COUNT];
    vec4 animationData;
} boneData;
#endif

#ifdef USE_MATERIAL
#ifndef MATERIAL_SET
#define MATERIAL_SET 1
#endif
layout(set = MATERIAL_SET, binding = 0) restrict readonly buffer MaterialBuffer {
    MaterialUBO materials[];
} materialBuffer;

layout(set = MATERIAL_SET, binding = 1) uniform sampler2D materialTextures[MAX_TEXTURE_COUNT];
#endif

#ifdef USE_DRAW_CONSTANTS
layout(push_constant) uniform PushConstants {
    mat4 model;
    float coeffs[15];
    uint materialIndex;
} pushConstants;
#endif

#ifdef USE_CLOTH_DRAW_CONSTANTS
layout(push_constant) uniform ClothDrawConstants {
    uint gridX;
    uint gridY;
    uint materialIndex;
} drawConstants;
#endif

#ifdef USE_CLOTH_SIMULATION
layout(set = 0, binding = 0) uniform simulationParams {
    vec3 gravity;
    float h;
};

layout(std430, set = 0, binding = 1) buffer clothVertexBuffer {
    clothVertex vertices[];
};

layout(std430, set = 0, binding = 2) readonly buffer springBuffer {
    spring springs[];
};

layout(std430, set = 0, binding = 3) readonly buffer clothVertexAdjacencyBuffer {
    clothVertexAdjacency adjacency[];
};

layout(std430, set = 0, binding = 4) readonly buffer clothVertexAdjacencySpringBuffer {
    uint adjacencySprings[];
};

layout(std430, set = 0, binding = 5) readonly buffer ClothGroupBuffer {
    uint groupVertices[];
};

layout(std430, set = 0, binding = 6) buffer ClothGrabBuffer {
    uint grabDepthBits;
};
#endif

#ifdef USE_GBUFFER_OUTPUT
layout(location = 0) out vec4 gAlbedo;
layout(location = 1) out vec4 gNormal;
layout(location = 2) out vec4 gPosition;
layout(location = 3) out vec4 gMaterial;
#endif

#endif
