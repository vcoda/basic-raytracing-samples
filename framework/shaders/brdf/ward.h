#include "../constants.h"

float sqr(float x) { return x * x; }

// Ward anisotropic reflection model (1992).
// Walter, "Notes on the Ward BRDF" (2005), Eq. (4).
// e = ((H.X/ax)^2 + (H.Y/ay)^2) / (N.H)^2
// Ld = Kd*Id*(N.L)/pi
// Ls = Ks*Is*exp(-e)*sqrt((N.L)/(N.V))/(4pi*ax*ay)
vec3 wardBRDF(vec3 N, vec3 L, vec3 V,
    vec3 X, vec3 Y,
    float ax, float ay,
    vec3 Ka, vec3 Ia,
    vec3 Kd, vec3 Id,
    vec3 Ks, vec3 Is,
    float shadow)
{
    float NdL = dot(N, L);
    float NdV = dot(N, V);
    if ((NdL <= 0) || (NdV <= 0))
        return Ka * Ia;
    vec3 H = L + V;
    float NdH = NdL + NdV;
    float HdX = dot(H, X);
    float HdY = dot(H, Y);
    float e = (sqr(HdX / ax) + sqr(HdY / ay)) / sqr(NdH);
    vec3 Ld = Kd * Id * (NdL / Pi);
    vec3 Ls = Ks * Is * (exp(-e) * sqrt(NdL / NdV) / (FourPi * ax * ay));
    return (Ld + Ls) * shadow + Ka * Ia;
}
