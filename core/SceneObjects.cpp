#include "SceneObjects.h"
#include "Camera.h"
#include "Shader.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <fstream>
#include <random>
#include <vector>
#include <stdexcept>
#include <algorithm>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include <stb_image.h>

namespace {
using namespace glm;
struct Vertex {vec3 p,n={0,1,0};vec2 uv={0,0};};
struct Mesh {
    GLuint vao=0, buffer=0;
    int count=0;
    void upload(const std::vector<Vertex>& v){
        count=int(v.size());
        glGenVertexArrays(1,&vao);
        glBindVertexArray(vao);
        glGenBuffers(1,&buffer);
        glBindBuffer(GL_ARRAY_BUFFER,buffer);
        glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(Vertex),v.data(),GL_STATIC_DRAW);
        const size_t offset[]={0,offsetof(Vertex,n),offsetof(Vertex,uv)};
        for(int i=0;i<3;i++){
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i,i==2?2:3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offset[i]);
        }
    }
    void draw(GLenum type=GL_TRIANGLES,int number=-1,int first=0) const{
        glBindVertexArray(vao);
        glDrawArrays(type,first,number<0?count:number);
    }
};
Mesh box,ball,panel,nameplate,bars,paper,bolts;
std::vector<Vertex> chart;
int peak=0;
GLuint textures[5];
const vec3 hits[]={{-5,1,0},{4,1,-2},{2,1,2},{0,1,0}};
const vec3 gold(1,.71,.13),ink(.03,.025,.045);
Shader *actor,*stock,*confetti,*lightning,*meteor;
mat4 view,projection;
float clockSec,doom;
const mat4 I(1);

GLuint loadTexture(const char* path){
    int w,h,c;
    stbi_set_flip_vertically_on_load(true);
    auto p=stbi_load(path,&w,&h,&c,4);
    if(!p) throw std::runtime_error(std::string("Cannot load ")+path);
    GLuint id;
    glGenTextures(1,&id);
    glBindTexture(GL_TEXTURE_2D,id);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,p);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    stbi_image_free(p);
    return id;
}

