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

void main() {
    vec3 baseColor = fragMatProps0.rgb;
    float opacity = fragMatProps0.a;
    float fresnelPower = fragMatProps1.r;
    float colorShift = fragMatProps1.g;
    float time = fragMatProps1.b;

    vec3 norm = normalize(fragNormal);
    vec3 viewDir = normalize(-fragWorldPos);

    float fresnel = pow(1.0 - max(dot(viewDir, norm), 0.0), fresnelPower);

    float scanline = sin(fragWorldPos.y * 40.0 + time * 2.0) * 0.5 + 0.5;
    scanline = smoothstep(0.3, 0.7, scanline);

    float n = hash(fragUV * 5.0 + time) * 0.15;

    float shift = fresnel * colorShift;
    vec3 holoColor = baseColor;
    holoColor.r += sin(shift * 3.14159) * 0.2;
    holoColor.g += sin(shift * 3.14159 + 2.094) * 0.2;
    holoColor.b += sin(shift * 3.14159 + 4.188) * 0.2;

    vec3 color = holoColor;
    color *= 0.5 + scanline * 0.5;
    color += vec3(n);

    color += fresnel * holoColor * 0.6;

    float alpha = opacity * (fresnel * 0.5 + 0.5);
    alpha = clamp(alpha + n * 0.1, 0.0, 1.0);

    outColor = vec4(color, alpha);
}
