// DW.87 PR2/PR3 smoke: FBO 640x360, OFF/ON fieldLineV2. Modelo declarado, no PASS.
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cstdio>
#include <vector>
#include <string>
#include <chrono>
#include <cstring>
#include "Ionosphere/MagnetosphereLayer.h"

static int g_fail=0;
static void check(const char* n,bool ok){ std::printf("  %s %s\n", ok?"[OK]":"[FAIL]", n); if(!ok) ++g_fail; }

static constexpr int W=640,H=360;
static GLuint gFbo=0,gTex=0,gRbo=0;
static std::string hashBytes(const unsigned char* d,size_t n){
    // simple FNV-1a 64 for smoke identity (not crypto; deterministic)
    unsigned long long h=1469598103934665603ULL;
    for(size_t i=0;i<n;++i){ h^=d[i]; h*=1099511628211ULL; }
    char buf[32]; std::snprintf(buf,sizeof(buf),"%016llx",(unsigned long long)h); return std::string(buf);
}
static std::string readFrame(){
    std::vector<unsigned char> px((size_t)W*H*4);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,gFbo);
    glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
    glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
    return hashBytes(px.data(), px.size());
}

int main(){
    if(!glfwInit()){ std::printf("NO MEDIBLE: glfwInit\n"); return 77; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,0);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    GLFWwindow* win=glfwCreateWindow(W,H,"dw87",nullptr,nullptr);
    if(!win){ glfwTerminate(); std::printf("NO MEDIBLE: window\n"); return 77; }
    glfwMakeContextCurrent(win);
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){ glfwDestroyWindow(win); glfwTerminate(); std::printf("NO MEDIBLE: glad\n"); return 77; }
    const char* ver=(const char*)glGetString(GL_VERSION);
    int maj=0,min=0; if(ver) std::sscanf(ver,"%d.%d",&maj,&min);
    std::printf("GL %s\n", ver?ver:"?");
    if(maj<4){ glfwDestroyWindow(win); glfwTerminate(); std::printf("NO MEDIBLE: GL<4\n"); return 77; }

    glGenFramebuffers(1,&gFbo); glBindFramebuffer(GL_FRAMEBUFFER,gFbo);
    glGenTextures(1,&gTex); glBindTexture(GL_TEXTURE_2D,gTex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,gTex,0);
    glGenRenderbuffers(1,&gRbo); glBindRenderbuffer(GL_RENDERBUFFER,gRbo);
    glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,W,H);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,gRbo);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){ std::printf("NO MEDIBLE: FBO\n"); return 77; }

    glm::mat4 proj = glm::perspective(glm::radians(45.0f),(float)W/H,0.1f,200.0f);
    glm::mat4 view = glm::lookAt(glm::vec3(0,0,25), glm::vec3(0,0,0), glm::vec3(0,1,0));

    MagnetosphereLayer layer;
    layer.init();
    layer.setVisible(true);
    layer.setSolarWind(400.0f,5.0f,-5.0f);
    layer.setSunDirection(glm::vec3(1,0,0));
    layer.setFieldLineV2(false);
    layer.update();

    auto renderHash = [&]()->std::string{
        glBindFramebuffer(GL_FRAMEBUFFER,gFbo);
        glViewport(0,0,W,H);
        glClearColor(0,0,0,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST); glDepthMask(GL_FALSE);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE);
        layer.render(view,proj);
        glDepthMask(GL_TRUE);
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        return readFrame();
    };

    std::string off1=renderHash(), off2=renderHash(), off3=renderHash();
    int v2Off = layer.fieldLineV2Count();
    std::printf("OFF hashes %s %s %s v2Count=%d\n", off1.c_str(),off2.c_str(),off3.c_str(),v2Off);

    layer.setFieldLineV2(true);
    layer.update();
    std::string on1=renderHash(), on2=renderHash(), on3=renderHash();
    int v2On = layer.fieldLineV2Count();
    int v2Closed = layer.fieldLineV2ClosedCount();
    int v2Sep = layer.fieldLineV2SepCount();
    std::printf("ON  hashes %s %s %s v2Count=%d closed=%d sep=%d\n", on1.c_str(),on2.c_str(),on3.c_str(),v2On,v2Closed,v2Sep);

    check("OFF deterministic", off1==off2 && off2==off3);
    check("ON deterministic", on1==on2 && on2==on3);
    check("OFF v2Count==0", v2Off==0);
    check("ON v2Count>0", v2On>0);
    check("ON differs from OFF (overlay real)", on1!=off1);
    check("PR3: >=1 closed line (model)", v2Closed >= 1);
    check("PR3: >=1 separatrix-like line (model)", v2Sep >= 1);

    layer.destroy();
    glDeleteFramebuffers(1,&gFbo); glDeleteTextures(1,&gTex); glDeleteRenderbuffers(1,&gRbo);
    glfwDestroyWindow(win); glfwTerminate();
    if(g_fail==0){ std::printf("ALL OK\n"); return 0; }
    std::printf("%d FAIL\n", g_fail); return 1;
}
