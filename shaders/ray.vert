#version 460 core
// Each ray is a triangle strip with its width in pixels. No attributes:
// points are read from an SSBO and each one generates two vertices.

struct Point {
    vec2 position;
    float lambda;
    int ray;
};
layout(std430, binding = 0) readonly buffer Points { Point points[]; };
layout(std430, binding = 1) readonly buffer Colors { vec4 colors[]; };

uniform vec2 uCenter;
uniform float uHalfHeight;
uniform vec2 uViewport;
uniform float uExtent; // half width of the strip in pixels
uniform int uHovered;

out vec3 vColor;
out float vLambda;
out float vSide;
flat out float vFocus;

void main()
{
    int i = gl_VertexID / 2;
    float side = (gl_VertexID & 1) == 0 ? -1.0 : 1.0;
    Point p = points[i];

    vec2 a = p.position, b = p.position;
    if (i > 0 && points[i - 1].ray == p.ray) a = points[i - 1].position;
    if (i + 1 < points.length() && points[i + 1].ray == p.ray) b = points[i + 1].position;
    vec2 tangent = b - a;
    float len = length(tangent);
    tangent = len > 0.0 ? tangent / len : vec2(1.0, 0.0);
    vec2 normal = vec2(-tangent.y, tangent.x);

    float aspect = uViewport.x / uViewport.y;
    vec2 ndc = (p.position - uCenter) / (uHalfHeight * vec2(aspect, 1.0));
    ndc += normal * side * uExtent * 2.0 / uViewport;

    gl_Position = vec4(ndc, 0.0, 1.0);
    vColor = colors[p.ray].rgb;
    vLambda = p.lambda;
    vSide = side * uExtent;
    vFocus = uHovered < 0 ? 1.0 : (uHovered == p.ray ? 2.5 : 0.35);
}
