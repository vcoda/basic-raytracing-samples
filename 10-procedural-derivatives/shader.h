#ifndef shader_h
#define shader_h

#include "brdf/phong.h"
#include "differentials/textureGrad.h"
#include "payload.h"
#include "uniforms.h"
#include "sRGB.h"

//#define DEBUG_MIPMAP

layout(location = 0) rayPayloadInEXT Payload payload;

vec3 objectHitPoint()
{
    return fma(gl_ObjectRayDirectionEXT, gl_HitTEXT.xxx, gl_ObjectRayOriginEXT);
}

vec3 worldHitPoint()
{
    return fma(gl_WorldRayDirectionEXT, gl_HitTEXT.xxx, gl_WorldRayOriginEXT);
}

vec4 sampleTexture(vec3 normal, vec2 uv, mat3x2 invJ, sampler2D image)
{
    if (useFiltering)
        return texture2DGrad(image, uv, normal, payload.rd, invJ);
    return texture(image, uv);
}

vec3 calcPhongLighting(vec3 normal, vec3 albedo)
{
    vec3 hitPos = worldHitPoint();
    vec4 viewPos = viewInv * vec4(0, 0, 0, 1);
    vec3 N = normalize(transpose(mat3(gl_WorldToObjectEXT)) * normal);
    vec3 V = normalize(viewPos.xyz - hitPos);
    vec3 Kd = linear(albedo);
    vec3 Ks = Kd, Ka = Kd * 0.04;
    float shininess = 16;
    vec3 L = normalize(light0.position - hitPos);
    vec3 color = phongBRDF(N, L, V,
        Ka, light0.ambientColor,
        Kd, light0.diffuseColor,
        Ks, light0.specularColor,
        shininess, 1);
    L = normalize(light1.position - hitPos);
    color += phongBRDF(N, L, V,
        Ka, light1.ambientColor,
        Kd, light1.diffuseColor,
        Ks, light1.specularColor,
        shininess, 1);
    return color;
}

void shade(vec3 normal, vec2 uv, mat3x2 invJ, sampler2D image)
{
#ifdef DEBUG_MIPMAP
    payload.color = sampleTexture(normal, uv, invJ, debugMipmap).rgb;
#else
    vec3 albedo = sampleTexture(normal, uv, invJ, image).rrr;
    payload.color = calcPhongLighting(normal, albedo);
#endif
}

#endif // shader_h
