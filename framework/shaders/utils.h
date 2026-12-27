#ifndef utils_h
#define utils_h

float sqr(float x) { return x * x; }
vec2 sqr(vec2 x) { return x * x; }
vec3 sqr(vec3 x) { return x * x; }
vec4 sqr(vec4 x) { return x * x; }
float cube(float x) { return x * x * x; }
vec2 cube(vec2 x) { return x * x * x; }
vec3 cube(vec3 x) { return x * x * x; }
vec4 cube(vec4 x) { return x * x * x; }

float pow5(float x)
{
    float x2 = sqr(x);
    return sqr(x2) * x;
}

float bisign(float x)
{
    return x < 0 ? -1 : 1;
}

vec2 bisign(vec2 v)
{
    return mix(vec2(-1), vec2(1), greaterThanEqual(v, vec2(0)));
}

vec3 bisign(vec3 v)
{
    return mix(vec3(-1), vec3(1), greaterThanEqual(v, vec3(0)));
}

vec4 bisign(vec4 v)
{
    return mix(vec4(-1), vec4(1), greaterThanEqual(v, vec4(0)));
}

#endif // utils_h
