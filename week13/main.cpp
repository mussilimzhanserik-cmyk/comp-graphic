#include "texture_lab.hpp"
using namespace texture_lab;

namespace {
const char* vertexPhong = R"(#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aUV;
layout(location=2) in vec3 aNormal;
out vec3 worldPos; out vec3 worldNormal; out vec2 uv;
uniform mat4 model,view,projection; uniform mat3 normalMatrix; uniform int wrongNormal;
void main(){
    vec4 p=model*vec4(aPos,1.0); worldPos=p.xyz; uv=aUV;
    worldNormal=(wrongNormal==1?mat3(model):normalMatrix)*aNormal;
    gl_Position=projection*view*p;
})";

const char* fragmentPhong = R"(#version 330 core
in vec3 worldPos; in vec3 worldNormal; in vec2 uv; out vec4 FragColor;
uniform sampler2D surface; uniform vec3 lightPos,lightColor;
uniform float ambient; uniform int clampDiffuse;
void main(){
    vec3 N=normalize(worldNormal),L=normalize(lightPos-worldPos);
    float diffuse=dot(N,L); if(clampDiffuse==1) diffuse=max(diffuse,0.0);
    vec3 lighting=vec3(ambient)+diffuse*lightColor;
    FragColor=vec4(lighting,1.0)*texture(surface,uv);
})";

const char* vertexGouraud = R"(#version 330 core
layout(location=0) in vec3 aPos; layout(location=1) in vec2 aUV; layout(location=2) in vec3 aNormal;
out vec2 uv; out vec3 lighting;
uniform mat4 model,view,projection; uniform mat3 normalMatrix;
uniform vec3 lightPos,lightColor; uniform float ambient;
void main(){
    vec3 p=vec3(model*vec4(aPos,1.0)); vec3 N=normalize(normalMatrix*aNormal);
    lighting=vec3(ambient)+max(dot(N,normalize(lightPos-p)),0.0)*lightColor;
    uv=aUV; gl_Position=projection*view*vec4(p,1.0);
})";

const char* fragmentGouraud = R"(#version 330 core
in vec2 uv; in vec3 lighting; out vec4 FragColor; uniform sampler2D surface;
void main(){FragColor=vec4(lighting,1.0)*texture(surface,uv);})";

const char* lampVertex = R"(#version 330 core
layout(location=0) in vec3 aPos; uniform mat4 model,view,projection;
void main(){gl_Position=projection*view*model*vec4(aPos,1.0);})";
const char* lampFragment = R"(#version 330 core
out vec4 FragColor; uniform vec3 color; void main(){FragColor=vec4(color,1.0);})";

struct NormalCube {
    GLuint vao=0,vbo=0;
    NormalCube(){
        auto base=cubeVertices(); std::vector<float> data; data.reserve(36*8);
        const glm::vec3 normals[]={{0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}};
        for(int i=0;i<36;++i){
            data.insert(data.end(),base.begin()+i*5,base.begin()+i*5+5);
            auto n=normals[i/6]; data.insert(data.end(),{n.x,n.y,n.z});
        }
        glGenVertexArrays(1,&vao); glGenBuffers(1,&vbo); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,data.size()*sizeof(float),data.data(),GL_STATIC_DRAW);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),nullptr); glEnableVertexAttribArray(0);
        glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
        glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(5*sizeof(float))); glEnableVertexAttribArray(2);
    }
    ~NormalCube(){glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);}
};

