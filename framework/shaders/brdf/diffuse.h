#ifndef diffuse_h
#define diffuse_h

#include "../constants.h"

float pow5(float x)
{
    float x2 = x * x;
    return x2 * x2 * x;
}

float halfCosPow5(float cosTheta)
{
    return pow5(1 - cosTheta * .5);
}

// Minnaert diffuse BRDF (1941).
// fd = albedo/pi * ((N.L)*(N.V))^(k-1)
vec3 minnaertDiffuse(vec3 albedo, float NdL, float NdV, float k)
{
    return albedo * InvPi * pow(NdL * NdV, k - 1);
}

// Oren-Nayar, Eq. (30) - Qualitative Model.
// fd = albedo/pi * (A + B*max(g, 0)/max(N.L, N.V))
// g = L.V - (N.L)(N.V)
vec3 orenNayarDiffuse(vec3 albedo, float NdL, float NdV, float LdV, float sigma)
{
    float sigma2 = sigma * sigma;
    float a = 1 - .5 * sigma2/(sigma2 + .33);
    float b = .45 * sigma2/(sigma2 + .09);
    float g = max(fma(-NdL, NdV, LdV), 0);
    return albedo * InvPi * fma(b, g / max(NdL, NdV), a);
}

// Ashikhmin and Shirley (2000), Eq. (16), applied componentwise.
// fd = 28/(23*pi)*albedo*(1-f0)*(1-(1-N.L/2)^5)*(1-(1-N.V/2)^5)
vec3 ashikhminShirleyDiffuse(vec3 albedo, vec3 f0, float NdL, float NdV)
{
    return (28./23. * InvPi) * albedo * (1 - f0) *
        (1 - halfCosPow5(NdL)) *
        (1 - halfCosPow5(NdV));
}

// Burley, "Physically Based Shading at Disney" (2012).
// Fd90 = .5 + 2*roughness*(H.V)^2
// fd = albedo/pi * (1+(Fd90-1)*(1-N.L)^5)
//                * (1+(Fd90-1)*(1-N.V)^5)
vec3 burleyDiffuse(vec3 albedo, float NdL, float NdV, float HdV, float roughness)
{
    float Fd90 = fma(2 * roughness, HdV * HdV, .5);
    float FdL = fma(Fd90 - 1, pow5(1 - NdL), 1);
    float FdV = fma(Fd90 - 1, pow5(1 - NdV), 1);
    return albedo * InvPi * FdL * FdV;
}

#endif // diffuse_h
