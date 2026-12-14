#ifndef ANIMATION_GLSL
#define ANIMATION_GLSL

void skinVertex(ivec4 boneIndices, vec4 boneWeights,
                inout vec3 position, inout vec3 normal, inout vec3 tangent, inout vec3 bitangent)
{
    bool hasAnimationEnabled = (boneData.animationData.x > 0.5);
    bool hasBone = boneIndices.x >= 0 || boneIndices.y >= 0 || boneIndices.z >= 0 || boneIndices.w >= 0;

    if (!hasAnimationEnabled || !hasBone) {
        return;
    }

    vec4 animatedPosition = vec4(0.0);
    vec3 animatedNormal = vec3(0.0);
    vec3 animatedTangent = vec3(0.0);
    vec3 animatedBitangent = vec3(0.0);

    for (int i = 0; i < 4; i++) {
        int boneIndex = boneIndices[i];
        float weight = boneWeights[i];

        if (boneIndex >= 0 && boneIndex < MAX_BONE_COUNT && weight > 0.0) {
            mat4 boneMatrix = boneData.boneMatrices[boneIndex];
            mat3 boneNormalMatrix = mat3(boneMatrix);

            animatedPosition += weight * (boneMatrix * vec4(position, 1.0));
            animatedNormal += weight * (boneNormalMatrix * normal);
            animatedTangent += weight * (boneNormalMatrix * tangent);
            animatedBitangent += weight * (boneNormalMatrix * bitangent);
        }
    }

    if (animatedPosition.w > 0.0) {
        position = animatedPosition.xyz;
        normal = normalize(animatedNormal);
        tangent = normalize(animatedTangent);
        bitangent = normalize(animatedBitangent);
    }
}

#endif
