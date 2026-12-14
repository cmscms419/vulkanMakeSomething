#version 450
#extension GL_EXT_nonuniform_qualifier : require
#extension GL_GOOGLE_include_directive : require

#define USE_DRAW_CONSTANTS
#define USE_MATERIAL
#define USE_GBUFFER_OUTPUT
#include "resource.glsl"
#include "pbr.glsl"

layout(location = 0) in vec3 fragPos;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec2 fragTexCoord;
layout(location = 3) in vec3 fragTangent;
layout(location = 4) in vec3 fragBitangent;

void main() {

    MaterialUBO material = materialBuffer.materials[pushConstants.materialIndex];

    vec4 baseColorRGBA = material.baseColorTextureIndex > DUMMY_TEXTURE_INDEX
        ? texture(materialTextures[nonuniformEXT(material.baseColorTextureIndex)], fragTexCoord)
        : vec4(1.0);

    if(material.opacityTextureIndex > DUMMY_TEXTURE_INDEX)
    {
        float opacity = texture(materialTextures[nonuniformEXT(material.opacityTextureIndex)], fragTexCoord).r;
        if(opacity < OPACITY_DISCARD_THRESHOLD)
            discard;
    }

    vec3 baseColor = material.baseColorFactor.rgb * baseColorRGBA.rgb;
    float metallic = material.metallicFactor;
    float roughness = material.roughnessFactor;

    if(material.metallicRoughnessTextureIndex > DUMMY_TEXTURE_INDEX){
        vec3 metallicRoughness = texture(materialTextures[nonuniformEXT(material.metallicRoughnessTextureIndex)], fragTexCoord).rgb;
        metallic *= metallicRoughness.b; // Blue channel
        roughness *= metallicRoughness.g; // Green channel
    }

    // GUI 디버그 오프셋. coeffs[4]/[5] 기본값 0 = 저작된 머티리얼 값 그대로.
    // (pbrdeferred.frag / pbrForward.frag 와 동일한 규약)
    metallic += pushConstants.coeffs[4];
    roughness += pushConstants.coeffs[5];

    float ao = 1.0;
    if(material.occlusionTextureIndex > DUMMY_TEXTURE_INDEX){
        ao = texture(materialTextures[nonuniformEXT(material.occlusionTextureIndex)], fragTexCoord).r;
    }

    vec3 emissive = material.emissiveFactor.xyz;
    if(material.emissiveTextureIndex > DUMMY_TEXTURE_INDEX){
        emissive *= texture(materialTextures[nonuniformEXT(material.emissiveTextureIndex)], fragTexCoord).rgb;
    }

    // Calculate world-space normal with normal mapping
    vec3 N = normalize(fragNormal);
    if(material.normalTextureIndex > DUMMY_TEXTURE_INDEX) {
        vec3 T = normalize(fragTangent);
        vec3 B = normalize(fragBitangent);
        mat3 TBN = mat3(T, B, N);
        
        vec3 tangentNormal = texture(materialTextures[nonuniformEXT(material.normalTextureIndex)], fragTexCoord).xyz * 2.0 - 1.0;
        if (length(tangentNormal) > 0.5)
            N = normalize(TBN * tangentNormal);
    }

    // Output to G-Buffer
    // Clamp material properties
    roughness = clamp(roughness, MIN_ROUGHNESS, 1.0);
    metallic = clamp(metallic, 0.0, 1.0);

    gAlbedo = vec4(baseColor, metallic);
    gNormal = vec4(EncodeNormal(N), roughness);
    gPosition = vec4(fragPos, packShadingModel(SHADING_MODEL_STANDARD, 0.0, 0.0));
    gMaterial = vec4(emissive, ao);
}
