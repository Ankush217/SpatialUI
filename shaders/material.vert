#version 450

layout(push_constant) uniform PushConstants {
    mat4 model;
    mat4 view;
    mat4 projection;
    vec4 matProps0;
    vec4 matProps1;
    vec4 matProps2;
    vec4 matProps3;
} pc;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inColor;

layout(location = 0) out vec3 fragColor;
layout(location = 1) out vec3 fragWorldPos;
layout(location = 2) out vec3 fragNormal;
layout(location = 3) out vec2 fragUV;
layout(location = 4) out vec4 fragMatProps0;
layout(location = 5) out vec4 fragMatProps1;
layout(location = 6) out vec4 fragMatProps2;
layout(location = 7) out vec4 fragMatProps3;

void main() {
    vec4 worldPos = pc.model * vec4(inPosition, 1.0);
    gl_Position = pc.projection * pc.view * worldPos;

    fragColor = inColor;
    fragWorldPos = worldPos.xyz;

    // Derive normal from vertex color (face debug colors)
    vec3 n = vec3(0.0);
    if (inColor.r > 0.5 && inColor.g < 0.5 && inColor.b < 0.5) n = vec3(1, 0, 0);
    else if (inColor.r < 0.5 && inColor.g > 0.5 && inColor.b < 0.5) n = vec3(0, 1, 0);
    else if (inColor.r < 0.5 && inColor.g < 0.5 && inColor.b > 0.5) n = vec3(0, 0, 1);
    else if (inColor.r > 0.5 && inColor.g > 0.5 && inColor.b < 0.5) n = vec3(0, -1, 0);
    else if (inColor.r < 0.5 && inColor.g > 0.5 && inColor.b > 0.5) n = vec3(-1, 0, 0);
    else if (inColor.r > 0.5 && inColor.g < 0.5 && inColor.b > 0.5) n = vec3(0, 0, -1);
    fragNormal = mat3(pc.model) * n;

    fragUV = inPosition.xy * 0.5 + 0.5;

    fragMatProps0 = pc.matProps0;
    fragMatProps1 = pc.matProps1;
    fragMatProps2 = pc.matProps2;
    fragMatProps3 = pc.matProps3;
}
