#include "../constants.h"

// Minnaert reflection model (1941).
// fr = Kd/pi * ((N.L)*(N.V))^(k-1)
// Ld = fr * Id * (N.L)
vec3 minnaertBRDF(vec3 N, vec3 L, vec3 V,
    vec3 Ka, vec3 Ia,
    vec3 Kd, vec3 Id,
    float k, float shadow)
{
    float NdL = max(dot(N, L), 0);
    float NdV = max(dot(N, V), 0);
    vec3 fr = Kd * InvPi * pow(max(NdL * NdV, 1e-6), k - 1);
    vec3 Ld = fr * Id * NdL * float(NdV > 0);
    return Ld * shadow + Ka * Ia;
}
