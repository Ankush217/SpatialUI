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
    float metallic = fragMatProps1.r;
    float roughness = fragMatProps1.g;
    float specular = fragMatProps1.b;

    vec3 norm = normalize(fragNormal);
    vec3 lightDir = normalize(vec3(0.5, 1.0, 0.8));
    vec3 viewDir = normalize(-fragWorldPos);
    vec3 halfDir = normalize(lightDir + viewDir);

    float diff = max(dot(norm, lightDir), 0.0);
    float spec = pow(max(dot(norm, halfDir), 0.0), mix(8.0, 128.0, 1.0 - roughness));
    spec *= specular;

    float fresnel = pow(1.0 - max(dot(viewDir, norm), 0.0), 5.0);
    fresnel *= metallic;

    vec3 color = baseColor * diff;
    color += vec3(1.0) * spec * metallic;
    color += baseColor * fresnel * 0.5;

    vec3 reflDir = reflect(-viewDir, norm);
    float envReflect = max(reflDir.y, 0.0) * metallic * 0.2;
    color += vec3(envReflect) * baseColor;

    outColor = vec4(color, opacity);
}
