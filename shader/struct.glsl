#ifndef STRUCT_GLSL
#define STRUCT_GLSL

#define PI 3.14159265359

#define MAX_TEXTURE_COUNT 512
#define DUMMY_TEXTURE_INDEX 0
#define MAX_BONE_COUNT 256

#define MATERIAL_WORKFLOW_METALLIC_ROUGHNESS 0
#define MATERIAL_WORKFLOW_SPECULAR_GLOSSINESS 1

#define MATERIAL_ALPHA_MODE_OPAQUE 0
#define MATERIAL_ALPHA_MODE_MASK 1
#define MATERIAL_ALPHA_MODE_BLEND 2

#define SHADING_MODEL_STANDARD 0
#define SHADING_MODEL_CLOTH 1

#define GRAB_DEPTH_NONE 0xFFFFFFFFu

const float MIN_ROUGHNESS = 0.045;
const float DIELECTRIC_F0 = 0.04;
const float OPACITY_DISCARD_THRESHOLD = 0.08;

const mat4 SHADOW_SCALE_BIAS = mat4(
    0.5, 0.0, 0.0, 0.0,
    0.0, 0.5, 0.0, 0.0,
    0.0, 0.0, 1.0, 0.0,
    0.5, 0.5, 0.0, 1.0
);

struct MaterialUBO {
    vec4 emissiveFactor;
    vec4 baseColorFactor;
    float roughnessFactor;
    float transparencyFactor;
    float discardAlpha;
    float metallicFactor;
    int baseColorTextureIndex;
    int emissiveTextureIndex;
    int normalTextureIndex;
    int opacityTextureIndex;
    int metallicRoughnessTextureIndex;
    int occlusionTextureIndex;
    int workflow;
    int alphaMode;
    vec4 clothFactor;
};

struct InstanceData {
    vec4 position;
};

struct clothVertex {
    vec3 position;      float mass;
    vec3 prevPosition;  float pinned;
    vec3 nextPosition;  float grabWeight;
    vec3 velocity;      float padding2;
};

struct spring {
    uint vertexA;
    uint vertexB;
    float restLength;
    float stiffness;
};

struct clothVertexAdjacency {
    uint offset;
    uint count;
};

#endif
