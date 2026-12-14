#ifndef textureGrad_h
#define textureGrad_h

vec4 textureGrad1D(sampler1D image, float u, vec3 normal,
    vec3 rdx, vec3 rdy, vec3 invJ)
{
    vec3 dPdx, dPdy;
    dPdxy(rdx, rdy, normal, dPdx, dPdy);
    float dUdx = dot(invJ, dPdx);
    float dUdy = dot(invJ, dPdy);
    return textureGrad(image, u, dUdx, dUdy);
}

vec4 textureGrad2D(sampler2D image, vec2 uv, vec3 normal,
    vec3 rdx, vec3 rdy, mat3x2 invJ)
{   // dT/dx = J^+ * dP/dx
    // dT/dy = J^+ * dP/dy
    vec3 dPdx, dPdy;
    dPdxy(rdx, rdy, normal, dPdx, dPdy);
    vec2 dUvDx = invJ * dPdx;
    vec2 dUvDy = invJ * dPdy;
    return textureGrad(image, uv, dUvDx, dUvDy);
}

vec4 textureGrad3D(sampler3D image, vec3 uvw, vec3 normal,
    vec3 rdx, vec3 rdy, mat3x3 invJ)
{
    vec3 dPdx, dPdy;
    dPdxy(rdx, rdy, normal, dPdx, dPdy);
    vec3 dUvwDx = invJ * dPdx;
    vec3 dUvwDy = invJ * dPdy;
    return textureGrad(image, uvw, dUvwDx, dUvwDy);
}

vec4 textureGradCube(samplerCube image, vec3 dir, vec3 normal,
    vec3 rdx, vec3 rdy, mat3x3 invJ)
{
    vec3 dPdx, dPdy;
    dPdxy(rdx, rdy, normal, dPdx, dPdy);
    vec3 dDDx = invJ * dPdx;
    vec3 dDDy = invJ * dPdy;
    return textureGrad(image, dir, dDDx, dDDy);
}

#endif // textureGrad_h
