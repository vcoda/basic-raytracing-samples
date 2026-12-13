bool cylinderIntersection(vec3 ro, vec3 rd, out float t)
{
    float k2 = dot(rd.xz, rd.xz);
    float k1 = dot(ro.xz, rd.xz);
    float c = fma(ro.x, rd.z, -ro.z * rd.x);
    float h = fma(-c, c, k2);
    if (h < 0)
        return false;
    h = sqrt(h);
    float invK2 = 1/k2;
    t = (-k1 - h) * invK2;
    if (abs(fma(t, rd.y, ro.y)) < 1)
        return true;
    t = (-k1 + h) * invK2;
    return abs(fma(t, rd.y, ro.y)) < 1;
}

bool cappedCylinderIntersection(vec3 ro, vec3 rd, out float t)
{
    float k2 = dot(rd.xz, rd.xz);
    float k1 = dot(ro.xz, rd.xz);
    float c = fma(ro.x, rd.z, -ro.z * rd.x);
    float h = fma(-c, c, k2);
    if (h < 0)
        return false;
    h = sqrt(h);
    t = (-k1 - h) / k2;
    float y = fma(t, rd.y, ro.y);
    if (abs(y) < 1)
        return true;
    t = (sign(y) - ro.y) / rd.y;
    return abs(fma(k2, t, k1)) < h;
}