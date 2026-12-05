#version 450

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec3 fragWorldPos;
layout(location = 2) in vec3 fragNormal;
layout(location = 3) in vec2 fragUV;
layout(location = 4) in vec4 fragMatProps0;
layout(location = 5) in vec4 fragMatProps1;

layout(location = 0) out vec4 outColor;

void main() {
    float blurRadius = fragMatProps0.r;
    vec3 tint = fragMatProps0.gba;
    float opacity = fragMatProps1.r;
    float borderGlow = fragMatProps1.g;
    float roughness = fragMatProps1.b;
    float refraction = fragMatProps1.a;

    vec3 viewDir = normalize(-fragWorldPos);
    vec3 norm = normalize(fragNormal);
    float fresnel = pow(1.0 - max(dot(viewDir, norm), 0.0), 3.0);

    float noise = fract(sin(dot(fragUV, vec2(12.9898, 78.233))) * 43758.5453);

    vec3 color = tint;
    color += fresnel * vec3(0.8, 0.9, 1.0) * borderGlow;

    float refractOffset = sin(fragUV.y * 20.0 + noise) * refraction * 0.01;
    color += vec3(refractOffset) * 0.1;

    color = mix(color, vec3(0.5), roughness * 0.3);

    float alpha = opacity + fresnel * 0.3;
    outColor = vec4(color, alpha);
}
