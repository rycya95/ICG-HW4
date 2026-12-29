#version 330 core
in vec3 N, world;
in vec2 tex;
uniform vec3 tint;
uniform int mode;
uniform sampler2D texSampler;
uniform float doomFactor;
out vec4 color;
void main(){
    float d=doomFactor;
    float light=.45+.65*max(dot(normalize(N),normalize(vec3(.5,1,.7))),0.);
    vec3 c=tint*light;
    if(mode==1) c=mix(tint,vec3(.48,.53,.51),d)*light;
    if(mode==2) c=texture(texSampler,tex).rgb;
    if(mode==3) c=tint;
    if(mode==4){
        vec2 q=world.xz*.5;
        vec2 a=abs(fract(q-.5)-.5)/max(fwidth(q),vec2(.0001));
        float grid=1.-smoothstep(.25,1.2,min(a.x,a.y));
        c=mix(vec3(.094,.092,.18),vec3(.024,.08,.075),d)
          +mix(vec3(.57,.31,.09),vec3(.03,.27,.15),d)*grid;
    }
    color=vec4(c,1);
}
