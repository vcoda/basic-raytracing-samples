#include "../constants.h"

bool sphere4Intersection(vec3 ro, vec3 rd, out float t)
{
    vec3 rd2 = rd * rd;
    vec3 rd3 = rd2 * rd;
    float ka = 1/dot(rd2, rd2);
    float k3 = ka * dot(ro, rd3);
    // depress the quartic directly to avoid cancellation
    ro = fma(vec3(-k3), rd, ro);
    vec3 ro2 = ro * ro;
    vec3 ro3 = ro2 * ro;
    float c2 = ka * dot(ro2, rd2);
    float c1 = ka * dot(ro3, rd);
    float c0 = ka * (dot(ro2, ro2) - 1);
    float p = fma(c2, c2, c0 / 3.);
    float q = fma(c2, fma(c2, c2, -c0), c1 * c1);
    float h = fma(q, q, -p * p * p);
    if (h < 0)
        return false;
    float s = pow(q + sqrt(h), 1/3.);
    float u = p / s;
    vec2 v = vec2(fma(2., c2, .5 * (s + u)),
        (s - u) * (.5 * sqrt(3.)));
    float r2 = dot(v, v);
    float invR = inversesqrt(r2);
    float root = sqrt(max(fma(r2, invR, -v.x), 0.));
    t = fma(-c1, invR, -root) - k3;
    return true;
}

vec3 sphere4Normal(vec3 p)
{
    return normalize(p * p * p);
}

vec2 sphere4TexCoord(vec3 p)
{
    bool pole = dot(p.xz, p.xz) < 1e-6;
    float u = pole ? .5 : atan(p.z, p.x) * InvTwoPi + .5;
    float v = acos(clamp(p.y / length(p), -1., 1.)) * InvPi;
    return vec2(u, v);
}
