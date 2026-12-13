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
