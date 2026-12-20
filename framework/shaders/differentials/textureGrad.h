#ifndef textureGrad_h
#define textureGrad_h

#include "differentials.h"

// Igehy, Section 4, Eqs. (24), (25) - texture filtering
vec4 texture2DGrad(sampler2D image, vec2 uv, vec3 N,
    RayDifferentials rd, mat3x2 invJ)
{   // dT/dx = J^+ * dP/dx
    // dT/dy = J^+ * dP/dy
    mat3 worldToObject = mat3(gl_WorldToObjectEXT);
    vec3 Vx = worldToObject * fma(rd.dDdx, vec3(gl_HitTEXT), rd.dPdx);
    vec3 Vy = worldToObject * fma(rd.dDdy, vec3(gl_HitTEXT), rd.dPdy);
    vec3 dPdx = transferDifferential(Vx, N, gl_ObjectRayDirectionEXT);
    vec3 dPdy = transferDifferential(Vy, N, gl_ObjectRayDirectionEXT);
    vec3 dTdx = invJ * dPdx;
    vec3 dTdy = invJ * dPdy;
    return textureGrad(image, direction, dTdx, dTdy);
}

vec4 textureCubeGrad(samplerCube image, vec3 D, vec3 N,
    RayDifferentials rd, mat3 invJ)
{
    mat3 worldToObject = mat3(gl_WorldToObjectEXT);
    vec3 Vx = worldToObject * fma(rd.dDdx, vec3(gl_HitTEXT), rd.dPdx);
    vec3 Vy = worldToObject * fma(rd.dDdy, vec3(gl_HitTEXT), rd.dPdy);
    vec3 dPdx = transferDifferential(Vx, N, gl_ObjectRayDirectionEXT);
    vec3 dPdy = transferDifferential(Vy, N, gl_ObjectRayDirectionEXT);
    vec3 dTdx = invJ * dPdx;
    vec3 dTdy = invJ * dPdy;
    return textureGrad(image, D, dTdx, dTdy);
}

vec4 textureCubeGrad(samplerCube image, vec3 D, RayDifferentials rd)
{
    return textureGrad(image, D, rd.dDdx, rd.dDdy);
}

vec4 texture3DGrad(sampler3D image, vec3 uvw, vec3 N,
    RayDifferentials rd, mat3 invJ)
{
    mat3 worldToObject = mat3(gl_WorldToObjectEXT);
    vec3 Vx = worldToObject * fma(rd.dDdx, vec3(gl_HitTEXT), rd.dPdx);
    vec3 Vy = worldToObject * fma(rd.dDdy, vec3(gl_HitTEXT), rd.dPdy);
    vec3 dPdx = transferDifferential(Vx, N, gl_ObjectRayDirectionEXT);
    vec3 dPdy = transferDifferential(Vy, N, gl_ObjectRayDirectionEXT);
    vec3 dTdx = invJ * dPdx;
    vec3 dTdy = invJ * dPdy;
    return textureGrad(image, uvw, dTdx, dTdy);
}

#endif // textureGrad_h
