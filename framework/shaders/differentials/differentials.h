// Homan Igehy, "Tracing Ray Differentials", SIGGRAPH 1999.
// https://graphics.stanford.edu/papers/trd/trd_jpg.pdf
// https://graphics.stanford.edu/papers/trd/addendum.html
#ifndef differentials_h
#define differentials_h

#include "payload.h"

// V = dP + t*dD
vec3 positionDifferential(vec3 dP, vec3 dD, float t)
{
    return fma(dD, vec3(t), dP);
}

// Section 3.3, Eq. (8) - normalization
// D = d/|d|, l = 1/|d|
// dD' = (dD - D*(D.dD))/|d|
vec3 normalizeDifferential(vec3 D, vec3 dD, float l)
{
    return fma(D, vec3(-dot(D, dD)), dD) * l;
}

// Section 3.1.1, Eqs. (10), (12) - transfer
// dP = V - D * (N.V)/(N.D)
vec3 transferDifferential(vec3 V, vec3 N, vec3 D)
{
    float dt = -dot(V, N) / dot(D, N);
    return fma(D, vec3(dt), V);
}

vec3 transferDifferential(vec3 dP, vec3 dD, vec3 N, vec3 D, float t)
{
    vec3 V = positionDifferential(dP, dD, t);
    return transferDifferential(V, N, D);
}

// Section 3.1.2, Eqs. (14), (15) - reflection
// R = reflect(dD,N)
// dD' = R - 2((D.N) * dN + (D.dN) * N)
vec3 reflectDifferential(vec3 dD, vec3 dN, vec3 N, vec3 D)
{
    return reflect(dD, N) - 2 * (dot(D, N) * dN + dot(D, dN) * N);
}

// Section 3.1.3, Eqs. (17)-(19) - refraction
// D' = refract(D,N,eta)
// mu = eta * (D.N) - (D'.N)
// dMu = (eta - eta^2 * (D.N)/(D'.N)) * ((dD.N) + (D.dN))
// dD' = eta * dD - (mu * dN + dMu * N)
vec3 refractDifferential(vec3 dD, vec3 dN, vec3 N, vec3 D, vec3 Dprime, float eta)
{
    float DN = dot(D, N);
    float DprimeN = dot(Dprime, N);
    float dDotDN = dot(dD, N) + dot(D, dN);
    float mu = eta * DN - DprimeN;
    float dMu = (eta - eta * eta * DN / DprimeN) * dDotDN;
    return eta * dD - (mu * dN + dMu * N);
}

#if !defined(NO_GL_BUILTINS)

void transferRayDifferentials(inout RayDifferentials rd, vec3 N)
{
    mat3 worldToObject = mat3(gl_WorldToObjectEXT);
    vec3 Vx = worldToObject * positionDifferential(rd.dPdx, rd.dDdx, gl_HitTEXT);
    vec3 Vy = worldToObject * positionDifferential(rd.dPdy, rd.dDdy, gl_HitTEXT);
    rd.dPdx = transferDifferential(Vx, N, gl_ObjectRayDirectionEXT);
    rd.dPdy = transferDifferential(Vy, N, gl_ObjectRayDirectionEXT);
}

void reflectRayDifferentials(inout RayDifferentials rd, vec3 N, mat3 normalJ, float bias)
{
    vec3 dPdx = transferDifferential(rd.dPdx, rd.dDdx, N, gl_WorldRayDirectionEXT, gl_HitTEXT);
    vec3 dPdy = transferDifferential(rd.dPdy, rd.dDdy, N, gl_WorldRayDirectionEXT, gl_HitTEXT);
    vec3 dNdx = normalJ * dPdx;
    vec3 dNdy = normalJ * dPdy;
    rd.dPdx = fma(dNdx, vec3(bias), dPdx);
    rd.dPdy = fma(dNdy, vec3(bias), dPdy);
    rd.dDdx = reflectDifferential(rd.dDdx, dNdx, N, gl_WorldRayDirectionEXT);
    rd.dDdy = reflectDifferential(rd.dDdy, dNdy, N, gl_WorldRayDirectionEXT);
}

void refractRayDifferentials(inout RayDifferentials rd, vec3 N, mat3 normalJ, float eta, float bias)
{
    vec3 dPdx = transferDifferential(rd.dPdx, rd.dDdx, N, gl_WorldRayDirectionEXT, gl_HitTEXT);
    vec3 dPdy = transferDifferential(rd.dPdy, rd.dDdy, N, gl_WorldRayDirectionEXT, gl_HitTEXT);
    vec3 dNdx = normalJ * dPdx;
    vec3 dNdy = normalJ * dPdy;
    vec3 R = refract(gl_WorldRayDirectionEXT, N, eta); // D'
    rd.dPdx = fma(dNdx, vec3(-bias), dPdx);
    rd.dPdy = fma(dNdy, vec3(-bias), dPdy);
    rd.dDdx = refractDifferential(rd.dDdx, dNdx, N, gl_WorldRayDirectionEXT, R, eta);
    rd.dDdy = refractDifferential(rd.dDdy, dNdy, N, gl_WorldRayDirectionEXT, R, eta);
}

// https://iquilezles.org/articles/filteringrm/
// dP = t * (D' * (N.D)/(N.D') - D)
void dPdxy(vec3 rdx, vec3 rdy, vec3 N, out vec3 dPdx, out vec3 dPdy)
{
    float NdD = dot(N, gl_ObjectRayDirectionEXT);
    dPdx = (rdx * NdD / dot(rdx, N) - gl_ObjectRayDirectionEXT) * gl_HitTEXT;
    dPdy = (rdy * NdD / dot(rdy, N) - gl_ObjectRayDirectionEXT) * gl_HitTEXT;
}

// dP = dO - D * (N.dO)/(N.D)
void dPdxyOrtho(vec3 rox, vec3 roy, vec3 N, out vec3 dPdx, out vec3 dPdy)
{
    vec3 dx = rox - gl_ObjectRayOriginEXT;
    vec3 dy = roy - gl_ObjectRayOriginEXT;
    vec3 rd = gl_ObjectRayDirectionEXT;
    rd /= dot(rd, N);
    dPdx = dx - rd * dot(dx, N);
    dPdy = dy - rd * dot(dy, N);
}

#endif // !NO_GL_BUILTINS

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

#endif // differentials_h
