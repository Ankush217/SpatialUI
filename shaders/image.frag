#version 450

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec3 fragWorldPos;
layout(location = 2) in vec3 fragNormal;
layout(location = 3) in vec2 fragUV;
layout(location = 4) in vec4 fragMatProps0;
layout(location = 5) in vec4 fragMatProps1;

layout(location = 0) out vec4 outColor;

void main() {
    vec3 tint = fragMatProps0.rgb;
    float opacity = fragMatProps0.a;
    vec2 uvScale = fragMatProps1.rg;
    vec2 uvOffset = fragMatProps1.ba;

    vec2 uv = fragUV * uvScale + uvOffset;
    float checker = mod(floor(uv.x * 8.0) + floor(uv.y * 8.0), 2.0);
    vec3 texColor = mix(vec3(0.2, 0.2, 0.3), vec3(0.4, 0.4, 0.5), checker);

    vec3 color = tint * texColor;
    outColor = vec4(color, opacity);
}
