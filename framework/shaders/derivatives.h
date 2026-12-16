#ifndef derivatives_h
#define derivatives_h

#include "constants.h"

// https://iquilezles.org/articles/filteringrm/
// dP = t * (D' * dot(N,D)/dot(N,D') - D)
void dPdxy(vec3 rdx, vec3 rdy, vec3 n, out vec3 dpdx, out vec3 dpdy)
{
    float NdD = dot(n, gl_ObjectRayDirectionEXT);
    dpdx = (rdx * NdD / dot(rdx, n) - gl_ObjectRayDirectionEXT) * gl_HitTEXT;
    dpdy = (rdy * NdD / dot(rdy, n) - gl_ObjectRayDirectionEXT) * gl_HitTEXT;
}

// dP = dO - D * dot(N,dO)/dot(N,D)
void dPdxyOrtho(vec3 rox, vec3 roy, vec3 n, out vec3 dpdx, out vec3 dpdy)
{
    vec3 dx = rox - gl_ObjectRayOriginEXT;
    vec3 dy = roy - gl_ObjectRayOriginEXT;
    vec3 rd = gl_ObjectRayDirectionEXT;
    rd /= dot(rd, n);
    dpdx = dx - rd * dot(dx, n);
    dpdy = dy - rd * dot(dy, n);
}

// J = [dP/du, dP/dv, cross(dP/du, dP/dv)]
mat3x3 jacobian(vec3 dp1, vec3 dp2, vec2 duv1, vec2 duv2)
{
    float det = duv1.x * duv2.y - duv1.y * duv2.x;
    float invDet = 1/det;
    vec3 dpdu = (dp1 * duv2.y - dp2 * duv1.y) * invDet;
    vec3 dpdv = (-dp1 * duv2.x + dp2 * duv1.x) * invDet;
    return mat3x3(dpdu, dpdv, cross(dpdu, dpdv));
}

// J^+ = (J^T * J)^-1 * J^T
mat3x2 inverseJacobian(vec3 dp1, vec3 dp2, vec2 duv1, vec2 duv2)
{
    float det = duv1.x * duv2.y - duv1.y * duv2.x;
    float invDet = 1/det;
    vec3 dpdu = (dp1 * duv2.y - dp2 * duv1.y) * invDet;
    vec3 dpdv = (-dp1 * duv2.x + dp2 * duv1.x) * invDet;
    mat2 JTJ = mat2(dot(dpdu, dpdu), dot(dpdu, dpdv),
                    dot(dpdu, dpdv), dot(dpdv, dpdv));
    mat2 invJTJ = inverse(JTJ);
    mat3x2 JT = transpose(mat2x3(dpdu, dpdv));
    return invJTJ * JT;
}

// p = sqrt(nx^2 + nz^2)
// J^+ = [du,dv]^T / (Pi*r*rho)
mat3x2 sphericalInverseJacobian(vec3 n, float r, bool mercatorProjection)
{
    float rhoSq = dot(n.xz, n.xz);
    float invRho = inversesqrt(rhoSq);
    float invRho2 = .5 * invRho;
    vec3 du = vec3(-n.z, 0, n.x) * invRho2;
    vec3 dv = vec3(n.x * n.y, -rhoSq, n.y * n.z);
    if (mercatorProjection)
        dv *= invRho2;
    return transpose(mat2x3(du, dv)) * (InvPi * invRho / r);
}

mat3x2 ellipsoidalInverseJacobian(vec3 p, vec3 radii, bool mercatorProjection)
{
    vec3 invRadii = 1/radii;
    vec3 n = p * invRadii;
    mat3x2 invJ = sphericalInverseJacobian(n, 1., mercatorProjection);
    return mat3x2(
        invJ[0] * invRadii.x,
        invJ[1] * invRadii.y,
        invJ[2] * invRadii.z);
}

mat3x2 sphere4InverseJacobian(vec3 p)
{
    float rhoSq = dot(p.xz, p.xz);
    float rSq = rhoSq + p.y * p.y;
    float invRho = inversesqrt(rhoSq);
    vec3 du = vec3(-p.z, 0, p.x) * (InvTwoPi / rhoSq);
    vec3 dv = vec3(p.x * p.y, -rhoSq, p.y * p.z)
        * (InvPi * invRho / rSq);
    return transpose(mat2x3(du, dv));
}

