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
