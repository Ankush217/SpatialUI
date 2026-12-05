#version 450

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec3 fragWorldPos;
layout(location = 2) in vec3 fragNormal;
layout(location = 3) in vec2 fragUV;
layout(location = 4) in vec4 fragMatProps0;
layout(location = 5) in vec4 fragMatProps1;

layout(location = 0) out vec4 outColor;

void main() {
    vec3 emission = fragMatProps0.rgb;
    float opacity = fragMatProps0.a;
    float glowIntensity = fragMatProps1.r;
    float bloomIntensity = fragMatProps1.g;

    vec3 norm = normalize(fragNormal);
    vec3 viewDir = normalize(-fragWorldPos);

    float fresnel = pow(1.0 - max(dot(viewDir, norm), 0.0), 2.0);

    vec3 color = emission * glowIntensity;
    color += emission * fresnel * bloomIntensity;

    float pulse = sin(fragUV.x * 10.0 + fragUV.y * 5.0) * 0.5 + 0.5;
    color *= 0.8 + pulse * 0.2;

    color *= 2.0;

    float alpha = opacity + fresnel * 0.4;
    outColor = vec4(color, min(alpha, 1.0));
}