void makeMeshes(){
    std::vector<Vertex> v;
    for(vec3 n: {vec3(0,0,1),vec3(0,0,-1),vec3(1,0,0),vec3(-1,0,0),vec3(0,1,0),vec3(0,-1,0)}){
        vec3 a=n.y==0?vec3(0,1,0):vec3(0,0,1), b=cross(a,n);
        for(int i:{0,1,3,0,3,2}){
            vec2 u(i%2,i/2);
            v.push_back({n*.5f+b*(u.x-.5f)+a*(u.y-.5f),n,u});
        }
        if(v.size()==6) panel.upload(v);
    }
    box.upload(v);
    // Keep the central text strip on a flat, unlit plane. The five
    // supplied textures remain unchanged; this UV crop is for meteors only.
    std::vector<Vertex> strip(v.begin(),v.begin()+6);
    for(auto& vertex:strip){
        vertex.p.z=0;
        vertex.uv.y=.31f+.38f*vertex.uv.y;
    }
    nameplate.upload(strip);
    v.clear();
    // Clockwise triangles compensate for meteor.geom's reversed cross product.
    auto point=[](int x,int y){
        float u=x/24.f,v=y/16.f,lon=(u-.5f)*two_pi<float>(),lat=(v-.5f)*pi<float>();
        vec3 n(sin(lon)*cos(lat),sin(lat),cos(lon)*cos(lat));
        return Vertex{n,n,vec2(clamp((u-.5f)*2.7f+.5f,0.f,1.f),v)};
    };
    for(int y=0;y<16;y++) for(int x=0;x<24;x++){
        auto a=point(x,y),b=point(x+1,y),c=point(x,y+1),d=point(x+1,y+1);
        if(y>0) v.insert(v.end(),{a,c,b});
        if(y<15) v.insert(v.end(),{b,c,d});
    }
    // Only sample rock above the lettering on the curved mesh.
    for(auto& vertex:v) vertex.uv.y=.70f+.29f*vertex.uv.y;
    ball.upload(v);
    v.clear();
    std::mt19937 rng(2026);
    std::uniform_real_distribution<float> r(-1,1);
    for(int i=0;i<310;i++) v.push_back({{12*r(rng),6+6*r(rng),5*r(rng)}});
    paper.upload(v);
    v.clear();
    for(auto p:hits) v.push_back({p});
    bolts.upload(v);

    std::ifstream file("assets/data/taiex_2026.txt");
    std::vector<float> data;
    for(float p;file>>p;) data.push_back(p);
    if(data.size()<3) throw std::runtime_error("Missing chart data. Run from the project folder.");
    peak=int(std::max_element(data.begin(),data.end())-data.begin());
    if(peak==0 || peak==int(data.size()-1)) throw std::runtime_error("Expected an interior peak");
    for(int i=0;i<int(data.size());i++)
        chart.push_back({{-12+24.f*i/(data.size()-1),12*(data[i]-28963)/21037,-6}});
    bars.upload(chart);
}
void bindPass(Shader& s){
    s.use();
    s.setMat4("view",view);
    s.setMat4("projection",projection);
    s.setMat4("model",I);
    s.setFloat("time",clockSec);
    s.setFloat("doomFactor",doom);
}
void part(const Mesh& m,mat4 base,vec3 pos,vec3 size,vec3 tint,int mode=0){
    actor->setMat4("model",scale(translate(base,pos),size));
    actor->setVec3("tint",tint);
    actor->setInt("mode",mode);
    m.draw();
}
void crowd(float t){
    for(int i=0;i<32;i++){
        float phase=i*2.4f;
        vec3 pos((i%8-3.5f)*2.05f+.32f*sin(phase),0,(i/8-1.5f)*2.15f);
        float run=clamp(t-15.f,0.f,7.f);
        float fall=smoothstep(20.f+.05f*i,21.f+.05f*i,t);
        float beat=5*t+.5f*pow(max(0.f,t-7),2.f)+phase;
        float stride=run*13+phase;
        float jump=abs(sin(beat))*.56f*(1-smoothstep(13.7f,14.f,t));
        pos+=normalize(vec3(pos.x,0,pos.z+sin(phase)))*run*(.43f+.13f*sin(phase));
        pos.y=jump+.14f*abs(sin(stride))*smoothstep(0.f,.2f,run)*(1-fall)+fall*.32f;
        mat4 root=translate(I,pos);
        root=rotate(root,.25f*sin(phase)+smoothstep(0.f,.4f,run)*.55f*sign(pos.x),vec3(0,1,0));
        root=rotate(root,fall*(-1.57f+.025f*sin(27*t+phase)),vec3(1,0,0));
        part(box,root,{0,.58,0},{.45,.53,.29},gold,1);
        part(ball,root,{0,1.11,0},vec3(.31),{1,.84,.48},1);
        part(box,root,{0,1.39,0},{.55,.12,.38},gold,1);
        for(int k=-1;k<=1;k++) part(box,root,{k*.21,1.5,0},{.1,.2,.22},gold,1);
        for(float k:{-1.f,1.f}){
            part(box,root,{k*.11,1.12,.29},{.05,.085,.045},ink);
            float swing=k*sin(stride)*smoothstep(0.f,.25f,run)*(1-fall);
            auto hip=rotate(translate(root,vec3(k*.13,.35,0)),swing,vec3(1,0,0));
            part(box,hip,{0,-.17,0},{.16,.34,.2},ink);
            auto arm=rotate(translate(root,vec3(k*.23,.75,0)),k*(2.42f-.34f*sin(beat)-doom*1.8f),vec3(0,0,1));
            arm=rotate(arm,-swing,vec3(1,0,0));
            part(box,arm,{0,-.24,0},{.13,.48,.15},gold,1);
        }
    }
}
} // namespace

void initScene(){
    static Shader a("shaders/character.vert","shaders/character.frag");
    static Shader b("shaders/kline.vert","shaders/kline.frag","shaders/kline.geom");
    static Shader c("shaders/confetti.vert","shaders/confetti.frag","shaders/confetti.geom");
    static Shader d("shaders/lightning.vert","shaders/lightning.frag","shaders/lightning.geom");
    static Shader e("shaders/meteor.vert","shaders/meteor.frag","shaders/meteor.geom");
    actor=&a; stock=&b; confetti=&c; lightning=&d; meteor=&e;
    for(auto s:{actor,stock,confetti,lightning,meteor}){
        GLint ok; glGetProgramiv(s->ID,GL_LINK_STATUS,&ok);
        if(!ok) throw std::runtime_error("Shader link failed. Check working directory and log.");
    }
    makeMeshes();
    int i=0;
    for(auto path:{"2303","2454","2308","2330","50000"})
        textures[i++]=loadTexture((std::string("assets/textures/")+path+".png").c_str());
    glEnable(GL_DEPTH_TEST);
}

