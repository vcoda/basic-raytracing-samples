#version 460
#extension GL_EXT_ray_tracing: require
#extension GL_GOOGLE_include_directive: require
#include "primitives/box.h"
#include "primitives/sphere.h"
#include "jacobians/normal.h"
#include "shader.h"

void box()
{
    vec3 p = objectHitPoint();
    vec3 n = boxNormal(p);
    mat3 nrmJ = boxNormalJacobian();
    float roughness = .44;
    shade(n, nrmJ, roughness);
}

void sphere()
{
    vec3 p = objectHitPoint();
    vec3 n = sphereNormal(p);
    mat3 nrmJ = sphereNormalJacobian(p, n);
    float roughness = .44;
    shade(n, nrmJ, roughness);
}
