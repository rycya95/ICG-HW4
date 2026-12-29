#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <algorithm>
#include "core/SceneObjects.h"

int main(){
    glfwSetErrorCallback([](int,const char* s){std::cerr<<s<<'\n';});
    if(!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* w=glfwCreateWindow(1280,720,"Eve of 50,000 | R replay | Space pause",nullptr,nullptr);
    if(!w) {glfwTerminate();return 1;}
    glfwMakeContextCurrent(w);
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return 2;
    glfwSwapInterval(1);
    try {
        initScene();
        static double time=0;
        static bool paused=false;
        glfwSetKeyCallback(w,[](GLFWwindow* w,int key,int,int action,int){
            if(action!=GLFW_PRESS) return;
            if(key==GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w,true);
            if(key==GLFW_KEY_SPACE) paused=!paused;
            if(key==GLFW_KEY_R){time=0;paused=false;}
            if(key==GLFW_KEY_LEFT || key==GLFW_KEY_RIGHT){
                paused=true;
                time=std::clamp(time+(key==GLFW_KEY_LEFT?-0.5:0.5),0.,30.);
            }
        });
        double prev=glfwGetTime();
        while(!glfwWindowShouldClose(w)){
            double now=glfwGetTime();
            if(!paused) time=std::min(30.,time+now-prev);
            prev=now;
            int width,height;
            glfwGetFramebufferSize(w,&width,&height);
            if(width && height) drawScene(float(time),width,height);
            glfwSwapBuffers(w);
            glfwPollEvents();
        }
    }catch(const std::exception& e){
        std::cerr<<e.what()<<'\n';glfwTerminate();return 3;
    }
    glfwTerminate();
}
