#version 330 core

layout (points) in;
layout (line_strip, max_vertices = 12) out;

in VS_OUT {
    vec3 anchorPos;
} gs_in[];

out float vIntensity;
out float vDoom;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform float time;
uniform float doomFactor;

float hash(vec2 p)
{
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453123);
}

void main()
{
    vec3 base = gs_in[0].anchorPos;
    mat4 mvp = projection * view * model;
    vDoom = doomFactor;

    if (doomFactor < 0.5)
    {
        float t = fract(time * 2.5 + hash(base.xz));
        float sparkLen = 0.6 + t * 1.4;
        float angle = hash(base.xy) * 6.2831;
        vec3 dir = normalize(vec3(cos(angle), 1.2, sin(angle)));

        vIntensity = 1.0;
        gl_Position = mvp * vec4(base + dir * (t * 0.5), 1.0);
        EmitVertex();

        vIntensity = 0.2;
        gl_Position = mvp * vec4(base + dir * sparkLen, 1.0);
        EmitVertex();
        EndPrimitive();
    }
    else
    {
        float flicker = floor(time * 18.0);
        float seed = hash(vec2(base.x + base.z, flicker));
        if (seed < 0.35) return;

        int segments = 10;
        float topY = 12.0;

        for (int i = 0; i <= segments; ++i)
        {
            float frac = float(i) / float(segments);
            vec3 pos = mix(vec3(base.x, topY, base.z), base, frac);

            if (i > 0 && i < segments)
            {
                float jitterX = (hash(vec2(float(i) * 3.1, flicker + base.x)) - 0.5) * 1.4;
                float jitterZ = (hash(vec2(float(i) * 5.7, flicker + base.z)) - 0.5) * 1.0;
                pos.x += jitterX;
                pos.z += jitterZ;
            }

            vIntensity = mix(1.0, 0.75, frac);
            gl_Position = mvp * vec4(pos, 1.0);
            EmitVertex();
        }
        EndPrimitive();
    }
}