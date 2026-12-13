#include "../minmax.h"

bool hexagonIntersection(vec3 ro, vec3 rd, out float t)
{
    const float invCos30 = 1/cos(radians(30.));
    float ox = ro.x * invCos30;
    float dx = rd.x * invCos30;
    vec4 o = vec4(ox,
        fma( .5, ox, ro.z),
        fma(-.5, ox, ro.z),
        ro.y);
    vec4 d = vec4(dx,
        fma( .5, dx, rd.z),
        fma(-.5, dx, rd.z),
        rd.y);
    vec4 m = 1/d;
    vec4 k = abs(m);
    vec4 tmin = fma(-o, m, -k);
    vec4 tmax = fma(-o, m,  k);
    t = max(max3(tmin.xyz), tmin.w);
    return t <= min(min3(tmax.xyz), tmax.w);
}

vec3 hexagonNormal(vec3 p)
{
    const float cos30 = cos(radians(30.));
    vec3 q = abs(p);
    float d = dot(q.xz, vec2(.5, cos30));
    if (abs(q.y - 1) <= abs(max(q.x, d) - cos30))
        return vec3(0, sign(p.y), 0);
    if (q.x >= d)
        return vec3(sign(p.x), 0, 0);
    return vec3(p.x < 0 ? -.5 : .5, 0, cos30 * sign(p.z));
}

vec2 hexagonTexCoord(vec3 p, vec3 n)
{
    if (abs(n.y) > .5)
        return .5 * vec2(p.x, -sign(n.y) * p.z) + .5;
    return .5 * vec2(dot(p.xz, vec2(n.z, -n.x)), p.y) + .5;
}
