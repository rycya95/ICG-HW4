#version 330 core

layout (points) in;
layout (triangle_strip, max_vertices = 24) out;

in VS_OUT {
    float height;
    float xPos;
} gs_in[];

out vec3 fragNormal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform float time;
uniform float doomFactor;
uniform float peakX;
uniform float postDrop;

void emitFace(vec3 p0, vec3 p1, vec3 p2, vec3 p3, vec3 normal)
{
    mat4 mvp = projection * view * model;
    fragNormal = mat3(transpose(inverse(model))) * normal;

    gl_Position = mvp * vec4(p0, 1.0); EmitVertex();
    gl_Position = mvp * vec4(p1, 1.0); EmitVertex();
    gl_Position = mvp * vec4(p2, 1.0); EmitVertex();
    gl_Position = mvp * vec4(p3, 1.0); EmitVertex();
    EndPrimitive();
}

void main()
{
    vec3 base = gl_in[0].gl_Position.xyz;
    float halfW = 0.25;

    
    float appearStart = gs_in[0].xPos * 0.25;
    float grow = clamp((time - appearStart) * 1.5, 0.0, 1.0);
    if (grow <= 0.01) return;

    float distAfter = max(0.0, gs_in[0].xPos - peakX);
    float ridgeSlope = mix(1.0, 0.92, smoothstep(0.0, 12.0, distAfter));
    float collapse = mix(1.0, ridgeSlope, postDrop);
    float h = max(gs_in[0].height * grow * collapse, 0.05);



    vec3 b0 = vec3(base.x - halfW, 0.0, base.z + halfW);
    vec3 b1 = vec3(base.x + halfW, 0.0, base.z + halfW);
    vec3 b2 = vec3(base.x + halfW, 0.0, base.z - halfW);
    vec3 b3 = vec3(base.x - halfW, 0.0, base.z - halfW);

    vec3 t0 = vec3(base.x - halfW, h, base.z + halfW);
    vec3 t1 = vec3(base.x + halfW, h, base.z + halfW);
    vec3 t2 = vec3(base.x + halfW, h, base.z - halfW);
    vec3 t3 = vec3(base.x - halfW, h, base.z - halfW);

    emitFace(b0, b1, t0, t1, vec3( 0.0,  0.0,  1.0)); // 前
    emitFace(b1, b2, t1, t2, vec3( 1.0,  0.0,  0.0)); // 右
    emitFace(b2, b3, t2, t3, vec3( 0.0,  0.0, -1.0)); // 後
    emitFace(b3, b0, t3, t0, vec3(-1.0,  0.0,  0.0)); // 左
    emitFace(t0, t1, t3, t2, vec3( 0.0,  1.0,  0.0)); // 頂
    emitFace(b3, b2, b0, b1, vec3( 0.0, -1.0,  0.0)); // 底
}