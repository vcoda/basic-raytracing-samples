layout(set = 0, binding = 0) uniform accelerationStructureEXT topLevel;

layout(set = 0, binding = 1) uniform View {
    mat4x4 viewInv;
    mat4x4 projInv;
    mat4x4 viewProjInv;
};

layout(set = 0, binding = 2) uniform Primitives {
    float capsuleHalfHeight;
    float capsuleHeight;
    float capsuleRadius;
    float coneCapRadius;
    float roundedBoxCoreSize;
    float roundedBoxSquareRadius;
    float roundedConeBottomRadius;
    float roundedConeTopRadius;
    float torusMajorRadius;
    float torusMinorRadius;
};

struct LightSource
{
    vec3 position;
    vec3 ambientColor;
    vec3 diffuseColor;
    vec3 specularColor;
};

layout(set = 0, binding = 3) uniform LightSources {
    LightSource light0;
    LightSource light1;
};

layout(set = 0, binding = 4) uniform Parameters {
    bool useFiltering;
};

layout(set = 0, binding = 5) uniform sampler2D smallCheckerboard;
layout(set = 0, binding = 6) uniform sampler2D largeCheckerboard;
layout(set = 0, binding = 7) uniform sampler2D debugMipmap;

struct Vertex
{
    vec3 pos;
    float u;
    vec3 normal;
    float v;
};

layout(set = 0, binding = 8) readonly buffer Vertices {
    Vertex vertices[];
};

layout(set = 0, binding = 9) readonly buffer Indices {
    uint indices[];
};

layout(set = 1, binding = 0, rgb10_a2) uniform writeonly image2D backBuffer;
