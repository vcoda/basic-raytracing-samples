bool sphere4Intersection(vec3 ro, vec3 rd, out float t)
{
    vec3 rd2 = rd * rd;
    vec3 rd3 = rd2 * rd;
    vec3 ro2 = ro * ro;
    vec3 ro3 = ro2 * ro;
    float ka = 1/dot(rd2, rd2);
    float k3 = ka * dot(ro, rd3);
    float k2 = ka * dot(ro2, rd2);
    float k1 = ka * dot(ro3, rd);
    float k0 = ka * (dot(ro2, ro2) - 1);
    float k33 = k3 * k3;
    float c2 = fma(-k3, k3, k2);
    float c1 = fma(k3, fma(2, k33, -3 * k2), k1);
    float c0 = fma(k3, fma(k3, fma(-3, k33, 6 * k2), -4 * k1), k0);
    float p = fma(c2, c2, c0 / 3.);
    float q = fma(c2, fma(c2, c2, -c0), c1 * c1);
    float h = fma(q, q, -p * p * p);
    if (h < 0)
        return false;
    float s = pow(abs(q) + sqrt(h), 1/3.);
    s = q < 0 ? -s : s;
    float u = p / s;
    vec2 w = vec2(s + u, s - u);
    vec2 v = vec2(fma(c2, 4., w.x), w.y * sqrt(3.)) * .5;
    float r = length(v);
    t = -sqrt(max(r - v.x, 0.)) - c1 / r - k3;
    return true;
}