void drawScene(float t,int w,int h){
    clockSec=t;
    doom=smoothstep(14.f,14.2f,t);
    view=cameraView(t);
    projection=perspective(radians(52.f),float(w)/h,.1f,110.f);
    glViewport(0,0,w,h);
    vec3 bg=mix(vec3(.055,.063,.16),vec3(.012,.045,.043),doom);
    glClearColor(bg.r,bg.g,bg.b,1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    bindPass(*actor);
    part(box,I,{0,-.12,0},{30,.24,20},gold,4);
    for(float x:{-14.f,14.f})part(box,I,{x,.04,0},{.08,.08,20},mix(gold,vec3(.1,.5,.32),doom),3);
    crowd(t);
    float peakX=chart[peak].p.x;
    if(t>=9.7f && t<14.5f){
        glBindTexture(GL_TEXTURE_2D,textures[4]);
        actor->setInt("texSampler",0);
        part(panel,I,{peakX,13.7,-6.6},{6,3,.1},gold,2);
        part(box,I,{peakX,12,-6.4},{8,.07,.08},gold,3);
    }
    // Reveal a prefix, keeping A's time uniform in real seconds.
    int shown=1+int(peak*min(t/14,1.f)+(bars.count-1-peak)*smoothstep(14.5f,19.f,t));
    shown=min(shown,bars.count);
    if(t<23){
        actor->setInt("mode",3);
        actor->setVec3("tint",mix(vec3(1,.73,.28),vec3(.23,1,.5),doom));
        actor->setMat4("model",scale(translate(I,vec3(0,.12,.3)),vec3(1,1-.45f*doom,1)));
        bars.draw(GL_LINE_STRIP,shown);
    }
    bindPass(*stock);
    if(t>=23) glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);
    bars.draw(GL_POINTS,shown);
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    bindPass(*confetti);
    paper.draw(GL_POINTS,int(paper.count*(1.f-.92f*smoothstep(8.f,12.f,t)*(1-doom))));
    bindPass(*lightning);
    if(t>=7 && t<14) bars.draw(GL_POINTS,min(12,shown),max(0,shown-12));
    if(t>=14.5f && t<21) bolts.draw(GL_POINTS);
    bindPass(*meteor);
    meteor->setInt("meteorTexture",0);
    int label=-1;
    vec3 center(0);
    for(int i=0;i<4;i++){
        float dt=t-impacts[i], duration=i==3?1.22f:(i==0?.78f:1.26f);
        if(dt < -duration || dt>2.6f) continue;
        float u=clamp(1+dt/duration,0.f,1.f);
        vec3 start=hits[i]+vec3(i%2?5:-5,19,-2);
        // Fast entry from above, then a slower readable approach.
        float travel=i==3 ? u*u : (u<.28f ? .53f*(u/.28f) : .53f+.47f*(u-.28f)/.72f);
        vec3 p=mix(start,hits[i],travel);
        if(dt<=0 && u>.13f){ label=i; center=p; }
        meteor->setMat4("model",scale(translate(I,p),vec3(i==3?2.75f:1.95f)));
        meteor->setFloat("explodeTime",max(dt,0.f));
        glBindTexture(GL_TEXTURE_2D,textures[i]);
        ball.draw();
    }
    // Draw last in normalized device coordinates so the name stays upright
    // and its size does not shrink with camera distance. Clamp to safe margins.
    if(label>=0){
        vec4 clip=projection*view*vec4(center,1);
        if(clip.w<=0) return;
        float aspect=float(w)/h;
        float sx=min(label==3?.53f:.42f,1.45f/aspect);
        float sy=sx*.38f*aspect;
        vec2 limit=vec2(.94f)-vec2(sx,sy)*.5f;
        vec2 loc=clamp(vec2(clip)/clip.w,-limit,limit);
        actor->use();
        actor->setMat4("view",I);
        actor->setMat4("projection",I);
        actor->setInt("texSampler",0);
        glBindTexture(GL_TEXTURE_2D,textures[label]);
        glDisable(GL_DEPTH_TEST);
        part(nameplate,I,vec3(loc,0),vec3(sx,sy,1),gold,2);
        glEnable(GL_DEPTH_TEST);
    }
}
