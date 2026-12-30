#version 460 core
// Bloom, exposición y paso de HDR a pantalla
in vec2 vUv;
layout(binding = 0) uniform sampler2D uScene;
layout(binding = 1) uniform sampler2D uBloom;
uniform float uExposure;
uniform float uBloomStrength;
out vec4 fragColor;

// Aproximación de Narkowicz a la curva ACES
vec3 aces(vec3 x) { return clamp(x * (2.51 * x + 0.03) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0); }

void main()
{
    vec3 color = texture(uScene, vUv).rgb + uBloomStrength * 0.2 * textureLod(uBloom, vUv, 0.0).rgb;
    color *= uExposure * (1.0 - 0.35 * smoothstep(0.35, 0.95, length(vUv - 0.5)));
    color = pow(aces(color), vec3(1.0 / 2.2));
    // Un poco de ruido evita bandas en los degradados oscuros
    float dither = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
    fragColor = vec4(color + (dither - 0.5) / 255.0, 1.0);
}
