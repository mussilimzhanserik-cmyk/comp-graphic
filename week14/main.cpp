#include "texture_lab.hpp"
#include <cstdio>
using namespace texture_lab;

namespace {
const char* objectVertex=R"(#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aUV;
layout(location=2) in vec3 aNormal;
out vec3 worldPos; out vec3 worldNormal; out vec2 uv;
uniform mat4 model,view,projection; uniform mat3 normalMatrix;
void main(){
    vec4 p=model*vec4(aPos,1.0); worldPos=p.xyz;
    worldNormal=normalMatrix*aNormal; uv=aUV;
    gl_Position=projection*view*p;
})";

const char* objectFragment=R"(#version 330 core
in vec3 worldPos; in vec3 worldNormal; in vec2 uv; out vec4 FragColor;
struct Material { vec3 base; vec3 specular; float shininess; };
struct Light { vec3 position; vec3 color; float constant; float linear; float quadratic; };
uniform Material material; uniform Light lights[2];
uniform vec3 viewPos; uniform int lightCount,useBlinn,usePattern;

vec3 illuminate(Light light,vec3 N,vec3 V,vec3 albedo){
    vec3 delta=light.position-worldPos;
    float distance=length(delta); vec3 L=delta/distance;
    float diffuse=max(dot(N,L),0.0);
    float specular=0.0;
    if(diffuse>0.0){
        if(useBlinn==1){ vec3 H=normalize(L+V); specular=pow(max(dot(N,H),0.0),material.shininess); }
        else { vec3 R=reflect(-L,N); specular=pow(max(dot(V,R),0.0),material.shininess); }
    }
    float attenuation=1.0/(light.constant+light.linear*distance+light.quadratic*distance*distance);
    return (albedo*diffuse+material.specular*specular)*light.color*attenuation;
}
void main(){
    vec3 N=normalize(worldNormal),V=normalize(viewPos-worldPos);
    float grid=step(.08,fract(uv.x*5.0))*step(.08,fract(uv.y*5.0));
    vec3 albedo=material.base*(usePattern==1?mix(.38,1.0,grid):1.0);
    vec3 color=albedo*.085;
    for(int i=0;i<2;i++) if(i<lightCount) color+=illuminate(lights[i],N,V,albedo);
    color=color/(color+vec3(1.0)); color=pow(color,vec3(1.0/2.2));
    FragColor=vec4(color,1.0);
})";

const char* lampVertex=R"(#version 330 core
layout(location=0) in vec3 aPos; uniform mat4 model,view,projection;
void main(){gl_Position=projection*view*model*vec4(aPos,1.0);})";
const char* lampFragment=R"(#version 330 core
out vec4 FragColor; uniform vec3 color;
void main(){FragColor=vec4(color,1.0);})";

struct NormalCube{
    GLuint vao=0,vbo=0;
    NormalCube(){
        auto base=cubeVertices(); std::vector<float> data; data.reserve(36*8);
        const glm::vec3 normals[]={{0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}};
        for(int i=0;i<36;++i){
            data.insert(data.end(),base.begin()+i*5,base.begin()+i*5+5);
            auto n=normals[i/6]; data.insert(data.end(),{n.x,n.y,n.z});
        }
        glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,data.size()*sizeof(float),data.data(),GL_STATIC_DRAW);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),nullptr);glEnableVertexAttribArray(0);
        glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float)));glEnableVertexAttribArray(1);
        glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(5*sizeof(float)));glEnableVertexAttribArray(2);
    }
    ~NormalCube(){glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);}
};

