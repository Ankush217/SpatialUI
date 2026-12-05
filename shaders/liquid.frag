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
    float refraction = fragMatProps1.r;
    float waveAmplitude = fragMatProps1.g;
    float waveFrequency = fragMatProps1.b;
    float time = fragMatProps1.a;

    float wave = sin(fragUV.x * waveFrequency + time * 2.0) *
                 cos(fragUV.y * waveFrequency * 0.7 + time * 1.5);
    wave *= waveAmplitude;

    vec2 distortedUV = fragUV + vec2(wave, wave * 0.5);
    float refractPattern = sin(distortedUV.x * 20.0) * cos(distortedUV.y * 20.0);

    vec3 norm = normalize(fragNormal);
    vec3 viewDir = normalize(-fragWorldPos);
    vec3 lightDir = normalize(vec3(0.5, 1.0, 0.8));
    float diff = max(dot(norm, lightDir), 0.0);
    float spec = pow(max(dot(normalize(lightDir + viewDir), norm), 0.0), 64.0);

    float caustic = sin(fragUV.x * 30.0 + time) * sin(fragUV.y * 30.0 - time * 0.7);
    caustic = abs(caustic) * 0.3;

    vec3 color = baseColor * diff;
    color += vec3(spec) * 0.5;
    color += vec3(caustic) * baseColor * 0.2;
    color += refractPattern * baseColor * 0.05;

    float fresnel = pow(1.0 - max(dot(viewDir, norm), 0.0), 3.0);
    color += fresnel * vec3(0.4, 0.6, 0.9) * refraction * 0.3;

    float alpha = opacity + fresnel * 0.2;
    outColor = vec4(color, alpha);
}
