#include "SceneObjects.h"
#include "Camera.h"
#include "Shader.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <fstream>
#include <cstdio>
#include <cmath>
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
Mesh tier,box,ball,panel,nameplate,bars,paper,bolts;
std::vector<Vertex> chart;
int peak=0;
std::vector<float> prices;
GLuint textures[5];
GLuint taiexLabelTex = 0;
GLuint introTitleTex = 0;
GLuint outroTitleTex = 0;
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
    auto tapered=v;
    for(auto& vert:tapered){
        float flare=1.f+.39f*vert.p.y;
        vert.p.x*=flare;
        vert.p.z*=flare;
    }
    tier.upload(tapered);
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
    // Locate the real peak before styling the graph. Preserve the input file.
    peak=int(std::max_element(data.begin(),data.end())-data.begin());
    if(peak==0 || peak==int(data.size()-1)) throw std::runtime_error("Expected an interior peak");
    // Storyboard only: bridge short rebounds between consecutive record lows.
    // Both the bars and the ticker use these same display samples.
    const int last=int(data.size())-1;
    for(int i=peak;i<last;){
        int j=i+1;
        while(j<last && data[j]>=data[i]) ++j;
        float low=min(data[i],data[j]);
        for(int k=i+1;k<j;k++)
            data[k]=mix(data[i],low,float(k-i)/float(j-i));
        data[j]=low;
        i=j;
    }
    prices=data;
    for(int i=0;i<int(data.size());i++)
        chart.push_back({{-12+24.f*i/(data.size()-1),11.0f*(data[i]-28963)/21037,-6}});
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
// A distant two-layer skyline. Building parameters are fixed so replay,
// pausing and seeking never change the layout or the blackout order.
void skyline(float t){
    vec3 eye=inverse(view)[3];
    actor->setVec3("eye",eye);
    part(box,I,eye,vec3(116),vec3(0),5);
    part(box,I,{0,-.78f,-6},{86,1,65},{.019,.045,.057},3);
    for(int layer=0;layer<2;layer++){
        for(int j=-13;j<=13;j++){
            float id=float(j+15+layer*31);
            float x=j*3.15f+1.1f*layer;
            if(!layer && abs(x+12)<2.8f) continue;
            float z=-16.f-layer*10.f+1.6f*sin(4.7f*id);
            float ht=3.8f+layer*3.f+3.8f*(1+sin(13.9f*id));
            if(abs(x)<9) ht*=.58f;
            float width=2.4f+.58f*cos(id*4.3f);
            float damage=smoothstep(20.f+.07f*abs(x),23.5f+.07f*abs(x),t);
            float lean=damage*.31f*sin(id*3.73f);
            if(j%5==0) {ht*=1-.68f*damage;lean*=2.4f;}
            mat4 base=rotate(translate(I,{x,-.3f,z}),lean,vec3(0,0,1));
            // Pass window counts and a unique building seed through tint.
            part(box,base,{0,ht*.5f,0},{width,ht,2.7f},
                 {floor(width*2.9f),floor(ht*2.1f),id},6);
            if(j%3==0){
                part(box,base,{0,ht+.3f,0},{width*.65f,.6f,1.8f},{.048,.08,.12});
                part(box,base,{0,ht+.93f,0},{.06f,.7f,.06f},{.13,.17,.28});
            }
        }
    }
    // Eight flared modules, illuminated ledges and a tiered spire.
    mat4 tower=scale(translate(I,{-12.f,-.3f,-18.f}),vec3(.98f,1.0f,.98f));
    vec3 neon=mix(vec3(.26,.94,.96),vec3(.04,.24,.19),smoothstep(14.f,20.f,t));
    part(box,tower,{0,2,0},{3.2,4,3.2},{10,12,92},6);
    for(int k=0;k<8;k++){
        float y=4+1.35f*k;
        part(tier,tower,{0,y+.64f,0},{2.35f,1.3f,2.35f},{9,4,93.f+k},6);
        part(box,tower,{0,y+1.30f,0},{2.84f,.09f,2.84f},neon,3);
    }
    part(box,tower,{0,15.4f,0},{1.5f,1.2f,1.5f},{6,4,101},6);
    for(int k=0;k<3;k++){
        float r=1.15f-.35f*k;
        part(box,tower,{0,16.25f+.48f*k,0},{r,.48f,r},neon*.8f,3);
    }
    part(box,tower,{0,18.3f,0},{.11f,1.9f,.11f},neon,3);
    part(ball,tower,{0,19.3f,0},vec3(.112f),vec3(1,.21,.08)*(.7f+.3f*sin(t*5)),3);
}