struct State{bool orbit=true,gouraud=false,wrongNormal=false,useMax=true,stretched=false;float ambient=.16f;};
void vec3Uniform(GLuint p,const char* n,const glm::vec3& v){glUniform3fv(glGetUniformLocation(p,n),1,glm::value_ptr(v));}
glm::mat4 modelFor(int i,const State& s,float time){
    const glm::vec3 positions[]={{0,0,0},{-1.8f,-.35f,-1.8f},{1.9f,.45f,-2.7f},{0,1.5f,-4.3f}};
    auto m=glm::translate(glm::mat4(1),positions[i]);
    if(s.stretched&&i==0)m=glm::scale(m,glm::vec3(.45f,1.8f,.8f));
    m=glm::rotate(m,glm::radians(28.f+18.f*i+time*12.f),glm::normalize(glm::vec3(.4f,1,.25f)));
    return m;
}
void setCamera(GLuint p){
    matrix(p,"view",glm::lookAt(camPos,camPos+front,up));
    matrix(p,"projection",glm::perspective(glm::radians(fov),float(width)/height,.05f,100.f));
}
void render(const NormalCube& cube,GLuint phong,GLuint gouraud,GLuint lamp,GLuint tex,const State& s,float time){
    glViewport(0,0,width,height);glClearColor(.025f,.035f,.065f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glm::vec3 light=s.orbit?glm::vec3(2.8f*cos(time),1.8f,2.8f*sin(time)):glm::vec3(2.4f,1.8f,2.0f);
    glm::vec3 color(1.0f,.78f,.48f); GLuint p=s.gouraud?gouraud:phong;
    glUseProgram(p);glBindVertexArray(cube.vao);setCamera(p);uniform(p,"surface",0);uniform(p,"ambient",s.ambient);
    vec3Uniform(p,"lightPos",light);vec3Uniform(p,"lightColor",color);uniform(p,"clampDiffuse",s.useMax?1:0);uniform(p,"wrongNormal",s.wrongNormal?1:0);
    bindTexture(0,tex);
    for(int i=0;i<4;++i){auto m=modelFor(i,s,time);matrix(p,"model",m);glm::mat3 nm=glm::transpose(glm::inverse(glm::mat3(m)));glUniformMatrix3fv(glGetUniformLocation(p,"normalMatrix"),1,GL_FALSE,glm::value_ptr(nm));glDrawArrays(GL_TRIANGLES,0,36);}
    glUseProgram(lamp);setCamera(lamp);auto lm=glm::translate(glm::mat4(1),light);lm=glm::scale(lm,glm::vec3(.12f));matrix(lamp,"model",lm);vec3Uniform(lamp,"color",color);glDrawArrays(GL_TRIANGLES,0,36);
}
bool captureSet(GLFWwindow* w,const NormalCube& c,GLuint p,GLuint g,GLuint l,GLuint t,const std::filesystem::path& dir){
    resetCamera();State s;bool ok=true;
    auto shot=[&](const char* name,float tm){render(c,p,g,l,t,s,tm);ok&=saveFrame(dir/(std::string(name)+".png"));glfwSwapBuffers(w);glfwPollEvents();};
    s.orbit=false;shot("01-lambert-basic",0);
    s.orbit=true;shot("02-light-left",.25f);shot("03-light-right",3.35f);
    s.orbit=false;s.ambient=0;shot("04-ambient-zero",0);s.ambient=.42f;shot("05-ambient-high",0);
    s.ambient=.16f;s.stretched=true;s.wrongNormal=true;shot("06-wrong-normal",0);s.wrongNormal=false;shot("07-correct-normal",0);
    s.stretched=false;s.gouraud=true;shot("08-gouraud",0);s.gouraud=false;shot("09-phong",0);
    s.ambient=.35f;s.useMax=false;camPos={0,0,-3.3f};front={0,0,1};shot("10-without-max",0);
    s.useMax=true;shot("11-with-max",0);
    return ok&&noError("week13 captures");
}
}

int main(int argc,char** argv){
    GLFWwindow* w=gl_app::start("Week 13 - Lighting studio",1280,800,true);if(!w)return 1;prepareWindow(w);int rc=0;
    if(argc==3){glfwSetFramebufferSizeCallback(w,nullptr);glfwHideWindow(w);}
    try{
        NormalCube cube;GLuint phong=gl_app::buildProgram(vertexPhong,fragmentPhong),gouraud=gl_app::buildProgram(vertexGouraud,fragmentGouraud),lamp=gl_app::buildProgram(lampVertex,lampFragment);
        if(!phong||!gouraud||!lamp)throw std::runtime_error("Shader compilation failed");GLuint tex=loadAsset("metal_grid.png");
        if(argc==3&&std::string(argv[1])=="--capture")rc=captureSet(w,cube,phong,gouraud,lamp,tex,argv[2])?0:1;
        else if(argc==3&&std::string(argv[1])=="--video"){
            State s;for(int i=0;i<240;++i){char name[32];std::snprintf(name,sizeof(name),"frame%04d.png",i);render(cube,phong,gouraud,lamp,tex,s,float(i)/30.f);if(!saveFrame(std::filesystem::path(argv[2])/name))rc=1;glfwSwapBuffers(w);glfwPollEvents();}
        }
        else{
            State s;gl_app::Keyboard keys(w);glfwSetInputMode(w,GLFW_CURSOR,GLFW_CURSOR_DISABLED);double last=glfwGetTime();
            std::cout<<"WASD/Space/Shift + mouse: camera | 1: orbit | 2: Gouraud/Phong | 3: max(dot,0)\n4: wrong/correct normal | 5: non-uniform scale | O/L: ambient | F12: screenshot\n";
            while(!glfwWindowShouldClose(w)){
                glfwPollEvents();double now=glfwGetTime();float dt=float(now-last);last=now;cameraInput(w,keys,dt);
                if(keys.pressed(GLFW_KEY_1))s.orbit=!s.orbit;if(keys.pressed(GLFW_KEY_2))s.gouraud=!s.gouraud;if(keys.pressed(GLFW_KEY_3))s.useMax=!s.useMax;
                if(keys.pressed(GLFW_KEY_4))s.wrongNormal=!s.wrongNormal;if(keys.pressed(GLFW_KEY_5))s.stretched=!s.stretched;
                s.ambient=std::clamp(s.ambient+(float(keys.held(GLFW_KEY_O))-float(keys.held(GLFW_KEY_L)))*.3f*dt,0.f,.5f);
                if(width<=0||height<=0){glfwWaitEventsTimeout(.05);continue;}render(cube,phong,gouraud,lamp,tex,s,float(now));
                if(keys.pressed(GLFW_KEY_F12))saveFrame(std::filesystem::path(ASSET_DIR).parent_path()/"screenshots/manual.png");
                std::string title="Week13 | "+std::string(s.gouraud?"Gouraud":"Phong")+" | ambient "+std::to_string(s.ambient)+(s.wrongNormal?" | WRONG NORMAL":"");glfwSetWindowTitle(w,title.c_str());glfwSwapBuffers(w);
            }
        }
        glDeleteTextures(1,&tex);glDeleteProgram(phong);glDeleteProgram(gouraud);glDeleteProgram(lamp);
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';rc=1;}gl_app::finish(w);return rc;
}
