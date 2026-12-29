#include "../ndf.h"
#include "fresnel.h"
#include "geometric.h"
#include "diffuse.h"
#include "../luminance.h"

// Robert L. Cook, Kenneth E. Torrance:
// A Reflectance Model for Computer Graphics (1982).
// https://www.graphics.cornell.edu/~westin/consortium-home/cook-tog.pdf
//
// The original Cook's paper stated that specular equation is:
//     F/Pi * DG/((N.L)(N.V)).
// This is an error that has been repeated in many places.
// It has been proved that 4 should be used instead of Pi:
// https://media.gdcvault.com/gdc2017/Presentations/Hammon_Earl_PBR_Diffuse_Lighting.pdf
// fs = F*D*G/(4*(N.L)*(N.V))
// Lo = Li*(fd + fs)*(N.L)
//
// F0 - specular reflectance at normal incidence (linear RGB).
// F82Tint - multiplicative Fresnel tint at approximately 82 degrees.
// albedo - diffuse reflectance weighted by non-metallic fraction.
// Li - incident radiance from the light source (linear RGB).
// roughness - microfacet roughness.
vec3 cookTorranceBRDF(vec3 N, vec3 L, vec3 V,
    vec3 F0, vec3 F82Tint, vec3 albedo, vec3 Li,
    float roughness)
{
    float NdL = dot(N, L);
    float NdV = dot(N, V);
    if ((NdL <= 0) || (NdV <= 0))
        return vec3(0);
    vec3 H = normalize(L + V);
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
    vec3 fd = albedo * InvPi * (1 - relativeLuminance(F));
#elif defined(FD_ASHIKHMIN_SHIRLEY)
    float Rs = relativeLuminance(F0);
    vec3 fd = ashikhminShirleyDiffuse(NdL, NdV, albedo, Rs);
#elif defined(FD_OREN_NAYAR)
    vec3 fd = orenNayarDiffuse(NdL, NdV, dot(L, V), albedo, m);
#elif defined(FD_MINNAERT)
    vec3 fd = minnaertDiffuse(NdL, NdV, albedo, .5);
#elif defined(FD_BURLEY)
    vec3 fd = burleyDiffuse(NdL, NdV, HdV, albedo, sqrt(m));
#else
    vec3 fd = vec3(0);
#endif
    return Li * NdL * (fd + fs);
}