struct State{
    bool blinn=true,orbit=true,twoLights=false,pattern=true,attenuation=true;
    int material=1; float shininess=48.f;
};
void vec3u(GLuint p,const std::string& name,const glm::vec3& v){glUniform3fv(glGetUniformLocation(p,name.c_str()),1,glm::value_ptr(v));}
void camera(GLuint p){
    matrix(p,"view",glm::lookAt(camPos,camPos+front,up));
    matrix(p,"projection",glm::perspective(glm::radians(fov),float(width)/height,.05f,100.f));
}
glm::vec3 materialColor(int i){
    const glm::vec3 colors[]={{.10f,.12f,.15f},{.08f,.34f,.78f},{.72f,.16f,.11f},{.82f,.56f,.13f}};
    return colors[std::clamp(i,0,3)];
}
glm::vec3 materialSpecular(int i){
    const glm::vec3 values[]={{.08f,.08f,.08f},{.42f,.48f,.58f},{.72f,.40f,.30f},{1.0f,.78f,.34f}};
    return values[std::clamp(i,0,3)];
}
void setModel(GLuint p,const glm::mat4& m){
    matrix(p,"model",m);glm::mat3 nm=glm::transpose(glm::inverse(glm::mat3(m)));
    glUniformMatrix3fv(glGetUniformLocation(p,"normalMatrix"),1,GL_FALSE,glm::value_ptr(nm));
}
void drawScene(const NormalCube& cube,GLuint object,GLuint lamp,const State& s,float time){
    glViewport(0,0,width,height);glClearColor(.012f,.018f,.035f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glm::vec3 first=s.orbit?glm::vec3(3.2f*cos(time*.75f),2.2f,3.2f*sin(time*.75f)):glm::vec3(2.7f,2.3f,2.2f);
    glm::vec3 second(-2.8f,1.1f,-2.5f);
    glUseProgram(object);glBindVertexArray(cube.vao);camera(object);
    uniform(object,"useBlinn",s.blinn?1:0);uniform(object,"usePattern",s.pattern?1:0);uniform(object,"lightCount",s.twoLights?2:1);
    uniform(object,"material.shininess",s.shininess);vec3u(object,"material.base",materialColor(s.material));vec3u(object,"material.specular",materialSpecular(s.material));vec3u(object,"viewPos",camPos);
    vec3u(object,"lights[0].position",first);vec3u(object,"lights[0].color",glm::vec3(1.0f,.78f,.56f));
    vec3u(object,"lights[1].position",second);vec3u(object,"lights[1].color",glm::vec3(.25f,.50f,1.0f));
    for(int i=0;i<2;++i){
        std::string q="lights["+std::to_string(i)+"].";
        uniform(object,(q+"constant").c_str(),1.f);uniform(object,(q+"linear").c_str(),s.attenuation?.09f:0.f);uniform(object,(q+"quadratic").c_str(),s.attenuation?.032f:0.f);
    }
    const glm::vec3 positions[]={{0,0,0},{-1.7f,-.25f,-1.7f},{1.8f,.35f,-2.4f},{0,1.25f,-4.0f}};
    for(int i=0;i<4;++i){
        auto m=glm::translate(glm::mat4(1),positions[i]);
        m=glm::rotate(m,glm::radians(18.f+23.f*i+time*8.f),glm::normalize(glm::vec3(.25f,1,.18f)));
        if(i==0)m=glm::scale(m,glm::vec3(1.35f,.7f,1.0f));
        setModel(object,m);glDrawArrays(GL_TRIANGLES,0,36);
    }
    auto floor=glm::translate(glm::mat4(1),glm::vec3(0,-1.05f,-4));floor=glm::scale(floor,glm::vec3(9,.12f,12));setModel(object,floor);glDrawArrays(GL_TRIANGLES,0,36);
    glUseProgram(lamp);camera(lamp);
    auto drawLamp=[&](glm::vec3 pos,glm::vec3 color){auto m=glm::translate(glm::mat4(1),pos);m=glm::scale(m,glm::vec3(.13f));matrix(lamp,"model",m);vec3u(lamp,"color",color);glDrawArrays(GL_TRIANGLES,0,36);};
    drawLamp(first,{1.0f,.78f,.56f});if(s.twoLights)drawLamp(second,{.25f,.50f,1.0f});
}
bool captureSet(GLFWwindow* w,const NormalCube& cube,GLuint object,GLuint lamp,const std::filesystem::path& dir){
    resetCamera();State s;bool ok=true;
    auto shot=[&](const char* name,float time){drawScene(cube,object,lamp,s,time);ok&=saveFrame(dir/(std::string(name)+".png"));glfwSwapBuffers(w);glfwPollEvents();};
    s.orbit=false;shot("01-blinn-phong",0);s.blinn=false;shot("02-phong",0);s.blinn=true;
    s.shininess=4;shot("03-shininess-4",0);s.shininess=128;shot("04-shininess-128",0);s.shininess=48;
    s.material=0;shot("05-rubber",0);s.material=1;shot("06-blue-plastic",0);s.material=3;shot("07-gold",0);
    s.material=1;s.twoLights=true;shot("08-two-lights",0);s.attenuation=false;shot("09-no-attenuation",0);
    s.attenuation=true;s.pattern=false;shot("10-clean-surface",0);
    return ok&&noError("week14 captures");
}
}

