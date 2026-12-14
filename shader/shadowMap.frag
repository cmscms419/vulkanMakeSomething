#version 450
#extension GL_EXT_nonuniform_qualifier : require
#extension GL_GOOGLE_include_directive : require

// Fragment shader for shadow map generation.
// 깊이는 고정 기능이 쓰므로 여기서는 알파 테스트만 한다.
// 판정 규칙은 pbrdeferred.frag 와 같아야 한다 — 다르면 보이는 모양과 그림자 모양이 어긋난다.
//   - opacity 텍스처(Bistro map_d): .r < OPACITY_DISCARD_THRESHOLD 이면 discard
//   - glTF alphaMode == MASK     : baseColorFactor.a * baseColor.a < discardAlpha(alphaCutoff) 이면 discard

#define USE_RENDER_OPTIONS
#define USE_DRAW_CONSTANTS
#define USE_MATERIAL
#include "resource.glsl"

layout(location = 0) in vec2 fragTexCoord;

void main()
{
    if (options.discardOn == 0)
        return;

    MaterialUBO Material = materialBuffer.materials[pushConstants.materialIndex];

    if (Material.opacityTextureIndex > DUMMY_TEXTURE_INDEX)
    {
        float Opacity = texture(materialTextures[nonuniformEXT(Material.opacityTextureIndex)], fragTexCoord).r;
        if (Opacity < OPACITY_DISCARD_THRESHOLD)
            discard;
    }

    if (Material.alphaMode == MATERIAL_ALPHA_MODE_MASK)
    {
        float Alpha = Material.baseColorFactor.a;
        if (Material.baseColorTextureIndex > DUMMY_TEXTURE_INDEX)
            Alpha *= texture(materialTextures[nonuniformEXT(Material.baseColorTextureIndex)], fragTexCoord).a;
        if (Alpha < Material.discardAlpha)
            discard;
    }
}
