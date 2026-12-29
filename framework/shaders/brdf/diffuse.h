#ifndef diffuse_h
#define diffuse_h

#include "fresnel.h"
#include "../constants.h"
#include "../utils.h"

// Minnaert diffuse BRDF (1941).
// fd = albedo/pi * ((N.L)*(N.V))^(k-1)
vec3 minnaertDiffuse(float NdL, float NdV, vec3 albedo, float k)
{
    return albedo * InvPi * pow(NdL * NdV, k - 1);
}

// Oren-Nayar, Eq. (30) - Qualitative Model.
// fd = albedo/pi * (A + B*max(g, 0)/max(N.L, N.V))
// g = L.V - (N.L)(N.V)
vec3 orenNayarDiffuse(float NdL, float NdV, float LdV, vec3 albedo, float sigma)
{
    float sigma2 = sigma * sigma;
    float a = 1 - .5 * sigma2/(sigma2 + .33);
    float b = .45 * sigma2/(sigma2 + .09);
    float g = max(fma(-NdL, NdV, LdV), 0);
    return albedo * InvPi * fma(b, g / max(NdL, NdV), a);
}

float halfCosPow5(float cosTheta)
{
    return pow5(1 - cosTheta * .5);
}

// Ashikhmin and Shirley (2000), An Anisotropic Phong Light Reflection Model, Eq. (16).
// fd = 28 * Rd / (23 * pi) * (1-Rs) * (1-(1-N.L/2)^5) * (1-(1-N.V/2)^5)
// https://collections.lib.utah.edu/dl_files/77/ea/77eac0c124401e935d08fd9208b98c0990cb078c.pdf
vec3 ashikhminShirleyDiffuse(float NdL, float NdV, vec3 Rd, float Rs)
{
    return (28./(23. * Pi)) * Rd * (1 - Rs) *
        (1 - pow5(1 - NdL * .5)) *
        (1 - pow5(1 - NdV * .5));
}

// Hemispherical integral of the Ashikhmin-Shirley diffuse BRDF
// under uniform incident radiance Ia.
// La = Ia * Rd * (1-Rs) * (1-(1-N.V/2)^5)
vec3 ashikhminShirleyAmbient(float NdV, vec3 Rd, vec3 Ia, float Rs)
{
    return Ia * Rd * (1 - Rs) * (1 - pow5(1 - NdV * .5));
}

// Burley, "Physically Based Shading at Disney" (2012).
// Fd90 = .5 + 2*roughness*(H.V)^2
// fd = albedo/pi * (1+(Fd90-1)*(1-N.L)^5)
//                * (1+(Fd90-1)*(1-N.V)^5)
vec3 burleyDiffuse(float NdL, float NdV, float HdV, vec3 albedo, float roughness)
{
    float Fd90 = fma(2 * roughness, HdV * HdV, .5);
    float FdL = fma(Fd90 - 1, fresnelSchlickWeight(NdL), 1);
    float FdV = fma(Fd90 - 1, fresnelSchlickWeight(NdV), 1);
    return albedo * InvPi * FdL * FdV;
}

// Burley (2012), Hanrahan-Krueger BRDF approximation.
// Fss90 = roughness*(H.V)^2
// ss = 1.25*(FssL*FssV*(1/((N.L)+(N.V))-.5)+.5)
// fss = albedo/pi * ss
vec3 burleySubsurfaceDiffuse(float NdL, float NdV, float HdV, vec3 albedo, float roughness)
{
    float Fss90 = roughness * HdV * HdV;
    float FssL = fma(Fss90 - 1, fresnelSchlickWeight(NdL), 1);
    float FssV = fma(Fss90 - 1, fresnelSchlickWeight(NdV), 1);
    float ss = 1.25 * fma(FssL * FssV, 1/max(NdL + NdV, 1e-6) - .5, .5);
    return albedo * InvPi * ss;
}

#endif // diffuse_h
