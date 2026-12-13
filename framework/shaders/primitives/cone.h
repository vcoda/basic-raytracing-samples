bool coneIntersection(vec3 ro, vec3 rd, float topRadius,
    out float t)
{
    float slope = fma(-.5, topRadius, .5);
    float r = fma(-slope, ro.y + 1, 1);
    float dr = slope * rd.y;
    float k2 = fma(-dr, dr, dot(rd.xz, rd.xz));
    float k1 = fma(r, dr, dot(ro.xz, rd.xz));
    float k0 = fma(-r, r, dot(ro.xz, ro.xz));
    float h = fma(k1, k1, -k2 * k0);
    if (h < 0)
        return false;
    h = sqrt(h) * sign(k2);
    float invK2 = 1/k2;
    float t0 = (-k1 - h) * invK2;
    float t1 = (-k1 + h) * invK2;
    t = (abs(fma(t0, rd.y, ro.y)) <= 1) ? t0 : t1;
    return abs(fma(t, rd.y, ro.y)) <= 1;
}

bool cappedConeIntersection(vec3 ro, vec3 rd, float topRadius,
    out float t)
{
    if (abs(ro.y) > 1)
    {
        float dy = sign(ro.y) - ro.y;
        float rdy = (ro.y > 0 ? topRadius : 1.) * rd.y;
        vec2 v = fma(rd.xz, vec2(dy), ro.xz * rd.y);
        if (dot(v, v) < rdy * rdy)
        {
            t = dy / rd.y;
            return true;
        }
    }
    float slope = fma(-.5, topRadius, .5);
    float r = fma(-slope, ro.y + 1, 1);
    float dr = slope * rd.y;
    float k2 = fma(-dr, dr, dot(rd.xz, rd.xz));
    float k1 = fma(r, dr, dot(ro.xz, rd.xz));
    float k0 = fma(-r, r, dot(ro.xz, ro.xz));
    float h = fma(k1, k1, -k2 * k0);
    if (h < 0)
        return false;
    t = (-k1 - sqrt(h)) / k2;
    return abs(fma(t, rd.y, ro.y)) <= 1;
}
