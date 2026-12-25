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

#endif // utils_h
