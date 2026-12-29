#version 330 core

layout (points) in;
layout (triangle_strip, max_vertices = 3) out;

in VS_OUT {
    vec3 seedPos;
} gs_in[];

out float vTint;
out float vDoom;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform float time;
uniform float doomFactor;

float hash(vec3 p)
{
    return fract(sin(dot(p, vec3(12.9898, 78.233, 37.719))) * 43758.5453);
}

void main()
{
    vec3 seed = gs_in[0].seedPos;
    float rnd = hash(seed);

    
    float fallSpeed = mix(1.2 + rnd * 1.4, 4.5 + rnd * 2.0, doomFactor);
    float maxH = 12.0;
    vec3 center = seed;
    center.y = mod(seed.y - time * fallSpeed, maxH);
    center.x += sin(time * 2.2 + rnd * 6.2831) * 0.45;
    center.z += cos(time * 1.8 + rnd * 6.2831) * 0.35;

   
    float angle = time * (2.5 + rnd * 4.0) + rnd * 6.2831;
    float c = cos(angle);
    float s = sin(angle);

    float size = mix(0.18 + rnd * 0.12, 0.08, doomFactor);

    vec3 local[3];
    local[0] = vec3( 0.0,   size,  0.0);
    local[1] = vec3(-size, -size,  0.0);
    local[2] = vec3( size, -size,  0.0);

    mat4 mvp = projection * view * model;
    vTint = rnd;
    vDoom = doomFactor;

    for (int i = 0; i < 3; ++i)
    {
        vec3 p = local[i];
        vec3 rotated = vec3(
            p.x * c + p.z * s,
            p.y * cos(angle * 0.7),
            -p.x * s + p.z * c
        );
        gl_Position = mvp * vec4(center + rotated, 1.0);
        EmitVertex();
    }
    EndPrimitive();
}