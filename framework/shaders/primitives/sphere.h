bool sphereIntersection(vec3 ro, vec3 rd, out float t)
{
    float a = dot(rd, rd);
    float b = dot(ro, rd);
    float c = dot(ro, ro) - 1;
    float d = fma(b, b, -a * c);
    t = (-b - sqrt(d)) / a;
    return d >= 0;
}

bool ellipsoidIntersection(vec3 ro, vec3 rd, vec3 radii, out float t)
{
    return sphereIntersection(ro / radii, rd / radii, t);
}
