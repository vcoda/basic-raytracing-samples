#version 460
#extension GL_EXT_ray_tracing: require
#extension GL_GOOGLE_include_directive: require
#include "interpolate.h"
#include "jacobians/texcoord.h"
#include "shader.h"

hitAttributeEXT vec2 hit;

void loadTriangle(out Vertex v0, out Vertex v1, out Vertex v2)
{
    uint i = gl_PrimitiveID * 3;
    uvec3 tri;
    tri.x = indices[i];
    tri.y = indices[i + 1];
    tri.z = indices[i + 2];
    v0 = vertices[tri.x];
    v1 = vertices[tri.y];
    v2 = vertices[tri.z];
}

void evalSurface(out vec3 n, out vec3 ng, out vec2 uv,
    out vec3 dp1, out vec3 dp2,
    out vec2 duv1, out vec2 duv2)
{
    Vertex v0, v1, v2;
    loadTriangle(v0, v1, v2);
    vec2 uv0 = vec2(v0.u, v0.v);
    vec2 uv1 = vec2(v1.u, v1.v);
    vec2 uv2 = vec2(v2.u, v2.v);
    n = interpolate(v0.normal, v1.normal, v2.normal, hit.x, hit.y);
    uv = interpolate(uv0, uv1, uv2, hit.x, hit.y);
    calcTriangleDifferentials(v0.pos, v1.pos, v2.pos,
        uv0, uv1, uv2, dp1, dp2, duv1, duv2);
    ng = normalize(cross(dp1, dp2));
}

void main()
{
    vec3 n, ng, dp1, dp2;
    vec2 uv, duv1, duv2;
    evalSurface(n, ng, uv, dp1, dp2, duv1, duv2);
    mat3x2 invJ = inverseJacobian(dp1, dp2, duv1, duv2);
    shade(ng, uv, invJ, smallCheckerboard);
}
