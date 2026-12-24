#include "../ndf.h"
#include "fresnel.h"
#include "geometric.h"
#include "diffuse.h"

// Robert L. Cook, Kenneth E. Torrance:
// A Reflectance Model for Computer Graphics (1982).
// fs = F*D*G/(4*(N.L)*(N.V))
// Lo = Li*(fd + fs)*(N.L)
vec3 cookTorrance(vec3 N, vec3 L, vec3 V,
    vec3 F0, vec3 F82Tint, vec3 albedo, vec3 Li,
    float roughness)
{
    vec3 H = normalize(L + V);
    float NdL = dot(N, L);
    float NdV = dot(N, V);
    float HdV = dot(H, V);
#if defined(F_SCHLICK)
    vec3 F = fresnelSchlick(F0, HdV);
#elif defined(F_KARIS)
    vec3 F = fresnelKaris(F0, HdV);
#elif defined(F_COOK_TORRANCE)
    vec3 F = fresnelCookTorrance(F0, HdV);
#elif defined(F_F82_TINT)
    vec3 F = fresnelF82Tint(F0, F82Tint, HdV);
#else
    #error Fresnel term not defined!
#endif
    float m = clamp(roughness, 1e-3, 1.);
#if defined(D_BLINN_PHONG)
    float D = blinnPhongNDF(N, H, m);
#elif defined(D_GAUSSIAN)
    float D = gaussianNDF(N, H, m);
#elif defined(D_BECKMANN)
    float D = beckmannNDF(N, H, m);
#else
    #error NDF term not defined!
#endif
#if defined(G_IMPLICIT)
    float G = implicitGeometric(N, H, V, L, m);
#elif defined(G_COOK_TORRANCE)
    float G = cookTorranceGeometric(N, H, V, L, m);
#elif defined(G_SCHLICK)
    float G = schlickGeometric(N, H, V, L, m);
#else
    #error Geometric term not defined!
#endif
    vec3 fs = F * D * G / max(4 * NdL * NdV, 1e-6);
#if defined(FD_LAMBERT)
    vec3 fd = albedo * InvPi;
#elif defined(FD_LAMBERT_FRESNEL)
    vec3 fd = albedo * InvPi * (1. - F);
#elif defined(FD_ASHIKHMIN_SHIRLEY)
    vec3 fd = ashikhminShirleyDiffuse(albedo, F0, NdL, NdV);
#elif defined(FD_OREN_NAYAR)
    vec3 fd = orenNayarDiffuse(albedo, NdL, NdV, dot(L, V), m);
#elif defined(FD_MINNAERT)
    vec3 fd = minnaertDiffuse(albedo, NdL, NdV, .5);
#elif defined(FD_BURLEY)
    vec3 fd = burleyDiffuse(albedo, NdL, NdV, HdV, sqrt(m));
#else
    #error Diffuse BRDF not defined!
#endif
    return Li * NdL * (fd + fs);
}
