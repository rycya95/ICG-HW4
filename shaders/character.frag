#version 330 core
in vec3 N, world;
in vec2 tex;
uniform vec3 tint;
uniform int mode;
uniform sampler2D texSampler;
uniform float doomFactor;
uniform vec3 wave[4]; // x, z, elapsed seconds
out vec4 color;
uniform float time;
uniform vec3 eye;
float hash21(vec2 p){
    vec3 v=fract(p.xyx*vec3(.1031,.1030,.0973));
    v+=dot(v,v.yzx+33.33);
    return fract((v.x+v.y)*v.z);
}
vec3 skyColor(){
    vec3 ray=normalize(world-eye);
    float horizon=exp(-4.6*abs(ray.y));
    vec3 night=mix(vec3(.018,.031,.114),vec3(.40,.26,.51),horizon);
    vec3 storm=mix(vec3(.004,.025,.047),vec3(.051,.24,.20),horizon);
    vec2 st=ray.xy*78.;
    vec2 cell=floor(st);
    float h=hash21(cell);
    float star=1.-smoothstep(.014,.16,length(fract(st)-.5));
    float twinkle=.68+.32*sin(time*2.+h*380.);
    return mix(night,storm,doomFactor)+star*step(.87,h)*twinkle*(1.-doomFactor*.87);
}
vec3 facade(){
    float id=tint.z;
    float dark=smoothstep(14.+hash21(vec2(id,7))*4.,20.5,time);
    vec2 tile=tex*tint.xy;
    vec2 pos=abs(fract(tile)-.5);
    vec2 aa=min(fwidth(tile)*.44,vec2(.23));
    vec2 mask=1.-smoothstep(vec2(.27,.23)-aa,vec2(.27,.23)+aa+.001,pos);
    float seed=hash21(floor(tile)+vec2(id*43.,id));
    float lit=step(.54+.42*dark,seed);
    vec3 lamp=mix(vec3(1,.67,.32),vec3(.42,.8,1),step(.76,seed));
    vec3 base=mix(vec3(.059,.085,.18),vec3(.018,.074,.082),doomFactor);
    if(id>=92.) {base+=vec3(.01,.09,.096);lamp=vec3(.5,.95,1.);}
    float face=.63+.37*abs(normalize(N).z);
    float windows=mask.x*mask.y*lit*(1.-step(.8,abs(normalize(N).y)));
    return face*(base+lamp*windows*(.53-.22*dark))*(id > 31. && id < 92. ? .64 : 1.);
}
// Jagged rays travel behind each wave front and remain etched in the floor.
vec3 fracture(vec3 col,vec3 hit,int i){
    float age=hit.z;
    if(age<=0.) return col;
    vec2 p=world.xz-hit.xy;
    float r=length(p);
    float extent=i==3?9.:3.5;
    if(r>extent || r>age*10. || r<.001) return col;
    float n=i==3?15.:8.;
    float a=atan(p.y,p.x)*n/6.2831853;
    float jag=.14*sin(r*4.+float(i))+.06*sin(r*12.)+.025*sin(r*25.);
    float distanceToLine=abs(fract(a+jag+.5)-.5)*r*6.2831853/n;
    float width=(i==3?.105:.06)*(1.-r/extent);
    float inner=1.-smoothstep(width,width+.029,distanceToLine);
    float glow=exp(-distanceToLine*8.)*(1.-r/extent);
    col=mix(col,vec3(.002,.012,.012),inner);
    return col+vec3(.14,1.,.55)*glow*(.59+.94*exp(-1.8*age));
}

void main(){
    if(mode==5){ color=vec4(skyColor(),1);return; }
    if(mode==6){ color=vec4(facade(),1);return; }
    float d=doomFactor;
    float light=.45+.65*max(dot(normalize(N),normalize(vec3(.5,1,.7))),0.);
    vec3 c=tint*light;
    if(mode==1) c=mix(tint,vec3(.48,.53,.51),d)*light;
    if(mode==2){
        vec4 texel=texture(texSampler,tex);
        float alpha=texel.a*clamp(tint.r,0.0,1.0);
        if(alpha<0.01) discard;
        color=vec4(texel.rgb,alpha);
        return;
    }

    if(mode==3) c=tint;
    if(mode==4){
        vec2 q=world.xz*.5;
        vec2 a=abs(fract(q-.5)-.5)/max(fwidth(q),vec2(.0001));
        float grid=1.-smoothstep(.25,1.2,min(a.x,a.y));
        c=mix(vec3(.094,.092,.18),vec3(.024,.08,.075),d)
          +mix(vec3(.57,.31,.09),vec3(.03,.27,.15),d)*grid;
        // Two expanding crests per hit, with a longer decay on the last one.
        for(int i=0;i<4;i++){
            c=fracture(c,wave[i],i);
            float age=wave[i].z;
            float duration=i==3?1.65:1.0;
            if(age<0.0 || age>duration) continue;
            float r=length(world.xz-wave[i].xy);
            float delta=r-age*(i==3?11.0:8.0);
            float width=i==3?.19:.11;
            float pulse=exp(-abs(delta)/width)+.48*exp(-abs(delta+1.0)/width);
            c+=vec3(.44,1.,.79)*(1.-smoothstep(.1,duration,age))*
               (pulse*2.4+.62*exp(-abs(delta)*.85));
        }
    }
    color=vec4(c,1);
}
