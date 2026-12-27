#include "../constants.h"

bool capsuleIntersection(vec3 ro, vec3 rd, float r, float hh,
    out float t)
{
    float a = dot(rd.xz, rd.xz);
    float b = dot(ro.xz, rd.xz);
    float c = fma(-r, r, dot(ro.xz, ro.xz));
    float d = fma(b, b, -a * c);
    if (d < 0)
        return false;
    t = (-b - sqrt(d)) / a;
    float y = fma(t, rd.y, ro.y);
    if (abs(y) <= hh)
        return true;
    float oy = ro.y - sign(y) * hh;
    a = fma(rd.y, rd.y, a);
    b = fma(oy, rd.y, b);
    c = fma(oy, oy, c);
    d = fma(b, b, -a * c);
    if (d < 0)
        return false;
    t = (-b - sqrt(d)) / a;
    return true;
}

vec3 capsuleNormal(vec3 p, float hh)
{
    return normalize(p - vec3(0, clamp(p.y, -hh, hh), 0));
}

vec2 capsuleTexCoord(vec3 p, vec3 n, float r, float hh)
{
    float y = clamp(p.y, -hh, hh);
    float a = asin(clamp(n.y, -1., 1.));
    float v = (y + hh + r * (HalfPi + a)) / (2 * hh + Pi * r);
    bool pole = dot(p.xz, p.xz) < 1e-6;
    float u = pole ? .5 : atan(p.z, p.x) * InvTwoPi + .5;
    return vec2(u, v);
}
