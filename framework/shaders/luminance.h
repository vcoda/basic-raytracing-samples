#ifndef luminance_h
#define luminance_h

// https://www.w3.org/TR/WCAG21/relative-luminance.html
// For the sRGB colorspace, the relative luminance of a color is defined as:
float relativeLuminance(vec3 rgb)
{
    return dot(rgb, vec3(.2126, .7152, .0722));
}

#endif // luminance_h
