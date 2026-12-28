#version 460
#extension GL_EXT_ray_tracing: require
#extension GL_GOOGLE_include_directive: require
#include "interpolate.h"
#include "jacobians/texcoord.h"
#include "differentials/differentials.h"

//#define DEBUG_MIPMAP
//#define PSEUDO_INVERSE_JACOBIAN

#ifdef DEBUG_MIPMAP
    #define TEXTURE mipmap
    #define SWIZZLE xyz
#else
    #define TEXTURE checkerboard
    #define SWIZZLE rrr
#endif

struct Vertex
{
    vec3 pos;
    float u;
    vec3 normal;
    float v;
};

struct Payload
{
    vec3 rdx;
    vec3 rdy;
    vec3 color;
};

layout(set = 0, binding = 1) uniform Parameters {
    bool useFiltering;
};
layout(set = 0, binding = 3) uniform sampler2D checkerboard;
layout(set = 0, binding = 4) uniform sampler2D mipmap;
layout(set = 0, binding = 5) readonly buffer Vertices {
    Vertex vertices[];
};
layout(set = 0, binding = 6) readonly buffer Indices {
    uint indices[];
};
layout(location = 0) rayPayloadInEXT Payload payload;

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

void evalSurface(out vec2 uv,
    out vec3 dp1, out vec3 dp2,
    out vec2 duv1, out vec2 duv2)
{
    Vertex v0, v1, v2;
    loadTriangle(v0, v1, v2);
    vec2 uv0 = vec2(v0.u, v0.v);
    vec2 uv1 = vec2(v1.u, v1.v);
    vec2 uv2 = vec2(v2.u, v2.v);
    uv = interpolate(uv0, uv1, uv2, hit.x, hit.y);
    calcTriangleDifferentials(v0.pos, v1.pos, v2.pos,
        uv0, uv1, uv2, dp1, dp2, duv1, duv2);
}

// https://iquilezles.org/articles/filteringrm/
vec4 textureMapping(sampler2D image, vec2 uv, vec3 normal,
    vec3 rdx, vec3 rdy, mat3x2 invJ)
{   // dT/dx = J^+ * dP/dx
    // dT/dy = J^+ * dP/dy
    vec3 dPdx, dPdy;
    dPdxy(rdx, rdy, normal, dPdx, dPdy);
    vec2 dTdx = invJ * dPdx;
    vec2 dTdy = invJ * dPdy;
    return textureGrad(image, uv, dTdx, dTdy);
}

void main()
{
    vec3 dp1, dp2;
    vec2 uv, duv1, duv2;
    evalSurface(uv, dp1, dp2, duv1, duv2);
    if (useFiltering)
    {
    #ifdef PSEUDO_INVERSE_JACOBIAN
        mat3x2 invJ = inverseJacobian(dp1, dp2, duv1, duv2);
    #else
        mat3x3 J = jacobian(dp1, dp2, duv1, duv2);
        mat3x2 invJ = mat3x2(inverse(J));
    #endif
        vec3 normal = normalize(cross(dp1, dp2));
        payload.color = textureMapping(TEXTURE, uv, normal, payload.rdx, payload.rdy, invJ).SWIZZLE;
    }
    else
        payload.color = texture(TEXTURE, uv).SWIZZLE;
}