mat3x2 boxInverseJacobian(vec3 n)
{
    vec3 a = abs(n);
    if (a.x >= max(a.y, a.z))
        return mat3x2(0, 0, 0, .5, -.5 * sign(n.x), 0);
    if (a.y >= a.z)
        return mat3x2(.5, 0, 0, 0, 0, -.5 * sign(n.y));
    return mat3x2(.5 * sign(n.z), 0, 0, .5, 0, 0);
}

mat3x2 hexagonalInverseJacobian(vec3 n)
{
    if (abs(n.y) > .5)
        return boxInverseJacobian(n);
    return mat3x2(
       +.5 * n.z, 0,
        0,       .5,
       -.5 * n.x, 0);
}

mat3x2 octahedralInverseJacobian(vec3 n)
{
    return mat3x2(
        sign(n.x), 0,
        0,         0,
        0, sign(n.z));
}

mat3x2 cylindricalInverseJacobian(vec3 p, float height)
{
    float rhoSq = dot(p.xz, p.xz);
    vec3 du = vec3(-p.z, 0, p.x) * (InvTwoPi / rhoSq);
    vec3 dv = vec3(0, 1/height, 0);
    return transpose(mat2x3(du, dv));
}

mat3x2 capInverseJacobian(vec3 n, float radius)
{   // inverse diameter
    float d = .5/radius;
    return mat3x2(
        d, 0,
        0, 0,
        0, -sign(n.y) * d);
}

mat3x2 cappedCylinderInverseJacobian(vec3 p, vec3 n, float radius, float height)
{
    if (abs(n.y) > .5)
        return capInverseJacobian(n, radius);
    return cylindricalInverseJacobian(p, height);
}

mat3x2 conicalInverseJacobian(vec3 p, float bottomRadius, float topRadius, float height)
{
    float rhoSq = dot(p.xz, p.xz);
    float invRho = inversesqrt(rhoSq);
    vec3 du = vec3(-p.z, 0, p.x) * (InvTwoPi / rhoSq);
    float k = (topRadius - bottomRadius) / height;
    vec3 dv = vec3(k * p.x * invRho, 1, k * p.z * invRho) / (height * (1 + k * k));
    return transpose(mat2x3(du, dv));
}

mat3x2 cappedConeInverseJacobian(vec3 p, vec3 n, float bottomRadius, float topRadius, float height)
{
    if (dot(n.xz, n.xz) == 0.)
        return capInverseJacobian(n, n.y > 0. ? topRadius : bottomRadius);
    return conicalInverseJacobian(p, bottomRadius, topRadius, height);
}

mat3x2 toroidalInverseJacobian(vec3 p, float majorRadius, float minorRadius)
{
    float rhoSq = dot(p.xz, p.xz);
    float invRho = inversesqrt(rhoSq);
    float d = rhoSq * invRho - majorRadius;
    float k = -p.y * invRho;
    float rr = minorRadius * minorRadius;
    vec3 du = vec3(-p.z, 0, p.x) * (InvTwoPi / rhoSq);
    vec3 dv = vec3(k * p.x, d, k * p.z) * (InvTwoPi / rr);
    return transpose(mat2x3(du, dv));
}

mat3x2 meridionalInverseJacobian(vec3 p, vec3 n, float meridian)
{
    float invRho = inversesqrt(dot(p.xz, p.xz));
    vec3 t = vec3(-p.z, 0, p.x) * invRho;
    vec3 du = t * (InvTwoPi * invRho);
    vec3 dv = cross(t, n) / meridian;
    return transpose(mat2x3(du, dv));
}

mat3x2 capsuleInverseJacobian(vec3 p, vec3 n, float radius, float halfHeight)
{
    return meridionalInverseJacobian(p, n, 2 * halfHeight + Pi * radius);
}

// J_tan^+ = J^+ * (I - n * n^T), |n| = 1
mat3x2 tangentInverseJacobian(mat3x2 invJ, vec3 n)
{
    return invJ - outerProduct(invJ * n, n);
}

void calcTriangleDifferentials(vec3 p0, vec3 p1, vec3 p2,
     vec2 uv0, vec2 uv1, vec2 uv2,
     out vec3 dp1, out vec3 dp2,
     out vec2 duv1, out vec2 duv2)
 {
     dp1 = p1 - p0;
     dp2 = p2 - p0;
     duv1 = uv1 - uv0;
     duv2 = uv2 - uv0;
 }

#endif // derivatives_h
