#version 460
#extension GL_EXT_ray_tracing: require
#extension GL_GOOGLE_include_directive: require
#include "primitives/box.h"
#include "primitives/cone.h"
#include "primitives/cylinder.h"
#include "primitives/capsule.h"
#include "primitives/hexagon.h"
#include "primitives/octahedron.h"
#include "primitives/roundedBox.h"
#include "primitives/roundedCone.h"
#include "primitives/sphere.h"
#include "primitives/sphere4.h"
#include "primitives/torus.h"
#include "jacobians/texcoord.h"
#include "shader.h"

void box()
{
    vec3 p = objectHitPoint();
    vec3 n = boxNormal(p);
    vec2 uv = boxTexCoord(p, n);
    mat3x2 invJ = boxInverseJacobian(n);
    shade(n, uv, invJ, smallCheckerboard);
}

void cappedCone()
{
    vec3 p = objectHitPoint();
    vec3 n = cappedConeNormal(p, coneCapRadius);
    vec2 uv = cappedConeTexCoord(p, n, coneCapRadius);
    mat3x2 invJ = cappedConicalInverseJacobian(p, n, coneCapRadius);
    shade(n, uv, invJ, largeCheckerboard);
}

void cappedCylinder()
{
    vec3 p = objectHitPoint();
    vec3 n = cappedCylinderNormal(p);
    vec2 uv = cappedCylinderTexCoord(p, n);
    mat3x2 invJ = cappedCylindricalInverseJacobian(p, n);
    shade(n, uv, invJ, largeCheckerboard);
}

void capsule()
{
    vec3 p = objectHitPoint();
    vec3 n = capsuleNormal(p, capsuleHalfHeight);
    vec2 uv = capsuleTexCoord(p, n, capsuleRadius, capsuleHalfHeight);
    mat3x2 invJ = capsuleInverseJacobian(p, n, capsuleRadius, capsuleHeight);
    shade(n, uv, invJ, largeCheckerboard);
}

void hexagon()
{
    vec3 p = objectHitPoint();
    vec3 n = hexagonNormal(p);
    vec2 uv = hexagonTexCoord(p, n);
    mat3x2 invJ = hexagonalInverseJacobian(n);
    shade(n, uv, invJ, smallCheckerboard);
}

void octahedron()
{
    vec3 p = objectHitPoint();
    vec3 n = octahedronNormal(p);
    vec2 uv = octahedronTexCoord(p);
    mat3x2 invJ = octahedralInverseJacobian(n);
    shade(n, uv, invJ, smallCheckerboard);
}

void roundedBox()
{
    vec3 p = objectHitPoint();
    vec3 n = roundedBoxNormal(p, roundedBoxCoreSize);
    vec2 uv = roundedBoxTexCoord(p, n);
    mat3x2 invJ = boxInverseJacobian(n);
    shade(n, uv, invJ, smallCheckerboard);
}

void roundedCone()
{
    float ra = roundedConeBottomRadius;
    float rb = roundedConeTopRadius;
    vec3 pa = vec3(0, roundedConeBottomRadius - 1, 0);
    vec3 pb = vec3(0, 1 - roundedConeTopRadius, 0);
    vec3 p = objectHitPoint();
    vec3 n = roundedConeNormal(p, pa, pb, ra, rb);
    float meridian = roundedConeMeridian(pb.y - pa.y, ra, rb);
    vec2 uv = roundedConeTexCoord(p, n, pa.y, pb.y, ra, rb, 1/meridian);
    mat3x2 invJ = meridionalInverseJacobian(p, n, meridian);
    shade(n, uv, invJ, largeCheckerboard);
}

void sphere()
{
    vec3 p = objectHitPoint();
    vec3 n = sphereNormal(p);
    vec2 uv = sphereTexCoord(p);
    mat3x2 invJ = sphericalInverseJacobian(n, false);
    shade(n, uv, invJ, largeCheckerboard);
}

void sphere4()
{
    vec3 p = objectHitPoint();
    vec3 n = sphere4Normal(p);
    vec2 uv = sphere4TexCoord(p);
    mat3x2 invJ = sphere4InverseJacobian(p);
    shade(n, uv, invJ, largeCheckerboard);
}

void torus()
{
    vec3 p = objectHitPoint();
    vec3 n = torusNormal(p, torusMajorRadius);
    vec2 uv = torusTexCoord(p, torusMajorRadius);
    mat3x2 invJ = toroidalInverseJacobian(p, torusMajorRadius, torusMinorRadius);
    shade(n, uv, invJ, largeCheckerboard);
}
