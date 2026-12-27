#include "../constants.h"

bool roundedConeIntersection(vec3 ro, vec3 rd, float tmax,
    vec3 pa, vec3 pb, float ra, float rb, out float t)
{
    vec3 ba = pb - pa;
    vec3 oa = ro - pa;
    float rr = ra - rb;
    float a = dot(rd, rd);
    float m0 = dot(ba, ba);
    float m1 = dot(ba, oa);
    float m2 = dot(ba, rd);
    float m3 = dot(rd, oa);
    float m5 = dot(oa, oa);
    // body
    float d2 = fma(-rr, rr, m0);
    float y0 = fma(-ra, rr, m1);
    float ca = fma(-ra, ra, m5);
    float k2 = fma(-m2, m2, d2 * a);
    float k1 = fma(-y0, m2, d2 * m3);
    float k0 = fma(-y0, y0, d2 * ca);
    float h = fma(k1, k1, -k0 * k2);
    if (h < 0)
        return false;
    t = (-sqrt(h) - k1) / k2;
    float y = fma(t, m2, y0);
    if ((y > 0) && (y < d2))
        return t < tmax;
    // caps
    vec3 ob = ro - pb;
    float m6 = dot(ob, rd);
    float m7 = dot(ob, ob);
    float cb = fma(-rb, rb, m7);
    float h1 = fma(m3, m3, -a * ca);
    float h2 = fma(m6, m6, -a * cb);
    float s = 1/a;
    t = tmax;
    if (h1 > 0)
        t = (-m3 - sqrt(h1)) * s;
    if (h2 > 0)
        t = min(t, (-m6 - sqrt(h2)) * s);
    return t < tmax;
}

vec3 roundedConeNormal(vec3 p, vec3 pa, vec3 pb, float ra, float rb)
{
    vec3 ba = pb - pa;
    vec3 oa = p - pa;
    float rr = ra - rb;
    float m0 = dot(ba, ba);
    float d2 = m0 - rr * rr;
    float y = dot(ba, oa) - ra * rr;
    if (y <= 0)
        return normalize(oa);
    if (y >= d2)
        return normalize(p - pb);
    return normalize(d2 * oa - ba * y);
}

float roundedConeMeridian(float distance, float ra, float rb)
{
    float dr = ra - rb;
    float a = asin(dr / distance);
    return sqrt(distance * distance - dr * dr)
        + HalfPi * (ra + rb) + a * dr;
}

vec2 roundedConeTexCoord(vec3 p, vec3 n, float a, float b,
    float ra, float rb, float invMeridian)
{
    float h = b - a;
    float k = (ra - rb) / h;
    float s = sqrt(1 - k * k);
    float angle = asin(k);
    float bottomArc = ra * (HalfPi + angle);
    float y0 = a + ra * k;
    float y1 = b + rb * k;
    float v;
    if (p.y <= y0)
        v = ra * (HalfPi + asin(clamp(n.y, -1., 1.)));
    else if (p.y >= y1)
        v = bottomArc + h * s + rb * (asin(clamp(n.y, -1., 1.)) - angle);
    else
        v = bottomArc + (p.y - y0) / s;
    bool pole = dot(p.xz, p.xz) < 1e-6;
    float u = pole ? .5 : atan(p.z, p.x) * InvTwoPi + .5;
    return vec2(u, v * invMeridian);
}
