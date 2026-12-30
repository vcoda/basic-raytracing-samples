#ifndef primaryRay_h
#define primaryRay_h

#define NO_GL_BUILTINS
#include "differentials.h"

RayDifferentials eyeRayDifferentials(vec3 d, vec3 right, vec3 up,
    out vec3 D)
{
    float invLength = inversesqrt(dot(d, d));
    D = d * invLength;
    RayDifferentials rd;
    rd.dPdx = vec3(0);
    rd.dPdy = vec3(0);
    rd.dDdx = normalizeDifferential(D, right, invLength);
    rd.dDdy = normalizeDifferential(D, up, invLength);
    return rd;
}

RayDifferentials differentiatePrimaryRay(mat4 invViewProj,
    out vec3 D)
{
    vec2 fragPos = gl_LaunchIDEXT.xy + .5;
    vec2 step = 2./gl_LaunchSizeEXT.xy;
    vec2 p = fma(fragPos, step, vec2(-1));
    vec3 d = (invViewProj * vec4(p, 0, 1)).xyz;
    vec3 right = invViewProj[0].xyz * step.x;
    vec3 up = invViewProj[1].xyz * step.y;
    return eyeRayDifferentials(d, right, up, D);
}

#endif // primaryRay_h
