#include "../constants.h"

bool sphereIntersection(vec3 ro, vec3 rd, out float t)
{
    float a = dot(rd, rd);
    float b = dot(ro, rd);
    float c = dot(ro, ro) - 1;
    float d = fma(b, b, -a * c);
    t = (-b - sqrt(d)) / a;
    return d >= 0;
}

vec3 sphereNormal(vec3 p)
{
    return normalize(p);
}

vec2 sphereTexCoord(vec3 p)
{
    bool pole = dot(p.xz, p.xz) < 1e-6;
    float u = pole ? .5 : atan(p.z, p.x) * InvTwoPi + .5;
    float v = acos(clamp(p.y / length(p), -1., 1.)) * InvPi;
    return vec2(u, v);
}
