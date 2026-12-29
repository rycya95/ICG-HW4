#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;

out VS_OUT {
    float height;
    float xPos;
} vs_out;

void main()
{
    gl_Position = vec4(aPos, 1.0);
    vs_out.height = aPos.y;
    vs_out.xPos = aPos.x;
}