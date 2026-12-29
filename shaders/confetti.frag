#version 330 core

in float vTint;
in float vDoom;
out vec4 FragColor;

void main()
{
    vec3 gold = vec3(1.00, 0.84, 0.25);
    vec3 warmRed = vec3(0.95, 0.35, 0.20);
    vec3 partyColor = mix(gold, warmRed, step(0.75, vTint));

    vec3 ashGreen = vec3(0.22, 0.32, 0.24);
    vec3 finalColor = mix(partyColor, ashGreen, vDoom);

    FragColor = vec4(finalColor, 1.0);
}