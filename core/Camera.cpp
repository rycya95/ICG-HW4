#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>
using namespace glm;
glm::mat4 cameraView(float t){
    struct Shot {float sec; vec3 eye, target;};
    // Identical keys hold the camera still for the reversal.
    const Shot shots[] = {
        {0,{-10,3,12},{-4,1.65,0}},
        {7,{-1,5,17},{0,3,-2}},
        {11,{4,3,11},{5,7,-5}},
        {14,{8,6,5},{8,11,-6}},
        {14.5,{8,6,5},{8,11,-6}},
        {15.2,{-1,4,17},{-3,3,0}},
        {18,{2,4,17},{2,3,0}},
        {19.45,{0,2,15},{0,10,0}},
        {19.9,{0,2,14},{0,6,0}},
        {20.14,{0,2,13},{0,2,0}},
        {23,{3,4,14},{0,1,0}},
        {30,{10,20,24},{0,0,-1}}};
    int i=1;
    while(i<11 && t>shots[i].sec) ++i;
    auto a=shots[i-1], b=shots[i];
    float u=smoothstep(a.sec,b.sec,t);
    vec3 eye=mix(a.eye,b.eye,u), aim=mix(a.target,b.target,u);
    for(int j=0;j<4;j++){
        float d=t-impacts[j];
        if(d>=0) aim+=vec3(cos(63*d),sin(82*d),0)*(j==3?1.05f:.32f)*exp(-3.6f*d);
    }
    return lookAt(eye,aim,vec3(0,1,0));
}
