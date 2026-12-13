bool capsuleIntersection(vec3 ro, vec3 rd, float r, float hh, 
    out float t)
{
    float a = dot(rd.xz, rd.xz);
    float b = dot(ro.xz, rd.xz);
    float c = fma(-r, r, dot(ro.xz, ro.xz));
    float d = fma(b, b, -a * c);
    if (d < 0)
        return false;
    t = (-b - sqrt(d)) / a;
    float y = fma(t, rd.y, ro.y);
    if (abs(y) <= hh)
        return true;
    float oy = ro.y - sign(y) * hh;
    a = fma(rd.y, rd.y, a);
    b = fma(oy, rd.y, b);
    c = fma(oy, oy, c);
    d = fma(b, b, -a * c);
    if (d < 0)
        return false;
    t = (-b - sqrt(d)) / a;
    return true;
}
