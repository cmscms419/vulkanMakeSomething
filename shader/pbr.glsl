#ifndef PBR_GLSL
#define PBR_GLSL

#include "struct.glsl"

struct FDirectLighting
{
    vec3 Diffuse;
    vec3 Specular;
};

float Pow4(float X)
{
    float XX = X * X;
    return XX * XX;
}

vec3 Diffuse_Lambert(vec3 DiffuseColor)
{
    return DiffuseColor * (1.0 / PI);
}

float D_GGX(float a2, float NoH)
{
    float d = (NoH * a2 - NoH) * NoH + 1.0;
    return a2 / (PI * d * d);
}

float Vis_Schlick(float a2, float NoV, float NoL)
{
    float k = sqrt(a2) * 0.5;
    float Vis_SchlickV = NoV * (1.0 - k) + k;
    float Vis_SchlickL = NoL * (1.0 - k) + k;
    return 0.25 / (Vis_SchlickV * Vis_SchlickL);
}

vec3 F_Schlick(vec3 SpecularColor, float VoH)
{
    float Fc = exp2((-5.55473 * VoH - 6.98316) * VoH);
    return SpecularColor + (vec3(1.0) - SpecularColor) * Fc;
}

vec3 SpecularGGX(float Roughness, vec3 SpecularColor, float NoV, float NoL, float NoH, float VoH)
{
    float a2 = Pow4(Roughness);

    float VisA2 = Pow4((Roughness + 1.0) * 0.5);

    float D = D_GGX(a2, NoH);
    float Vis = Vis_Schlick(VisA2, NoV, NoL);
    vec3 F = F_Schlick(SpecularColor, VoH);

    return (D * Vis) * F;
}

FDirectLighting DefaultLitBxDF(vec3 DiffuseColor, vec3 SpecularColor, float Roughness, vec3 N, vec3 V, vec3 L)
{
    FDirectLighting Lighting;
    Lighting.Diffuse = vec3(0.0);
    Lighting.Specular = vec3(0.0);

    float NoL = clamp(dot(N, L), 0.0, 1.0);
    if (NoL <= 0.0)
    {
        return Lighting;
    }

    vec3 H = normalize(V + L);
    float NoV = clamp(abs(dot(N, V)) + 1e-5, 0.0, 1.0);
    float NoH = clamp(dot(N, H), 0.0, 1.0);
    float VoH = clamp(dot(V, H), 0.0, 1.0);

    Lighting.Diffuse = NoL * Diffuse_Lambert(DiffuseColor);
    Lighting.Specular = NoL * SpecularGGX(Roughness, SpecularColor, NoV, NoL, NoH, VoH);
    return Lighting;
}

vec3 ApproximateSpecularIBL(samplerCube PrefilteredMap, sampler2D BRDFLut,
                            vec3 SpecularColor, float Roughness, vec3 N, vec3 V)
{
    float NoV = clamp(dot(N, V), 0.0, 1.0);
    vec3 R = 2.0 * dot(V, N) * N - V;

    float MipLevel = Roughness * float(textureQueryLevels(PrefilteredMap) - 1);
    vec3 PrefilteredColor = textureLod(PrefilteredMap, R, MipLevel).rgb;
    vec2 EnvBRDF = texture(BRDFLut, vec2(NoV, Roughness)).rg;

    return PrefilteredColor * (SpecularColor * EnvBRDF.x + EnvBRDF.y);
}

float PerceivedBrightness(vec3 Color)
{
    return sqrt(0.299 * Color.r * Color.r + 0.587 * Color.g * Color.g + 0.114 * Color.b * Color.b);
}

float SolveMetallic(float Diffuse, float Specular, float OneMinusSpecularStrength)
{
    if (Specular < DIELECTRIC_F0)
        return 0.0;

    float a = DIELECTRIC_F0;
    float b = Diffuse * OneMinusSpecularStrength / (1.0 - DIELECTRIC_F0) + Specular - 2.0 * DIELECTRIC_F0;
    float c = DIELECTRIC_F0 - Specular;
    float D = max(b * b - 4.0 * a * c, 0.0);
    return clamp((-b + sqrt(D)) / (2.0 * a), 0.0, 1.0);
}

void ConvertSpecularGlossiness(vec3 Diffuse, vec3 Specular, out vec3 BaseColor, out float Metallic)
{
    float OneMinusSpecularStrength = 1.0 - max(max(Specular.r, Specular.g), Specular.b);
    Metallic = SolveMetallic(PerceivedBrightness(Diffuse), PerceivedBrightness(Specular), OneMinusSpecularStrength);

    vec3 BaseColorFromDiffuse = Diffuse * OneMinusSpecularStrength / (1.0 - DIELECTRIC_F0) / max(1.0 - Metallic, 1e-4);
    vec3 BaseColorFromSpecular = (Specular - DIELECTRIC_F0 * (1.0 - Metallic)) / max(Metallic, 1e-4);
    BaseColor = clamp(mix(BaseColorFromDiffuse, BaseColorFromSpecular, Metallic * Metallic), 0.0, 1.0);
}

vec3 EncodeNormal(vec3 N)
{
    return N * 0.5 + 0.5;
}

vec3 DecodeNormal(vec3 N)
{
    return N * 2.0 - 1.0;
}

float packShadingModel(int model, float parameter0, float parameter1)
{
    float quantized0 = floor(clamp(parameter0, 0.0, 1.0) * 255.0 + 0.5);
    float quantized1 = floor(clamp(parameter1, 0.0, 1.0) * 255.0 + 0.5);
    return float(model) + (quantized0 * 256.0 + quantized1) / 65536.0;
}

int unpackShadingModel(float packed)
{
    return int(floor(packed));
}

float unpackShadingParameter0(float packed)
{
    float bits = floor(fract(packed) * 65536.0 + 0.5);
    return floor(bits / 256.0) / 255.0;
}

float unpackShadingParameter1(float packed)
{
    float bits = floor(fract(packed) * 65536.0 + 0.5);
    return mod(bits, 256.0) / 255.0;
}

#endif
