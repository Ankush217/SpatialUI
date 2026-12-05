#version 450

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec3 fragWorldPos;
layout(location = 2) in vec3 fragNormal;
layout(location = 3) in vec2 fragUV;
layout(location = 4) in vec4 fragMatProps0;
layout(location = 5) in vec4 fragMatProps1;

layout(location = 0) out vec4 outColor;

void main() {
    vec3 baseColor = fragMatProps0.rgb;
    float opacity = fragMatProps0.a;
    float shadowIntensity = fragMatProps1.r;
    float roughness = fragMatProps1.g;
    float matteLighting = fragMatProps1.b;

    vec3 norm = normalize(fragNormal);
    vec3 lightDir = normalize(vec3(0.5, 1.0, 0.8));

    float diff = max(dot(norm, lightDir), 0.0);
    diff = diff * (1.0 - roughness * 0.5) + matteLighting;

    vec3 color = baseColor * diff;

    vec3 viewDir = normalize(-fragWorldPos);
    float edge = 1.0 - max(dot(viewDir, norm), 0.0);
    color *= 1.0 - edge * shadowIntensity;

    float grain = fract(sin(dot(fragUV * 50.0, vec2(12.9898, 78.233))) * 43758.5453);
    color += grain * 0.02;

    outColor = vec4(color, opacity);
}
