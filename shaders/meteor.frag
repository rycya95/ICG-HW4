#version 330 core

in vec2 TexCoords;
in vec3 fragNormal;
in float vExplode;

out vec4 FragColor;

uniform sampler2D meteorTexture;
uniform float doomFactor;

void main()
{
    vec3 texColor = texture(meteorTexture, TexCoords).rgb;
    vec3 lightDir = normalize(vec3(0.4, 1.0, 0.6));
    float diff = max(dot(normalize(fragNormal), lightDir), 0.3);

    vec3 baseColor = texColor * diff;
    vec3 emberColor = mix(vec3(1.0, 0.42, 0.12), vec3(0.20, 0.95, 0.40), doomFactor);
    vec3 finalColor = mix(baseColor, emberColor, vExplode * 0.75);

    FragColor = vec4(finalColor, 1.0);
}