#include "../constants.h"
#include "../minmax.h"

bool octahedronIntersection(vec3 ro, vec3 rd, out float t)
{
    vec2 oyz = ro.y + vec2(ro.z, -ro.z);
    vec2 dyz = rd.y + vec2(rd.z, -rd.z);
    vec4 o = ro.x + vec4(oyz, -oyz.yx);
    vec4 d = rd.x + vec4(dyz, -dyz.yx);
    vec4 m = 1/d;
    vec4 k = abs(m);
    vec4 tmin = fma(-o, m, -k);
    vec4 tmax = fma(-o, m,  k);
    t = max(max3(tmin.xyz), tmin.w);
    return t <= min(min3(tmax.xyz), tmax.w);
}

vec3 octahedronNormal(vec3 p)
{
    return sign(p);
}

vec2 octahedronTexCoord(vec3 p)
{
    p = abs(p);
    float u = fma(p.x - p.z, .5, .5);
    float v = p.y * SqrtThree * .5;
    return vec2(u, v);
}
