#version 460
#extension GL_GOOGLE_include_directive: require
#include "common.h"
#include "brdf/phong.h"

void main()
{
    vec3 normal;
    vec2 texCoord;
    interpolate(normal, texCoord);

    // compute world-space normal, view and light vectors
    vec3 hitPos = gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT * gl_HitTEXT;
    vec4 viewPos = viewInv * vec4(0, 0, 0, 1);
    vec3 N = normalize(mat3(normalMatrices[gl_InstanceID]) * normal);
    vec3 L = normalize(lightPos - hitPos);
    vec3 V = normalize(viewPos.xyz - hitPos);

    // compute lighting
    vec3 albedo = texture(diffuseMap, texCoord).rgb;
    vec3 Kd = albedo;
    vec3 Ks = Kd, Ka = Kd * 0.05;
    vec3 Id = vec3(1);
    vec3 Is = Id, Ia = Id * 0.05;
    float shininess = 4;
    oColor = phongBRDF(N, L, V, Ka, Ia, Kd, Id, Ks, Is, shininess, 1);
}
