#version 460
#extension GL_EXT_ray_tracing: require
#extension GL_GOOGLE_include_directive: require
#include "payload.h"
#include "sRGB.h"

layout(location = 0) rayPayloadInEXT Payload payload;

void main()
{
    payload.color = linear(vec3(0.35, 0.53, 0.7));
}
