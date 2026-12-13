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
    return p;
}

vec2 sphereTexCoord(vec3 p)
{
    float u = bool(dot(p.xz, p.xz)) ? 
        atan(p.z, p.x) * InvTwoPi + .5 : .5;
    float v = acos(clamp(p.y / length(p), -1., 1.)) * InvPi;
    return vec2(u, v);
}

bool ellipsoidIntersection(vec3 ro, vec3 rd, vec3 radii, out float t)
{
    return sphereIntersection(ro / radii, rd / radii, t);
}

vec3 ellipsoidNormal(vec3 p, vec3 radii)
{
    return normalize(p / (radii * radii));
}

vec2 ellipsoidTexCoord(vec3 p, vec3 radii)
{
    p /= radii;
    float u = bool(dot(p.xz, p.xz)) ? 
        atan(p.z, p.x) * InvTwoPi + .5 : .5;
    float v = acos(clamp(p.y / length(p), -1., 1.)) * InvPi;
    return vec2(u, v);
}
