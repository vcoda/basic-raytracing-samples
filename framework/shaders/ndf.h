#ifndef ndf_h
#define ndf_h

#include "constants.h"

// Walter et al. (2007), Eq. (30).
// p = 2/m^2 - 2; D = (p+2)/(2*pi) * (N.H)^p
float blinnPhongNDF(vec3 N, vec3 H, float m)
{
    float NdH = min(dot(N, H), 1);
    if (NdH <= 0)
        return 0;
    float p = 2/(m * m) - 2;
    return (p + 2) / TwoPi * pow(NdH, p);
}

// Torrance-Sparrow Gaussian NDF (1967), Eq. (5).
// D = c * exp(-(acos(N.H)/m)^2)
// c - roughness-dependent normalization factor.
float gaussianNDF(vec3 N, vec3 H, float m, float c)
{
    float NdH = min(dot(N, H), 1);
    if (NdH <= 0)
        return 0;
    float x = acos(NdH)/m;
    return c * exp(-x * x);
}

// c(m) = 1/(pi*m * integral exp(-t^2)*sin(2*m*t) dt).
float gaussianNDFNormalization(float m)
{
    const float nodes[8] = float[8](
        .0950125098, .2816035508, .4580167777, .6178762444,
        .7554044084, .8656312024, .9445750231, .9894009350);
    const float weights[8] = float[8](
        .1894506105, .1826034150, .1691565194, .1495959888,
        .1246289713, .0951585117, .0622535239, .0271524594);
    float h = .5 * min(Pi / (2 * m), 6);
    float sum = 0;
    for (int i = 0; i < 8; ++i)
    {
        vec2 t = h * (1 + vec2(-nodes[i], nodes[i]));
        vec2 f = exp(-t * t) * sin(2 * m * t);
        sum = fma(weights[i], f.x + f.y, sum);
    }
    return 1/(Pi * m * h * sum);
}

// Angular Gaussian:
// D = c(m)*exp(-(theta/m)^2).
float gaussianNDF(vec3 N, vec3 H, float m)
{
    float c = gaussianNDFNormalization(m);
    return gaussianNDF(N, H, m, c);
}

// Beckmann; Walter et al. (2007), Eq. (25).
// D = exp(((N.H)^2-1)/(m^2*(N.H)^2))/(pi*m^2*(N.H)^4)
float beckmannNDF(vec3 N, vec3 H, float m)
{
    float NdH = min(dot(N, H), 1);
    if (NdH <= 0)
        return 0;
    NdH = max(NdH, 1e-3);
    float NdH2 = NdH * NdH;
    float m2NdH2 = m * m * NdH2;
    float e = exp((NdH2 - 1) / m2NdH2);
    return e / (Pi * m2NdH2 * NdH2);
}

// T. S. Trowbridge, K. P. Reitz:
// Average irregularity representation of a rough surface for ray reflection (1975).
// https://pharr.org/matt/blog/images/average-irregularity-representation-of-a-rough-surface-for-ray-reflection.pdf
// Eqs. (17), (18)
// D = m^2/(pi*(1+(m^2-1)*(N.H)^2)^2)
// aka GGX (Ground Glass Unknown):
// https://pharr.org/matt/blog/2022/05/06/trowbridge-reitz
float trowbridgeReitzNDF(float NdH, float m)
{
    float m2 = m * m;
    float NdH2 = NdH * NdH;
    float d = fma(m2, NdH2, 1 - NdH2);
    return InvPi * m2 / (d * d);
}

// Burley, "Physically Based Shading at Disney" (2012).
// https://media.disneyanimation.com/uploads/production/publication_asset/48/asset/s2012_pbs_disney_brdf_notes_v3.pdf

// Berry distribution (aka GTR1 - Generalized Trowbridge-Reitz).
// Appendix B, Eq. (4).
// D = (m^2-1)/(pi*log(m^2)*(1+(m^2-1)*(N.H)^2))
float berryNDF(float NdH, float m)
{
    float m2 = m * m;
    if (m2 == 1)
        return InvPi;
    float NdH2 = NdH * NdH;
    float d = fma(m2, NdH2, 1 - NdH2);
    return InvPi * (m2 - 1) / (log(m2) * d);
}

// Anisotropic Trowbridge-Reitz distribution (aka GTR2).
// Appendix B, Eq. (13).
// D = 1/(pi*mx*my*((H.X/mx)^2+(H.Y/my)^2+(N.H)^2)^2)
float trowbridgeReitzAnisotropicNDF(float NdH, float HdX, float HdY,
    float mx, float my)
{
    vec3 h = vec3(HdX / mx, HdY / my, NdH);
    float d = dot(h, h);
    return InvPi / (mx * my * d * d);
}

#endif // ndf_h
