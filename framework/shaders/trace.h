#ifndef trace_h
#define trace_h

void trace(accelerationStructureEXT topLevel,
    vec3 origin, vec3 direction,
    float tmin, float tmax)
{
    traceRayEXT(topLevel,
        gl_RayFlagsOpaqueEXT, // rayFlags
        0xFF, // cullMask
        0, // sbtRecordOffset
        0, // sbtRecordStride
        0, // missIndex
        origin,
        tmin,
        direction,
        tmax,
        0); // payload
}

#endif // trace_h
