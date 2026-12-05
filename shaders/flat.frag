#version 450

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec3 fragWorldPos;
layout(location = 2) in vec3 fragNormal;
layout(location = 3) in vec2 fragUV;
layout(location = 4) in vec4 fragMatProps0;

layout(location = 0) out vec4 outColor;

void main() {
    vec3 baseColor = fragMatProps0.rgb;
    float opacity = fragMatProps0.a;
    vec3 color = (length(baseColor) < 0.01) ? fragColor : baseColor;
    float alpha = (opacity < 0.001) ? 1.0 : opacity;
    outColor = vec4(color, alpha);
}
