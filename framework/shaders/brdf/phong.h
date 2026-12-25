// Bui Tuong Phong:
// Illumination for Computer Generated Pictures (1975).
// https://users.cs.northwestern.edu/~ago820/cs395/Papers/Phong_1975.pdf
// Ld = Kd*Id*max(N.L, 0),
// Ls = Ks*Is*max(R.V, 0)^s, 0 if N.L <= 0
vec3 phongBRDF(vec3 N, vec3 L, vec3 V,
    vec3 Ka, vec3 Ia,
    vec3 Kd, vec3 Id,
    vec3 Ks, vec3 Is,
    float shininess, float shadow)
{
    vec3 R = reflect(-L, N);
    float NdL = max(dot(N, L), 0);
    float RdV = max(dot(R, V), 0);
    vec3 Ld = Kd * Id * NdL;
    vec3 Ls = Ks * Is * pow(RdV, shininess) * float(NdL > 0);
    return (Ld + Ls) * shadow + Ka * Ia;
}
