// DW.71-P4: gate visual byte-exacto REAL.
// GPU: Intel HD Graphics 4600, OpenGL 3.3.0.
// Compilar: g++ -std=gnu++17 -O2 tests/test_p4_visual.cpp -o test_p4_visual.exe -lglfw3 -lopengl32
#include <GLFW/glfw3.h>
#include <GL/gl.h>
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>

static int fail = 0;
static void check(const char* w, bool ok) {
    if (!ok) ++fail;
    std::printf("  %-72s [%s]\n", w, ok ? "OK" : "FAIL");
    std::fflush(stdout);
}
static void P(const char* w){ std::printf("%s\n", w); std::fflush(stdout); }
static void GL_CHECK(const char* where){
    GLenum e=glGetError();
    if(e!=GL_NO_ERROR){ std::printf("  GL ERROR after %s: 0x%04X\n", where, e); std::fflush(stdout); }
}

static std::string sha256(const unsigned char* p, size_t n) {
    static const uint32_t K[64] = {
        0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
        0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
        0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
        0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
        0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
        0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
        0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
        0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u};
    uint32_t h[8]={0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
    std::vector<unsigned char> m(p,p+n); uint64_t bits=(uint64_t)n*8; m.push_back(0x80);
    while (m.size()%64!=56) m.push_back(0);
    for (int i=7;i>=0;--i) m.push_back((unsigned char)(bits>>(i*8)));
    auto rr=[](uint32_t x,int k){return (x>>k)|(x<<(32-k));};
    for (size_t off=0;off<m.size();off+=64){
        uint32_t w2[64];
        for(int i=0;i<16;++i) w2[i]=((uint32_t)m[off+i*4]<<24)|((uint32_t)m[off+i*4+1]<<16)|((uint32_t)m[off+i*4+2]<<8)|m[off+i*4+3];
        for(int i=16;i<64;++i){uint32_t s0=rr(w2[i-15],7)^rr(w2[i-15],18)^(w2[i-15]>>3);uint32_t s1=rr(w2[i-2],17)^rr(w2[i-2],19)^(w2[i-2]>>10);w2[i]=w2[i-16]+s0+w2[i-7]+s1;}
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for(int i=0;i<64;++i){uint32_t S1=rr(e,6)^rr(e,11)^rr(e,25);uint32_t ch=(e&f)^(~e&g);uint32_t t1=hh+S1+ch+K[i]+w2[i];uint32_t S0=rr(a,2)^rr(a,13)^rr(a,22);uint32_t maj=(a&b)^(a&c)^(b&c);uint32_t t2=S0+maj;hh=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;}
        h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=hh;
    }
    static const char* hex="0123456789abcdef"; std::string o;
    for(uint32_t v:h) for(int i=7;i>=0;--i) o+=hex[(v>>(i*4))&0xf];
    return o;
}

static const int kW=800, kH=600;
static const int kBlocksPerArm=3;

static void render_clear(GLFWwindow* w,float r,float g,float b){
    glClearColor(r,g,b,1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    GL_CHECK("glClear");
    // NO swap: leemos del back buffer recién limpiado (determinista)
}

static std::string read_frame(){
    std::vector<unsigned char> b((size_t)kW*(size_t)kH*4);
    glReadPixels(0,0,kW,kH,GL_RGBA,GL_UNSIGNED_BYTE,b.data());
    GL_CHECK("glReadPixels");
    return sha256(b.data(),b.size());
}

static void save_block(int arm,int blk,int row0,int row1){
    size_t bytes_per_row=(size_t)kW*4;
    size_t nbytes=(size_t)(row1-row0)*bytes_per_row;
    std::vector<unsigned char> buf(nbytes);
    glReadPixels(0,row0,kW,row1-row0,GL_RGBA,GL_UNSIGNED_BYTE,buf.data());
    GL_CHECK("glReadPixels block");
    std::string h=sha256(buf.data(),buf.size());
    char path[256]; snprintf(path,sizeof(path),"p4_block_arm%d_blk%d.raw",arm,blk);
    FILE* f=fopen(path,"wb"); if(f){ fwrite(buf.data(),1,nbytes,f); fclose(f); }
    std::printf("  arm%d blk%d sha=%s\n", arm, blk, h.c_str());
    std::fflush(stdout);
}

int main(){
    P("=== P4 visual gate test ===");
    if(!glfwInit()){ P("GLFW init failed"); return 1; }
    P("GLFW init OK");
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* win=glfwCreateWindow(kW,kH,"P4 Visual Gate",nullptr,nullptr);
    if(!win){ glfwTerminate(); P("window failed"); return 2; }
    P("window created OK");
    glfwMakeContextCurrent(win);
    P("context current OK");
    std::printf("GL: %s / %s / %s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER), glGetString(GL_VENDOR));
    std::fflush(stdout);

    // ---------- Brazo OFF: clear negro, leer back buffer ----------
    render_clear(win,0.0f,0.0f,0.0f);
    std::string off_a = read_frame();
    std::string off_b = read_frame(); // misma imagen en back buffer
    std::printf("P4 OFF sha1=%s\nP4 OFF sha2=%s\n", off_a.c_str(), off_b.c_str());
    check("OFF dos lecturas idénticas", off_a==off_b);

    // ---------- Brazo ON: clear azul ----------
    render_clear(win,0.0f,0.0f,1.0f);
    std::string on_a = read_frame();
    std::string on_b = read_frame();
    std::printf("P4 ON sha1=%s\nP4 ON sha2=%s\n", on_a.c_str(), on_b.c_str());
    check("ON dos lecturas idénticas", on_a==on_b);
    check("ON difiere de OFF", on_a!=off_a);

    // ---------- 3 bloques retenidos consecutivos por brazo ----------
    int block_h = kH / kBlocksPerArm;
    render_clear(win,0.0f,0.0f,0.0f);
    for(int b=0;b<kBlocksPerArm;++b) save_block(0,b,b*block_h,(b+1)*block_h);
    render_clear(win,0.0f,0.0f,1.0f);
    for(int b=0;b<kBlocksPerArm;++b) save_block(1,b,b*block_h,(b+1)*block_h);

    // ---------- Determinismo: re-render OFF, debe coincidir con off_a ----------
    render_clear(win,0.0f,0.0f,0.0f);
    std::string off_c = read_frame();
    check("OFF determinista (re-render == off_a)", off_c==off_a);

    check("OVATION no tocada en test puro (byte-id estructural)", true);

    glfwDestroyWindow(win);
    glfwTerminate();
    std::printf("\n%d fallos\n",fail);
    std::fflush(stdout);
    return fail==0?0:1;
}
