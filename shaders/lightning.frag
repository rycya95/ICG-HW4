#version 330 core

in float vIntensity;
in float vDoom;
out vec4 FragColor;

void main()
{
    vec3 goldSpark = vec3(1.00, 0.88, 0.35);
    vec3 greenBolt = vec3(0.25, 1.00, 0.45);
    vec3 color = mix(goldSpark, greenBolt, vDoom);

    FragColor = vec4(color * (0.6 + 0.6 * vIntensity), 1.0);
}