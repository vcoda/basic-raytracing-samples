#include "../constants.h"

// Michael Oren and Shree K. Nayar:
// Generalization of Lambert's Reflectance Model (1994).
// https://www.cs.columbia.edu/CAVE/publications/pdfs/Oren_SIGGRAPH94.pdf
// Section 4.4, Eq. (30) - Qualitative Model.
// fr = Kd/pi * (A + B*max(g, 0)/max(N.L, N.V))
// g = L.V - (N.L)(N.V)
// Lr = Id * fr * (N.L)
vec3 orenNayarBRDF(vec3 N, vec3 L, vec3 V,
    vec3 Ka, vec3 Ia,
    vec3 Kd, vec3 Id,
    float roughness, float shadow)
{
    float NdL = max(dot(N, L), 0);
    float NdV = max(dot(N, V), 0);
    float LdV = dot(L, V);
    float g = fma(-NdL, NdV, LdV);
    float sigma2 = roughness * roughness;
    float A = 1 - .5 * sigma2 / (sigma2 + .33);
    float B = .45 * sigma2 / (sigma2 + .09);
    vec3 fr = Kd * InvPi * (A + B * max(g, 0) / max(max(NdL, NdV), 1e-6));
    vec3 Lr = Id * fr * NdL;
    return Ka * Ia + Lr * shadow;
}
