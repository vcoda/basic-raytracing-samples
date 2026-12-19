#include "../constants.h"

bool coneIntersection(vec3 ro, vec3 rd, float bottomRadius, float topRadius, float height,
    out float t)
{
    float halfHeight = height * .5;
    float slope = (bottomRadius - topRadius) / height;
    float r = fma(-slope, ro.y + halfHeight, bottomRadius);
    float dr = slope * rd.y;
    float k2 = fma(-dr, dr, dot(rd.xz, rd.xz));
    float k1 = fma(r, dr, dot(ro.xz, rd.xz));
    float k0 = fma(-r, r, dot(ro.xz, ro.xz));
    float h = fma(k1, k1, -k2 * k0);
    if (h < 0)
        return false;
    h = sqrt(h) * sign(k2);
    float invK2 = 1/k2;
    float t0 = (-k1 - h) * invK2;
    float t1 = (-k1 + h) * invK2;
    t = (abs(fma(t0, rd.y, ro.y)) <= halfHeight) ? t0 : t1;
    return abs(fma(t, rd.y, ro.y)) <= halfHeight;
}

vec3 coneNormal(vec3 p, float bottomRadius, float topRadius, float height)
{
    float slope = (bottomRadius - topRadius) / height;
    float r = fma(-slope, p.y + .5 * height, bottomRadius);
    return vec3(p.x, slope * r, p.z);
}

vec2 coneTexCoord(vec3 p, float height)
{
    float u = bool(dot(p.xz, p.xz)) ?
        atan(p.z, p.x) * InvTwoPi + .5 : .5;
    float v = fma(p.y, 1/height, .5);
    return vec2(u, v);
}

bool cappedConeIntersection(vec3 ro, vec3 rd, float bottomRadius, float topRadius, float height,
    out float t)
{
    float halfHeight = height * .5;
    if (abs(ro.y) > halfHeight)
    {
        float dy = sign(ro.y) * halfHeight - ro.y;
        float rdy = (ro.y > 0 ? topRadius : bottomRadius) * rd.y;
        vec2 v = fma(rd.xz, vec2(dy), ro.xz * rd.y);
        if (dot(v, v) < rdy * rdy)
        {
            t = dy / rd.y;
            return true;
        }
    }
    float slope = (bottomRadius - topRadius) / height;
    float r = fma(-slope, ro.y + halfHeight, bottomRadius);
    float dr = slope * rd.y;
    float k2 = fma(-dr, dr, dot(rd.xz, rd.xz));
    float k1 = fma(r, dr, dot(ro.xz, rd.xz));
    float k0 = fma(-r, r, dot(ro.xz, ro.xz));
    float h = fma(k1, k1, -k2 * k0);
    if (h < 0)
        return false;
    t = (-k1 - sqrt(h)) / k2;
    return abs(fma(t, rd.y, ro.y)) <= halfHeight;
}

vec3 cappedConeNormal(vec3 p, float bottomRadius, float topRadius, float height)
{
    float halfHeight = height * .5;
    float slope = (bottomRadius - topRadius) / height;
    float r = fma(-slope, p.y + halfHeight, bottomRadius);
    float capDist = abs(abs(p.y) - halfHeight);
    float sideDist = abs(length(p.xz) - r) *
        inversesqrt(1 + slope * slope);
    return capDist <= sideDist ?
        vec3(0, sign(p.y), 0) :
        vec3(p.x, slope * r, p.z);
}

vec2 cappedConeTexCoord(vec3 p, vec3 n, float bottomRadius, float topRadius, float height)
{
    if (dot(n.xz, n.xz) == 0)
    {
        float radius = n.y > 0 ? topRadius : bottomRadius;
        return radius > 0 ?
            (.5/radius) * vec2(p.x, -sign(n.y) * p.z) + .5 :
            vec2(.5);
    }
    return coneTexCoord(p, height);
}
