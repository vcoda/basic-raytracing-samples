#include "../minmax.h"

void roundedEdge(vec3 ro, vec3 rd, vec3 dd, vec3 oo, vec3 od,
    float rr, float size, inout float t)
{
    float a = dd.y + dd.z;
    float b = od.y + od.z;
    float c = oo.y + oo.z - rr;
    float h = fma(b, b, -a * c);
    if (h > 0)
    {
        h = (-b - sqrt(h)) / a;
        if ((h > 0) && (h < t) && abs(fma(rd.x, h, ro.x)) < size)
            t = h;
    }
}

bool roundedBoxIntersection(vec3 ro, vec3 rd, float rayTmax,
    float rr, float size, out float t)
{
    vec3 m = 1/rd;
    vec3 t1 = (-1 - ro) * m;
    vec3 t2 = (1 - ro) * m;
    vec3 tmin = min(t1, t2);
    vec3 tmax = max(t1, t2);
    t = max3(tmin);
    if ((t > min3(tmax)) || (t >= rayTmax))
        return false;
    vec3 pos = fma(vec3(t), rd, ro);
    vec3 q = abs(pos) - size;
    if (mid3(q) < 0)
        return true;
    vec3 s = mix(vec3(-1), vec3(1), greaterThanEqual(pos, vec3(0)));
    ro *= s;
    rd *= s;
    vec3 oc = ro - size;
    vec3 dd = rd * rd;
    vec3 oo = oc * oc;
    vec3 od = oc * rd;
    t = rayTmax;
    float a = dd.x + dd.y + dd.z;
    float b = od.x + od.y + od.z;
    float c = oo.x + oo.y + oo.z - rr;
    float h = fma(b, b, -a * c);
    if (h > 0)
        t = (-b - sqrt(h)) / a;
    roundedEdge(ro.xyz, rd.xyz, dd.xyz, oo.xyz, od.xyz, rr, size, t); // X
    roundedEdge(ro.yzx, rd.yzx, dd.yzx, oo.yzx, od.yzx, rr, size, t); // Y
    roundedEdge(ro.zxy, rd.zxy, dd.zxy, oo.zxy, od.zxy, rr, size, t); // Z
    return t < rayTmax;
}

vec3 roundedBoxNormal(vec3 p, float size)
{
    return sign(p) * normalize(max(abs(p) - size, 0));
}

vec2 roundedBoxTexCoord(vec3 p, vec3 n)
{
    vec3 a = abs(n);
    if (a.x >= max(a.y, a.z))
        return .5 * vec2(-sign(n.x) * p.z, p.y) + .5;
    if (a.y >= a.z)
        return .5 * vec2(p.x, -sign(n.y) * p.z) + .5;
    return .5 * vec2(sign(n.z) * p.x, p.y) + .5;
}
