#version 460 core
// Background + rays (HDR) + black hole, with tonemapping at the end
in vec2 vUv;

layout(binding = 0) uniform sampler2D uRays;
uniform vec2 uCenter;
uniform float uHalfHeight;
uniform vec2 uViewport;
uniform float uPixelScale;
uniform vec2 uHole;
uniform float uRs;
uniform float uCriticalHeight; // 0 = do not draw
uniform vec3 uSource;          // xy, and z = 1 if visible
uniform bool uGuides;

out vec4 fragColor;

const float TAU = 6.28318530718;

// 1 at the centre of the line and 0 outside; d in pixels
float line(float d, float width) { return 1.0 - smoothstep(width - 0.5, width + 0.5, abs(d)); }

float grid(vec2 p, float cell, float px)
{
    vec2 d = abs(fract(p / cell - 0.5) - 0.5) * cell / px;
    return max(line(d.x, 0.6), line(d.y, 0.6));
}

void main()
{
    float aspect = uViewport.x / uViewport.y;
    vec2 world = uCenter + (vUv * 2.0 - 1.0) * uHalfHeight * vec2(aspect, 1.0);
    float px = 2.0 * uHalfHeight / uViewport.y * uPixelScale;

    vec2 rel = world - uHole;
    float r = length(rel);

    vec3 color = mix(vec3(0.004, 0.005, 0.012), vec3(0.001, 0.001, 0.003),
                     smoothstep(0.0, 1.3, length(vUv - 0.5) * 1.6));

    if (uGuides) {
        float fade = smoothstep(40.0, 15.0, uHalfHeight);
        color += vec3(0.10, 0.16, 0.32) * (0.05 * fade * grid(rel, 1.0, px) + 0.10 * grid(rel, 5.0, px));
        if (uCriticalHeight > 0.0) {
            float dash = step(0.5, fract(rel.x * 2.0));
            color += vec3(0.9, 0.5, 0.2) * 0.12 * dash * line((abs(rel.y) - uCriticalHeight) / px, 0.6);
        }
    }

    color += texture(uRays, vUv).rgb;

    // Decorative halo: not physical emission, it just separates the hole from the background
    color += vec3(1.0, 0.45, 0.15) * 0.10 * exp(-max(r - uRs, 0.0) / (0.30 * uRs));

    if (uGuides) {
        float dash = step(0.4, fract(atan(rel.y, rel.x) / TAU * 48.0));
        color += vec3(1.0, 0.8, 0.45) * 0.35 * dash * line((r - 1.5 * uRs) / px, 0.7);
    }

    // Horizon: covers everything underneath
    color *= smoothstep(-0.7, 0.7, (r - uRs) / px);
    color += vec3(1.0, 0.55, 0.22) * 0.9 * line((r - uRs) / px, 1.0);

    if (uSource.z > 0.5) {
        float d = length(world - uSource.xy) / px;
        color += vec3(1.0, 0.95, 0.8) * (1.0 - smoothstep(4.0, 5.5, d) + line(d - 10.0, 0.8));
    }

    color = 1.0 - exp(-1.4 * color);
    fragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
