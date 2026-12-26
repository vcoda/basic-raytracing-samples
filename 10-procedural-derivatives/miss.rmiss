#version 460
#extension GL_EXT_ray_tracing: require
#extension GL_GOOGLE_include_directive: require
#include "payload.h"

layout(location = 0) rayPayloadInEXT Payload payload;

void main()
{
    payload.color = vec3(0);
}
