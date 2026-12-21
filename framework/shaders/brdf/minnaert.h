#include "../constants.h"

// Minnaert reflection model (1941).
// fr = Kd/pi * ((N.L)*(N.V))^(k-1)
// Ld = fr * Id * (N.L)
vec3 minnaert(vec3 N, vec3 L, vec3 V,
    vec3 Ka, vec3 Ia,
    vec3 Kd, vec3 Id,
    float k, float shadow)
{
    float NdL = dot(N, L);
    float NdV = dot(N, V);
    if ((NdL <= 0) || (NdV <= 0))
        return Ka * Ia;
    vec3 fr = Kd * pow(NdL * NdV, k - 1) / Pi;
    vec3 Ld = fr * Id * NdL;
    return Ld * shadow + Ka * Ia;
}
