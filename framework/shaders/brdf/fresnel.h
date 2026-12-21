#ifndef fresnel_h
#define fresnel_h

// Schlick (1994).
// F = f0 + (1-f0)*(1-H.V)^5
vec3 fresnelSchlick(vec3 f0, float HdV)
{
    float x = 1. - clamp(HdV, 0, 1);
    float x2 = x * x;
    return fma(vec3(x2 * x2 * x), 1 - f0, f0);
}

// Brian Karis (2013), spherical Gaussian approximation.
// F = f0 + (1-f0)*2^((-5.55473*c-6.98316)*c), c = H.V
vec3 fresnelKaris(vec3 f0, float HdV)
{
    float x = exp2(fma(-5.55473, HdV, -6.98316) * HdV);
    return fma(vec3(x), 1 - f0, f0);
}


// Cook and Torrance (1982).
// F = .5*((g-c)/(g+c))^2*(1+((c*(g+c)-1)/(c*(g-c)+1))^2)
// c = H.V, g = sqrt(eta^2+c^2-1),
// eta = (1+sqrt(f0))/(1-sqrt(f0))
vec3 fresnelCookTorrance(vec3 f0, float HdV)
{
    vec3 r = sqrt(f0);
    //vec3 eta = (1 + r) / (1 - r);
    //vec3 g = sqrt((eta - 1) * (eta + 1) + HdV * HdV);
    //vec3 a = (g - HdV) / (g + HdV);
    //vec3 b = (HdV * (g + HdV) - 1) /
    //         (HdV * (g - HdV) + 1);
    vec3 q = 1 - r;
    vec3 c = q * HdV;
    vec3 g = sqrt(fma(c, c, 4 * r));
    vec3 a = (g - c) / (g + c);
    vec3 b = (HdV * (g + c) - q) /
             (HdV * (g - c) + q);
    return a * a * (1 + b * b) * .5;
}

// Fresnel equations (dielectric).
// F = .5*(Rs^2 + Rp^2), g = sqrt(eta^2+c^2-1)
// Rs = (c-g)/(c+g), Rp = (eta^2*c-g)/(eta^2*c+g)
float fresnelDielectric(float eta, float HdV)
{
    float g = sqrt(max(fma(eta - 1, eta + 1., HdV * HdV), 0));
    float c = eta * eta * HdV;
    float Rs = (HdV - g) / (HdV + g);
    float Rp = (c - g) / (c + g);
    return (Rs * Rs + Rp * Rp) * .5;
}

// Fresnel equations (conductor).
// F = (Rs+Rp)/2, complex IOR = eta + i*k
vec3 fresnelConductor(vec3 eta, vec3 k, float HdV)
{
    float c2 = HdV * HdV;
    float s2 = 1 - c2;
    vec3 eta2 = eta * eta;
    vec3 k2 = k * k;
    vec3 t0 = eta2 - k2 - s2;
    vec3 a2b2 = sqrt(t0 * t0 + 4 * eta2 * k2);
    vec3 a = sqrt(.5 * max(a2b2 + t0, 0));
    vec3 t1 = a2b2 + c2;
    vec3 t2 = 2 * HdV * a;
    vec3 Rs = (t1 - t2) / (t1 + t2);
    vec3 t3 = c2 * a2b2 + s2 * s2;
    vec3 t4 = t2 * s2;
    vec3 Rp = Rs * (t3 - t4) / (t3 + t4);
    return (Rs + Rp) * .5;
}

#endif // fresnel_h
