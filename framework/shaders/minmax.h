#ifndef minmax_h
#define minmax_h
 
#ifdef AMD_TRINARY_MINMAX
#extension GL_AMD_shader_trinary_minmax: require
#endif
 
float min3(vec3 v)
{
#ifdef AMD_TRINARY_MINMAX
    return min3(v.x, v.y, v.z);
#else
    return min(min(v.x, v.y), v.z);
#endif
}
 
float max3(vec3 v)
{
#ifdef AMD_TRINARY_MINMAX
    return max3(v.x, v.y, v.z);
#else
    return max(max(v.x, v.y), v.z);
#endif
}
 
float mid3(vec3 v)
{
#ifdef AMD_TRINARY_MINMAX
    return mid3(v.x, v.y, v.z);
#else
    return max(min(v.x, v.y), min(max(v.x, v.y), v.z));
#endif
}
 
#endif // minmax_h
