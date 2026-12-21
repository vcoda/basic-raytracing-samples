#ifndef textureGrad_h
#define textureGrad_h

#include "differentials.h"

// Igehy, Section 4, Eqs. (24), (25) - texture filtering
vec4 texture2DGrad(sampler2D image, vec2 uv, vec3 N,
    RayDifferentials rd, mat3x2 invJ)
{
    transferRayDifferentials(rd, N);
    // dT/dx = J^+ * dP/dx
    // dT/dy = J^+ * dP/dy
    vec2 dTdx = invJ * rd.dPdx;
    vec2 dTdy = invJ * rd.dPdy;
    return textureGrad(image, uv, dTdx, dTdy);
}

vec4 textureCubeGrad(samplerCube image, vec3 D, vec3 N,
    RayDifferentials rd, mat3 invJ)
{
    transferRayDifferentials(rd, N);
    vec3 dTdx = invJ * rd.dPdx;
    vec3 dTdy = invJ * rd.dPdy;
    return textureGrad(image, D, dTdx, dTdy);
}

vec4 textureCubeGrad(samplerCube image, vec3 D, RayDifferentials rd)
{
    return textureGrad(image, D, rd.dDdx, rd.dDdy);
}

vec4 texture3DGrad(sampler3D image, vec3 uvw, vec3 N,
    RayDifferentials rd, mat3 invJ)
{
    transferRayDifferentials(rd, N);
    vec3 dTdx = invJ * rd.dPdx;
    vec3 dTdy = invJ * rd.dPdy;
    return textureGrad(image, uvw, dTdx, dTdy);
}

#endif // textureGrad_h
