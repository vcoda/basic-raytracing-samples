// Burley, "Physically Based Shading at Disney" (2012, rev. 3, 2014).
// https://media.disneyanimation.com/uploads/production/publication_asset/48/asset/s2012_pbs_disney_brdf_notes_v3.pdf
#include "./ndf.h"
#include "geometric.h"
#include "diffuse.h"

vec3 disneyTint(vec3 albedo)
{
    float lum = dot(albedo, vec3(.3, .6, .1));
    float black = float(lum == 0);
    return (albedo + black) / (lum + black);
}

vec3 disneyF0(vec3 albedo, vec3 color, float metallic, float specular, float tint)
{
    vec3 dielectricF0 = .08 * specular * mix(vec3(1), color, tint);
    return mix(dielectricF0, albedo, metallic);
}

vec3 disneySheen(float FH, vec3 color, float sheen, float tint)
{
    return FH * sheen * mix(vec3(1), color, tint);
}

// Microfacet specular:
// fs = Fs*Ds*Vis, Vis = G/(4*(N.L)*(N.V))
vec3 disneyMicrofacetAnisotropic(vec3 L, vec3 V, vec3 H, vec3 X, vec3 Y,
    float NdL, float NdV, float NdH, float LdH,
    vec3 F0, float roughness, float anisotropic)
{
    float HdX = dot(H, X);
    float HdY = dot(H, Y);
    float LdX = dot(L, X);
    float LdY = dot(L, Y);
    float VdX = dot(V, X);
    float VdY = dot(V, Y);
    float aspect = sqrt(fma(-.9, anisotropic, 1));
    float m = roughness * roughness;
    float ax = max(m / aspect, .001);
    float ay = max(m * aspect, .001);
    float Ds = trowbridgeReitzAnisotropicNDF(NdH, HdX, HdY, ax, ay);
    float visS = smithAnisotropicGGXVisibility(NdL, LdX, LdY, ax, ay) *
                 smithAnisotropicGGXVisibility(NdV, VdX, VdY, ax, ay);
    vec3 Fs = fresnelSchlick(F0, LdH);
    return Fs * Ds * visS;
}

float disneyClearcoat(float NdL, float NdV, float NdH, float FH,
    float clearcoat, float clearcoatGloss)
{
    float Dc = berryNDF(NdH, mix(.1, .001, clearcoatGloss));
    float visC = smithGGXVisibility(NdL, .25) *
                 smithGGXVisibility(NdV, .25);
    float Fc = mix(.04, 1., FH);
    return .25 * clearcoat * Fc * Dc * visC;
}

// https://github.com/wdas/brdf/blob/main/src/brdfs/disney.brdf
// fr = (1-metallic)*(mix(fd,fss,subsurface)+fsh) + fs + fc
// Lo = Li*fr*(N.L)
// X, Y, N form an orthonormal frame.
vec3 disneyBRDF(vec3 N, vec3 L, vec3 V,
    vec3 X, vec3 Y, vec3 albedo, vec3 Li,
    float roughness, float metallic, float subsurface,
    float specular, float specularTint, float anisotropic,
    float sheen, float sheenTint, float clearcoat, float clearcoatGloss)
{
    float NdL = dot(N, L);
    float NdV = dot(N, V);
    if ((NdL <= 0) || (NdV <= 0))
        return vec3(0);
    vec3 H = normalize(L + V);
    float NdH = dot(N, H);
    float LdH = dot(L, H);
    vec3 tint = disneyTint(albedo);
    vec3 F0 = disneyF0(albedo, tint, metallic, specular, specularTint);
    vec3 fd = burleyDiffuse(NdL, NdV, LdH, albedo, roughness);
    vec3 fss = burleySubsurfaceDiffuse(NdL, NdV, LdH, albedo, roughness);
    float FH = fresnelSchlickWeight(LdH);
    vec3 fs = disneyMicrofacetAnisotropic(L, V, H, X, Y,
        NdL, NdV, NdH, LdH, F0, roughness, anisotropic);
    vec3 fsh = disneySheen(FH, tint, sheen, sheenTint);
    float fc = disneyClearcoat(NdL, NdV, NdH, FH, clearcoat, clearcoatGloss);
    vec3 fr = (mix(fd, fss, subsurface) + fsh) * (1 - metallic) + fs + fc;
    return Li * NdL * fr;
}
