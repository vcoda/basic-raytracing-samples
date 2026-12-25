#ifndef jacobian_h
#define jacobian_h

#include "constants.h"

// J = [dP/du, dP/dv, cross(dP/du, dP/dv)]
mat3x3 jacobian(vec3 dP1, vec3 dP2, vec2 duv1, vec2 duv2)
{
    float det = duv1.x * duv2.y - duv1.y * duv2.x;
    float invDet = 1/det;
    vec3 dPdu = (dP1 * duv2.y - dP2 * duv1.y) * invDet;
    vec3 dPdv = (-dP1 * duv2.x + dP2 * duv1.x) * invDet;
    return mat3x3(dPdu, dPdv, cross(dPdu, dPdv));
}

// J^+ = (J^T * J)^-1 * J^T
mat3x2 inverseJacobian(vec3 dP1, vec3 dP2, vec2 duv1, vec2 duv2)
{
    float det = duv1.x * duv2.y - duv1.y * duv2.x;
    float invDet = 1/det;
    vec3 dPdu = (dP1 * duv2.y - dP2 * duv1.y) * invDet;
    vec3 dPdv = (-dP1 * duv2.x + dP2 * duv1.x) * invDet;
    mat2 JTJ = mat2(dot(dPdu, dPdu), dot(dPdu, dPdv),
                    dot(dPdu, dPdv), dot(dPdv, dPdv));
    mat2 invJTJ = inverse(JTJ);
    mat3x2 JT = transpose(mat2x3(dPdu, dPdv));
    return invJTJ * JT;
}

// rho = sqrt(nx^2 + nz^2)
// J^+ = [du,dv]^T / (Pi*rho)
mat3x2 sphericalInverseJacobian(vec3 n, bool mercatorProjection)
{
    float rhoSq = dot(n.xz, n.xz);
    float invRho = inversesqrt(rhoSq);
    float invRho2 = .5 * invRho;
    vec3 du = vec3(-n.z, 0, n.x) * invRho2;
    vec3 dv = vec3(n.x * n.y, -rhoSq, n.y * n.z);
    if (mercatorProjection)
        dv *= invRho2;
    return transpose(mat2x3(du, dv)) * (InvPi * invRho);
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
{   // project the UV gradients onto the triangular face
    vec3 sn = sign(n);
    float k = SqrtThree / 6.;
    return mat3x2(
         .5 * sn.x, -k * sn.x,
         0,         2 * k * sn.y,
        -.5 * sn.z, -k * sn.z);
}

mat3x2 cylindricalInverseJacobian(vec3 p)
{
    float rhoSq = dot(p.xz, p.xz);
    vec3 du = vec3(-p.z, 0, p.x) * (InvTwoPi / rhoSq);
    vec3 dv = vec3(0, .5, 0);
    return transpose(mat2x3(du, dv));
}

mat3x2 capInverseJacobian(vec3 n, float radius)
{
    if (radius == 0)
        return mat3x2(0);
    float d = .5/radius; // inverse diameter
    return mat3x2(
        d, 0,
        0, 0,
        0, -sign(n.y) * d);
}

mat3x2 cappedCylindricalInverseJacobian(vec3 p, vec3 n)
{
    if (abs(n.y) > .5)
        return capInverseJacobian(n, 1.);
    return cylindricalInverseJacobian(p);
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

mat3x2 cappedConicalInverseJacobian(vec3 p, vec3 n, float bottomRadius, float topRadius, float height)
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

mat3x2 capsuleInverseJacobian(vec3 p, vec3 n, float radius, float height)
{
    return meridionalInverseJacobian(p, n, height + Pi * radius);
}

// J_tan^+ = J^+ * (I - n * n^T), |n| = 1
mat3x2 tangentInverseJacobian(mat3x2 invJ, vec3 n)
{
    return invJ - outerProduct(invJ * n, n);
}

#endif // jacobian_h
