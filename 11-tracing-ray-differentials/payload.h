#include "differentials/payload.h"

struct Payload
{
    RayDifferentials rd;
    vec3 color;
    uint depth;
};
