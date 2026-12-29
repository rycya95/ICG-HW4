#version 330 core

layout (triangles) in;
layout (triangle_strip, max_vertices = 3) out;

in VS_OUT {
    vec2 texCoords;
    vec3 normal;
} gs_in[];

out vec2 TexCoords;
out vec3 fragNormal;
out float vExplode;

uniform mat4 view;
uniform mat4 projection;
uniform float explodeTime;

vec3 GetNormal()
{
    vec3 a = vec3(gl_in[0].gl_Position) - vec3(gl_in[1].gl_Position);
    vec3 b = vec3(gl_in[2].gl_Position) - vec3(gl_in[1].gl_Position);
    return normalize(cross(a, b));
}

vec4 explode(vec4 position, vec3 normal, float t)
{
    float speed = 4.2;
    float gravity = 5.5;
    vec3 direction = normal * (speed * t);
    direction.y -= 0.5 * gravity * t * t;
    return position + vec4(direction, 0.0);
}

void main()
{
    float t = max(explodeTime, 0.0);
    vec3 faceNormal = GetNormal();
    mat4 vp = projection * view;

    for (int i = 0; i < 3; ++i)
    {
        vec4 worldPos = explode(gl_in[i].gl_Position, faceNormal, t);
        gl_Position = vp * worldPos;
        TexCoords = gs_in[i].texCoords;
        fragNormal = normalize(gs_in[i].normal);
        vExplode = clamp(t * 0.8, 0.0, 1.0);
        EmitVertex();
    }
    EndPrimitive();
}