// Low, drifting embers over the ruins. Absolute time drives both the
// settling motion and rotation. The original confetti becomes distant ash.
void embers(float t){
    if(t<=20) return;
    float age=t-20;
    for(int i=0;i<135;i++){
        float seed=i*2.39996f;
        float y=mod(i*.683f-age*(.33f+.15f*cos(seed)),7.f);
        vec3 pos(11*sin(seed)+.6f*sin(age+seed),y,7*cos(5.3f*seed)+.45f*age);
        float size=.04f*smoothstep(0.f,.85f,age)*smoothstep(0.f,.6f,min(y,7-y));
        if(size<.001f) continue;
        vec3 col=(i%5==0?vec3(1,.42,.13):vec3(.56,.76,.67));
        mat4 base=rotate(translate(I,pos),seed+age*1.6f,normalize(vec3(1,2,1)));
        part(box,base,vec3(0),vec3(size*1.8f,size*.52f,size),col,3);
    }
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
// Fixed-width 5x7 glyphs for a small texture. No platform fonts required.
GLuint ticker=0;
void drawIndex(float cursor,int w,int h){
    static const unsigned rows[][7]={
        {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
        {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
        {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
        {14,17,17,15,1,1,14},{31,4,4,4,4,4,4},{14,17,17,31,17,17,17},
        {14,4,4,4,4,4,14},{31,16,16,30,16,16,31},{17,17,10,4,10,17,17},
        {0,0,0,0,0,6,6},{0,0,0,0,6,6,4},{0,0,0,31,0,0,0}
    };
    const std::string keys="0123456789TAIEX.,";
    // Always display the newest visible bar, even on pause, replay or seek.
    int idx=clamp(int(cursor),0,bars.count-1);
    int shownWhole=clamp(int(std::lround(prices[idx])),0,99999);
    char value[32];
    std::snprintf(value, sizeof(value), "%05d", shownWhole);

    constexpr int W=196,H=21;
    using Pixel=u8vec4;
    Pixel pixels[H][W];
    Pixel accent=doom<.5f?Pixel(255,97,69,255):Pixel(68,255,160,255);
    for(auto& line:pixels) for(auto& p:line) p=Pixel(10,18,32,255);
    for(int y=0;y<H;y++) pixels[y][0]=pixels[y][1]=accent;
    auto print=[&](std::string text,int x,int y,int size,Pixel color){
        for(char ch:text){
            auto id=keys.find(ch);
            if(id==std::string::npos) continue;
            if(ch==',' || ch=='.') { x+=3*size; continue; }
            int offset=ch=='.'||ch==','?1:0;
            for(int r=0;r<7;r++) for(int col=offset;col<5;col++)
                if(rows[id][r]&(16>>col))
                    for(int a=0;a<size;a++) for(int b=0;b<size;b++){
                        int px=x+(col-offset)*size+a;
                        if(px<W) pixels[H-1-y-r*size-b][px]=color;
                    }
            x+=(offset?3:6)*size;
        }
    };
   
    int month=clamp(1+int(cursor*12.f/float(bars.count)),1,12);
    char dateStr[16];
    std::snprintf(dateStr,sizeof(dateStr),"2026.%02d",month);
    print(dateStr,42,7,1,Pixel(225,234,249,255));
    print(value,92,3,2,accent);
    if(!ticker) glGenTextures(1,&ticker);
    glBindTexture(GL_TEXTURE_2D,ticker);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    float zoom=max(1.f,floor(min(w/392.f,h/218.f)));
    float sx=2*W*zoom/w,sy=2*H*zoom/h;
    actor->setInt("texSampler",0);
    part(panel,I,{-0.96f+sx*.5f,.94f-sy*.5f,0},{sx,sy,.1f},gold,2);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D, taiexLabelTex);
    float lx = sx * (34.0f / float(W));
    float ly = sy * 0.58f;
    part(panel, I, {-0.96f + sx * (21.0f / float(W)), .94f - sy * .5f, 0}, {lx, ly, .1f}, gold, 2);
    glDisable(GL_BLEND);
}

// Evaluate the trajectory from absolute time so replay and seeking agree.
void impactEffects(float t,int w,int h,float cursor){
    bindPass(*actor);
    float flash=0;
    for(int i=0;i<4;i++){
        float age=t-impacts[i];
        if(age<0 || age>3) continue;
        bool boss=i==3;
        flash=max(flash,(boss?.66f:.29f)*exp(-age*10.f));
        std::mt19937 gen(2330+i);
        std::uniform_real_distribution<float> rand01(0,1);
        for(int k=0;k<(boss?160:54);k++){
            float angle=two_pi<float>()*rand01(gen);
            float speed=(2+rand01(gen)*5)*(boss?1.55f:1.f);
            float launch=(3+rand01(gen)*6)*(boss?1.65f:1.f);
            float size=.04f+.12f*rand01(gen);
            vec3 dir(cos(angle),0,sin(angle));
            vec3 p=hits[i]+dir*speed*age;
            p.y+=launch*age-6.f*age*age;
            if(p.y<0) continue;
            mat4 m=rotate(translate(I,p),angle+age*speed,vec3(-dir.z,0,dir.x));
            vec3 hot=k%3==0?vec3(1,.64,.15):vec3(.31,1,.68);
            part(box,m,vec3(0),vec3(size,size*2.3f,size*.62f),
                 mix(hot,vec3(.07,.13,.14),smoothstep(.3f,1.9f,age)),3);
        }
    }
    actor->setMat4("view",I);
    actor->setMat4("projection",I);
    glDisable(GL_DEPTH_TEST);
    if(flash>.001f){
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE,GL_ONE);
        part(panel,I,vec3(0),{2,2,.1f},vec3(.82,1,.87)*flash,3);
        glDisable(GL_BLEND);
        glBlendFunc(GL_ONE,GL_ZERO);
    }
    drawIndex(cursor,w,h);
    glEnable(GL_DEPTH_TEST);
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
    taiexLabelTex = loadTexture("assets/textures/taiex_label.png");
    introTitleTex = loadTexture("assets/textures/intro_title.png");
    outroTitleTex = loadTexture("assets/textures/outro_title.png");
    glEnable(GL_DEPTH_TEST);
}

// Hold the unmodified high throughout the red-to-green transition.
// Four descending bars land on the four impacts. Keep the 24.5 s ending.
static float marketCursor(float t,int top,int count){
    const int last=count-1;
    const int steps=min(4,last-top-1);
    if(t<14.f) return top*(t/14.f);
    if(t<=14.5f) return float(top);
    float prev=14.5f;
    for(int i=0;i<4;i++){
        if(t<impacts[i])
            return top+steps*(i+(t-prev)/(impacts[i]-prev))/4.f;
        prev=impacts[i];
    }
    if(t>=24.5f) return float(last);
    float u=(t-impacts[3])/(24.5f-impacts[3]);
    return min(float(last)-.0001f,mix(float(top+steps),float(last),u*u*(3.f-2.f*u)));
}

void drawScene(float t,int w,int h){
    clockSec=t;
    doom=smoothstep(14.f,14.2f,t);
    view=cameraView(t);
    float peakX=chart[peak].p.x;
    projection=perspective(radians(52.f),float(w)/h,.1f,110.f);

        glViewport(0,0,w,h);
    vec3 bg=mix(vec3(.055,.063,.16),vec3(.012,.045,.043),doom);
    glClearColor(bg.r,bg.g,bg.b,1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    bindPass(*actor);
    for(int i=0;i<4;i++){
        actor->setVec3("wave["+std::to_string(i)+"]",vec3(hits[i].x,hits[i].z,t-impacts[i]));
    }
    skyline(t);
    part(box,I,{0,-.12,0},{30,.24,20},gold,4);
    for(float x:{-14.f,14.f})part(box,I,{x,.04,0},{.08,.08,20},mix(gold,vec3(.1,.5,.32),doom),3);
    crowd(t);
    embers(t);

    if(t>=9.7f && t<14.5f){
        float fade=smoothstep(9.7f,10.7f,t);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glBindTexture(GL_TEXTURE_2D,textures[4]);
        actor->setInt("texSampler",0);
        part(panel,I,{peakX,13.7,-6.6},{6.f*(0.7f+0.3f*fade),3.f*(0.7f+0.3f*fade),.1f},gold*fade,2);
        part(box,I,{peakX,12,-6.4},{8.f*fade,.07f,.08f},gold*fade,3);
        glDisable(GL_BLEND);
    }
    float cursor=marketCursor(t,peak,bars.count);
    int shown=1+int(cursor);
    shown=min(shown,bars.count);
    if(t<23){
        actor->setInt("mode",3);
        actor->setVec3("tint",mix(vec3(1,.73,.28),vec3(.23,1,.5),doom));
         actor->setMat4("model",translate(I,vec3(0,.12,.3)));
        bars.draw(GL_LINE_STRIP,shown);
    }
    
    bindPass(*stock);
    stock->setFloat("doomFactor", doom);
    stock->setFloat("peakX", peakX);
    stock->setFloat("postDrop", 0.f); // Already shaped in the shared price series.
    bars.draw(GL_POINTS, shown);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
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
    impactEffects(t,w,h,cursor);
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
    if(t < 2.2f && introTitleTex){
        float fadeIn = smoothstep(0.0f, 0.25f, t);
        float fadeOut = 1.0f - smoothstep(1.4f, 2.2f, t);
        float alpha = fadeIn * fadeOut;
        if(alpha > 0.01f){
            float zoom = mix(0.85f, 1.35f, smoothstep(0.0f, 1.2f, t));
            float scaleX = 1.45f * zoom;
            float scaleY = 0.36f * zoom;
            actor->use();
            actor->setMat4("view", I);
            actor->setMat4("projection", I);
            actor->setInt("texSampler", 0);
            glDisable(GL_DEPTH_TEST);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glBindTexture(GL_TEXTURE_2D, introTitleTex);
            part(nameplate, I, vec3(0.f, 0.28f, 0.f), vec3(scaleX, scaleY, 1.f), vec3(alpha), 2);
            glDisable(GL_BLEND);
            glEnable(GL_DEPTH_TEST);
        }
    }
    if(t >= 23.0f && outroTitleTex){
        float alpha = smoothstep(23.0f, 24.5f, t);
        if(alpha > 0.01f){
            float progress = min((t - 23.0f) / 3.0f, 1.0f);
            float zoom = 0.95f + 0.12f * progress;
            float scaleX = 1.35f * zoom;
            float scaleY = 0.3375f * zoom;
            float posY = 0.0f + 0.08f * progress;

            actor->use();
            actor->setMat4("view", I);
            actor->setMat4("projection", I);
            actor->setInt("texSampler", 0);
            glDisable(GL_DEPTH_TEST);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glBindTexture(GL_TEXTURE_2D, outroTitleTex);
            part(nameplate, I, vec3(0.f, posY, 0.f), vec3(scaleX, scaleY, 1.f), vec3(alpha), 2);
            glDisable(GL_BLEND);
            glEnable(GL_DEPTH_TEST);
        }
    }
}