int main(int argc,char** argv){
    GLFWwindow* w=gl_app::start("Week 14 - Material Gallery",1280,800,true);if(!w)return 1;prepareWindow(w);int rc=0;
    if(argc==3){glfwSetFramebufferSizeCallback(w,nullptr);glfwHideWindow(w);}
    try{
        NormalCube cube;GLuint object=gl_app::buildProgram(objectVertex,objectFragment),lamp=gl_app::buildProgram(lampVertex,lampFragment);
        if(!object||!lamp)throw std::runtime_error("Shader compilation failed");
        if(argc==3&&std::string(argv[1])=="--capture")rc=captureSet(w,cube,object,lamp,argv[2])?0:1;
        else if(argc==3&&std::string(argv[1])=="--video"){
            State s;s.twoLights=true;for(int i=0;i<240;++i){char n[32];std::snprintf(n,sizeof(n),"frame%04d.png",i);drawScene(cube,object,lamp,s,float(i)/30.f);if(!saveFrame(std::filesystem::path(argv[2])/n))rc=1;glfwSwapBuffers(w);glfwPollEvents();}
        }else{
            State s;gl_app::Keyboard keys(w);glfwSetInputMode(w,GLFW_CURSOR,GLFW_CURSOR_DISABLED);double last=glfwGetTime();
            std::cout<<"WASD + mouse: camera | B: Blinn/Phong | [ ]: shininess | M: light motion\n1-4: material | L: second light | K: attenuation | P: pattern | F12: screenshot\n";
            while(!glfwWindowShouldClose(w)){
                glfwPollEvents();double now=glfwGetTime();float dt=float(now-last);last=now;cameraInput(w,keys,dt);
                if(keys.pressed(GLFW_KEY_B))s.blinn=!s.blinn;if(keys.pressed(GLFW_KEY_M))s.orbit=!s.orbit;
                if(keys.pressed(GLFW_KEY_L))s.twoLights=!s.twoLights;if(keys.pressed(GLFW_KEY_K))s.attenuation=!s.attenuation;if(keys.pressed(GLFW_KEY_P))s.pattern=!s.pattern;
                for(int i=0;i<4;++i)if(keys.pressed(GLFW_KEY_1+i))s.material=i;
                if(keys.held(GLFW_KEY_LEFT_BRACKET))s.shininess=std::max(2.f,s.shininess*(1.f-1.4f*dt));
                if(keys.held(GLFW_KEY_RIGHT_BRACKET))s.shininess=std::min(256.f,s.shininess*(1.f+1.4f*dt));
                if(width<=0||height<=0){glfwWaitEventsTimeout(.05);continue;}drawScene(cube,object,lamp,s,float(now));
                if(keys.pressed(GLFW_KEY_F12))saveFrame(std::filesystem::path(ASSET_DIR)/"screenshots/manual.png");
                std::string title="Week14 | "+std::string(s.blinn?"Blinn-Phong":"Phong")+" | shininess "+std::to_string(int(s.shininess))+" | material "+std::to_string(s.material+1)+(s.twoLights?" | TWO LIGHTS":"");
                glfwSetWindowTitle(w,title.c_str());glfwSwapBuffers(w);
            }
        }
        glDeleteProgram(object);glDeleteProgram(lamp);
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';rc=1;}gl_app::finish(w);return rc;
}
