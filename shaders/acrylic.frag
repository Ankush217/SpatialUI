#version 450

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec3 fragWorldPos;
layout(location = 2) in vec3 fragNormal;
layout(location = 3) in vec2 fragUV;
layout(location = 4) in vec4 fragMatProps0;
layout(location = 5) in vec4 fragMatProps1;

layout(location = 0) out vec4 outColor;

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = hash(i);
    float b = hash(i + vec2(1.0, 0.0));
    float c = hash(i + vec2(0.0, 1.0));
    float d = hash(i + vec2(1.0, 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

void main() {
    float opacity = fragMatProps0.r;
    float noiseScale = fragMatProps0.g;
    vec3 tint = fragMatProps0.gba;
    float blurAmount = fragMatProps1.r;

    float n = noise(fragUV * noiseScale * 100.0) * 0.15;
    float frost = noise(fragUV * blurAmount * 5.0) * 0.3;

    vec3 color = tint;
    color += vec3(n + frost) * 0.2;

    vec3 viewDir = normalize(-fragWorldPos);
    vec3 norm = normalize(fragNormal);
    float edge = 1.0 - abs(dot(viewDir, norm));
    color *= 1.0 - edge * 0.2;

    outColor = vec4(color, opacity);
}
