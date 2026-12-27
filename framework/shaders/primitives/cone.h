#include "../constants.h"

bool coneIntersection(vec3 ro, vec3 rd, float topRadius,
    out float t)
{
    float slope = (1 - topRadius) * .5;
    float r = fma(-slope, ro.y + 1, 1);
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
    t = (abs(fma(t0, rd.y, ro.y)) <= 1) ? t0 : t1;
    return abs(fma(t, rd.y, ro.y)) <= 1;
}

vec3 coneNormal(vec3 p, float topRadius)
{
    float slope = (1 - topRadius) * .5;
    float r = fma(-slope, p.y + 1, 1);
    return vec3(p.x, slope * r, p.z);
}

vec2 coneTexCoord(vec3 p)
{
    bool pole = dot(p.xz, p.xz) < 1e-6;
    float u = pole ? .5 : atan(p.z, p.x) * InvTwoPi + .5;
    float v = fma(p.y, .5, .5);
    return vec2(u, v);
}

bool cappedConeIntersection(vec3 ro, vec3 rd, float capRadius,
    out float t)
{
    if (abs(ro.y) > 1)
    {
        float dy = sign(ro.y) - ro.y;
        float rdy = (ro.y > 0 ? capRadius : 1) * rd.y;
        vec2 v = fma(rd.xz, vec2(dy), ro.xz * rd.y);
        if (dot(v, v) < rdy * rdy)
        {
            t = dy / rd.y;
            return true;
        }
    }
    float slope = (1 - capRadius) * .5;
    float r = fma(-slope, ro.y + 1, 1);
    float dr = slope * rd.y;
    float k2 = fma(-dr, dr, dot(rd.xz, rd.xz));
    float k1 = fma(r, dr, dot(ro.xz, rd.xz));
    float k0 = fma(-r, r, dot(ro.xz, ro.xz));
    float h = fma(k1, k1, -k2 * k0);
    if (h < 0)
        return false;
    t = (-k1 - sqrt(h)) / k2;
    return abs(fma(t, rd.y, ro.y)) <= 1;
}

vec3 cappedConeNormal(vec3 p, float capRadius)
{
    float slope = (1 - capRadius) * .5;
    float r = fma(-slope, p.y + 1, 1);
    float capDist = abs(abs(p.y) - 1);
    float sideDist = abs(length(p.xz) - r) *
        inversesqrt(1 + slope * slope);
    return capDist <= sideDist ?
        vec3(0, sign(p.y), 0) :
        vec3(p.x, slope * r, p.z);
}

vec2 cappedConeTexCoord(vec3 p, vec3 n, float capRadius)
{
    bool cap = dot(n.xz, n.xz) == 0;
    if (cap)
    {
        float radius = n.y > 0 ? capRadius : 1;
        if (radius > 0)
            return (.5/radius) * vec2(p.x, -sign(n.y) * p.z) + .5;
        return vec2(.5);
    }
    return coneTexCoord(p);
}
