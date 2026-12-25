#ifndef utils_h
#define utils_h

float sqr(float x)
{
    return x * x;
}

float pow5(float x)
{
    float x2 = sqr(x);
    return sqr(x2) * x;
}

#endif // utils_h
