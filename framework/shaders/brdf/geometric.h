#ifndef geometric_h
#define geometric_h

#include "../constants.h"

// G = (N.L)*(N.V)
float implicitGeometric(vec3 N, vec3 H, vec3 V, vec3 L, float m)
{
    float NdL = max(dot(N, L), 0);
    float NdV = max(dot(N, V), 0);
    return NdL * NdV;
}

// Cook and Torrance (1982); Schlick (1994), Eq. (16).
// G = min(1, 2*(N.H)*min(N.L, N.V)/(V.H))
float cookTorranceGeometric(vec3 N, vec3 H, vec3 V, vec3 L, float m)
{
    float NdH2 = 2 * max(dot(N, H), 0);
    float NdV = max(dot(N, V), 0);
    float NdL = max(dot(N, L), 0);
    float VdH = max(dot(V, H), 1e-6);
    return min(1, NdH2 * min(NdV, NdL) / VdH);
}

// Schlick (1994), Section 4.3, Eqs. (17), (19).
// G = G1(N.L)*G1(N.V), G1(x) = x/(x*(1-k)+k)
// k = m*sqrt(2/Pi)
float schlickGeometric(vec3 N, vec3 H, vec3 V, vec3 L, float m)
{
    float NdL = clamp(dot(N, L), 0, 1);
    float NdV = clamp(dot(N, V), 0, 1);
    float k = m * sqrt(TwoDivPi);
    return (NdL / fma(NdL, 1 - k, k)) *
           (NdV / fma(NdV, 1 - k, k));
}

// Smith GGX visibility term (isotropic).
// Vis = 1/((N.W)+sqrt(a^2+(1-a^2)*(N.W)^2))
float smithGGXVisibility(float NdW, float a)
{
    float a2 = a * a;
    return 1/(NdW + sqrt(fma(1 - a2, NdW * NdW, a2)));
}

// Smith GGX visibility term (anisotropic).
// Vis = 1/((N.W)+sqrt((W.X*ax)^2+(W.Y*ay)^2+(N.W)^2))
float smithAnisotropicGGXVisibility(float NdW, float WdX, float WdY, float ax, float ay)
{
    return 1/(NdW + length(vec3(WdX * ax, WdY * ay, NdW)));
}

#endif // geometric_h
