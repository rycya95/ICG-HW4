#version 330 core

in vec3 fragNormal;
out vec4 FragColor;

uniform float doomFactor;

void main()
{
    vec3 lightDir = normalize(vec3(0.4, 1.0, 0.6));
    float diff = max(dot(normalize(fragNormal), lightDir), 0.25);

    vec3 bullRed = vec3(0.95, 0.22, 0.18);
    vec3 bearGreen = vec3(0.10, 0.95, 0.35);
    vec3 baseColor = mix(bullRed, bearGreen, doomFactor);

    FragColor = vec4(baseColor * diff, 1.0);
}