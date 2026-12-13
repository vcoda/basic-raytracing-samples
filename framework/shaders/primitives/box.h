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
