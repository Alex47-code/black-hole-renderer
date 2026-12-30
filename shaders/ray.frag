#version 460 core
in vec3 vColor;
in float vLambda;
in float vSide;
flat in float vFocus;

uniform float uTime;        // how far the light front has travelled
uniform float uPulsePeriod; // distance between pulses
uniform float uPixelScale;
uniform float uGlow;

out vec4 fragColor;

void main()
{
    float behind = uTime - vLambda;
    if (behind < 0.0) discard;

    // Pulse with a soft front and exponential tail that runs along the ray again and again
    float phase = mod(behind, uPulsePeriod);
    float pulse = smoothstep(0.0, 0.6, phase) * exp(-0.8 * phase);

    float d = abs(vSide) / uPixelScale;
    float core = 1.0 - smoothstep(0.4, 1.5, d);
    float halo = exp(-d * d / 18.0);

    float light = core * (0.40 + 2.8 * pulse) + uGlow * halo * (0.02 + 0.8 * pulse);
    light *= smoothstep(0.0, 0.3, behind);
    fragColor = vec4(vColor * light * vFocus, 1.0);
}
