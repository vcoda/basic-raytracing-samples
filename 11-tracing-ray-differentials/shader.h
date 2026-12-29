#ifndef shader_h
#define shader_h

#define F_SCHLICK
#define D_BECKMANN
#define G_COOK_TORRANCE
#define FD_ASHIKHMIN_SHIRLEY
#include "brdf/cookTorrance.h"
#include "brdf/phong.h"
#include "differentials/differentials.h"
#include "differentials/textureGrad.h"
#include "payload.h"
#include "uniforms.h"
#include "sRGB.h"
#include "jacobians/normal.h"

layout(location = 0) rayPayloadInEXT Payload payload;

const vec3 aluminiumF0 = vec3(.913183, .921494, .924524);
const vec3 aliminiumAlbedo = vec3(230, 233, 235)/255.;

vec3 objectHitPoint()
{
    return fma(gl_ObjectRayDirectionEXT, gl_HitTEXT.xxx, gl_ObjectRayOriginEXT);
}

vec3 worldHitPoint()
{
    return fma(gl_WorldRayDirectionEXT, gl_HitTEXT.xxx, gl_WorldRayOriginEXT);
}

vec3 worldNormal(vec3 normal)
{
    return mat3(gl_WorldToObject3x4EXT) * normal;
}

vec3 calcCookTorranceLighting(vec3 N, vec3 V, float roughness)
{
    vec3 hitPos = worldHitPoint();
    vec3 L = normalize(light0.position - hitPos);
    // Diffuse + specular
    vec3 color = cookTorranceBRDF(N, L, V, aluminiumF0, vec3(1), aliminiumAlbedo,
        light0.diffuseColor, roughness);
    L = normalize(light1.position - hitPos);
    color += cookTorranceBRDF(N, L, V, aluminiumF0, vec3(1), aliminiumAlbedo,
        light1.diffuseColor, roughness);
    // Ambient
    float Rs = relativeLuminance(aluminiumF0);
    color += ashikhminShirleyAmbient(max(dot(N, V), 0), aliminiumAlbedo,
        light0.ambientColor + light1.ambientColor, Rs);
    return color;
}

void shade(vec3 normal, mat3 normalJ, float roughness)
{
    vec3 n = worldNormal(normal);
    vec3 N = normalize(n);
    vec3 V = -normalize(gl_WorldRayDirectionEXT);
    vec3 color = calcCookTorranceLighting(N, V, roughness);
    payload.color = color;
    if (payload.depth >= 2)
        return;

    // Calculate reflected ray
    vec3 hitPos = worldHitPoint();
    const float bias = .001;
    vec3 origin = fma(N, vec3(bias), hitPos);
    vec3 dir = reflect(gl_WorldRayDirectionEXT, N);

    // Calculate raflected ray differentials
    mat3 J = worldNormalJacobian(normalJ, N, n);
    reflectRayDifferentials(payload.rd, N, J, bias);

    // Trace reflected ray
    ++payload.depth;
    float tmin = 0, tmax = 100;
    traceRayEXT(topLevel,
        gl_RayFlagsOpaqueEXT,
        0xFF,
        0, // sbtRecordOffset
        0, // sbtRecordStride
        0, // missIndex
        origin.xyz, tmin,
        dir, tmax,
        0); // payload
    --payload.depth;

    // Mix local and reflected colors
    float NdV = clamp(dot(N, V), 0, 1);
    vec3 F = fresnelSchlick(aluminiumF0 * .8, NdV);
    payload.color = mix(color, payload.color, F);
}

void shadeGround(vec3 normal, vec2 uv, mat3x2 invJ)
{
    vec3 albedo;
    if (useFiltering)
        albedo = texture2DGrad(groundImage, uv, normal, payload.rd, invJ).rgb;
    else
        albedo = texture(groundImage, uv).rgb;
    vec3 hitPos = worldHitPoint();
    vec3 N = normalize(worldNormal(normal));
    vec3 L0 = normalize(light0.position - hitPos);
    vec3 L1 = normalize(light1.position - hitPos);
    payload.color = albedo * (max(dot(N, L0), 0) * light0.diffuseColor +
                              max(dot(N, L1), 0) * light1.diffuseColor);
}

#endif // shader_h
