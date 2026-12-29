#version 330 core
layout(location=0) in vec3 pos;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 uv;
uniform mat4 model, view, projection;
out vec3 N, world;
out vec2 tex;
void main(){
    world=(model*vec4(pos,1)).xyz;
    N=transpose(inverse(mat3(model)))*normal;
    tex=uv;
    gl_Position=projection*view*vec4(world,1);
}
