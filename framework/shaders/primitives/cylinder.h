#include "../constants.h"

bool cylinderIntersection(vec3 ro, vec3 rd, out float t)
{
    float k2 = dot(rd.xz, rd.xz);
    float k1 = dot(ro.xz, rd.xz);
    float c = fma(ro.x, rd.z, -ro.z * rd.x);
    float h = fma(-c, c, k2);
    if (h < 0)
        return false;
    h = sqrt(h);
    float invK2 = 1/k2;
    t = (-k1 - h) * invK2;
    if (abs(fma(t, rd.y, ro.y)) < 1)
        return true;
    t = (-k1 + h) * invK2;
    return abs(fma(t, rd.y, ro.y)) < 1;
}

vec3 cylinderNormal(vec3 p)
{
    return vec3(p.x, 0, p.z);
}

vec2 cylinderTexCoord(vec3 p)
{
    bool pole = dot(p.xz, p.xz) < 1e-6;
    float u = pole ? .5 : atan(p.z, p.x) * InvTwoPi + .5;
    float v = fma(p.y, .5, .5);
    return vec2(u, v);
}

bool cappedCylinderIntersection(vec3 ro, vec3 rd, out float t)
{
    float k2 = dot(rd.xz, rd.xz);
    float k1 = dot(ro.xz, rd.xz);
    float c = fma(ro.x, rd.z, -ro.z * rd.x);
    float h = fma(-c, c, k2);
    if (h < 0)
        return false;
    h = sqrt(h);
    t = (-k1 - h) / k2;
    float y = fma(t, rd.y, ro.y);
    if (abs(y) < 1)
        return true;
    t = (sign(y) - ro.y) / rd.y;
    return abs(fma(k2, t, k1)) < h;
}

vec3 cappedCylinderNormal(vec3 p)
{
    float capDist = abs(abs(p.y) - 1);
    float sideDist = abs(length(p.xz) - 1);
    return capDist <= sideDist ?
        vec3(0, sign(p.y), 0) :
        vec3(p.x, 0, p.z);
}

vec2 cappedCylinderTexCoord(vec3 p, vec3 n)
{
    if (abs(n.y) > .5)
        return .5 * vec2(p.x, -sign(n.y) * p.z) + .5;
    bool pole = dot(p.xz, p.xz) < 1e-6;
    float u = pole ? .5 : atan(p.z, p.x) * InvTwoPi + .5;
    float v = fma(p.y, .5, .5);
    return vec2(u, v);
}
