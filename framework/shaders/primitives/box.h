#include "../minmax.h"

bool boxIntersection(vec3 ro, vec3 rd, 
    out float t)
{
    vec3 m = 1/rd;
    vec3 n = -m * ro;
    vec3 k = abs(m);
    vec3 tmin = n - k;
    vec3 tmax = n + k;
    t = max3(tmin);
    return t <= min3(tmax);
}

vec3 boxNormal(vec3 p)
{
    vec3 a = abs(p);
    vec3 n = (a.x >= max(a.y, a.z) ?
        vec3(1, 0, 0) : (a.y >= a.z) ?
            vec3(0, 1, 0) : vec3(0, 0, 1));
    return n * sign(p);
}

vec2 boxTexCoord(vec3 p, vec3 n)
{
    vec3 a = abs(n);
    if (a.x >= max(a.y, a.z))
        return .5 * vec2(-sign(n.x) * p.z, p.y) + .5;
    if (a.y >= a.z)
        return .5 * vec2(p.x, -sign(n.y) * p.z) + .5;
    return .5 * vec2(sign(n.z) * p.x, p.y) + .5;
}
