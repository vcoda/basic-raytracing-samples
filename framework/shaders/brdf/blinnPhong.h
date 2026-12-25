// Blinn-Phong illumination model (1977).
// Ld = Kd*Id*max(N.L, 0),
// Ls = Ks*Is*max(N.H, 0)^s, 0 if N.L <= 0
// H = normalize(L + V);
vec3 blinnPhongBRDF(vec3 N, vec3 L, vec3 V,
    vec3 Ka, vec3 Ia,
    vec3 Kd, vec3 Id,
    vec3 Ks, vec3 Is,
    float shininess, float shadow)
{
    vec3 H = normalize(L + V);
    float NdL = max(dot(N, L), 0);
    float NdH = max(dot(N, H), 0);
    vec3 Ld = Kd * Id * NdL;
    vec3 Ls = Ks * Is * pow(NdH, shininess) * float(NdL > 0);
    return (Ld + Ls) * shadow + Ka * Ia;
}
