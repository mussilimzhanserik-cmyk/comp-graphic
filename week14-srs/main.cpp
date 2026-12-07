#include "texture_lab.hpp"
#include <cstdio>
using namespace texture_lab;

namespace {
const char* vertexSrc=R"(#version 330 core
layout(location=0) in vec3 aPos; layout(location=1) in vec2 aUV; layout(location=2) in vec3 aNormal;
out vec3 worldPos; out vec3 worldNormal; out vec2 uv;
uniform mat4 model,view,projection; uniform mat3 normalMatrix;
void main(){vec4 p=model*vec4(aPos,1);worldPos=p.xyz;worldNormal=normalMatrix*aNormal;uv=aUV;gl_Position=projection*view*p;})";

const char* fragmentSrc=R"(#version 330 core
in vec3 worldPos;in vec3 worldNormal;in vec2 uv;out vec4 FragColor;
struct Material{vec3 base;vec3 specular;float shininess;};
struct Light{vec3 position;vec3 direction;vec3 color;float constant,linear,quadratic,cutOff,outerCutOff;};
uniform Material material;uniform Light light;uniform vec3 viewPos;
uniform int useBlinn,useAttenuation,useSpotlight,useMask;
void main(){
 vec3 N=normalize(worldNormal),L=normalize(light.position-worldPos),V=normalize(viewPos-worldPos);
 float diff=max(dot(N,L),0.0),spec=0.0;
 if(diff>0.0){if(useBlinn==1){vec3 H=normalize(L+V);spec=pow(max(dot(N,H),0.0),material.shininess);}else{vec3 R=reflect(-L,N);spec=pow(max(dot(V,R),0.0),material.shininess);}}
 float mask=1.0;if(useMask==1){vec2 cell=floor(uv*6.0);mask=mix(.12,1.0,mod(cell.x+cell.y,2.0));}
 float spot=1.0;if(useSpotlight==1){float theta=dot(-L,normalize(light.direction));spot=clamp((theta-light.outerCutOff)/(light.cutOff-light.outerCutOff),0.0,1.0);}
 float d=length(light.position-worldPos),att=1.0;if(useAttenuation==1)att=1.0/(light.constant+light.linear*d+light.quadratic*d*d);
 vec3 ambient=.12*material.base*att;
 vec3 diffuse=diff*material.base*light.color*att*spot;
 vec3 shine=spec*material.specular*light.color*att*spot*mask;
 vec3 color=ambient+diffuse+shine;color=color/(color+vec3(1));color=pow(color,vec3(1.0/2.2));FragColor=vec4(color,1);
})";
const char* lampVertex=R"(#version 330 core
layout(location=0) in vec3 aPos;uniform mat4 model,view,projection;void main(){gl_Position=projection*view*model*vec4(aPos,1);})";
const char* lampFragment=R"(#version 330 core
out vec4 FragColor;uniform vec3 color;void main(){FragColor=vec4(color,1);})";

struct Cube{
 GLuint vao=0,vbo=0;Cube(){auto b=cubeVertices();std::vector<float>d;d.reserve(288);const glm::vec3 n[]={{0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}};
  for(int i=0;i<36;++i){d.insert(d.end(),b.begin()+i*5,b.begin()+i*5+5);auto q=n[i/6];d.insert(d.end(),{q.x,q.y,q.z});}
  glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,d.size()*sizeof(float),d.data(),GL_STATIC_DRAW);
  glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),nullptr);glEnableVertexAttribArray(0);glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float)));glEnableVertexAttribArray(1);glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(5*sizeof(float)));glEnableVertexAttribArray(2);}
 ~Cube(){glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);}
};
struct State{bool blinn=true,attenuation=true,spotlight=false,mask=true,moving=true;float shineScale=1;};
struct Preset{glm::vec3 base,spec;float shine;};
const Preset presets[]={{{.055f,.065f,.08f},{.08f,.08f,.08f},4},{{.12f,.28f,.55f},{.28f,.34f,.42f},16},{{.54f,.10f,.14f},{.55f,.35f,.35f},32},{{.12f,.48f,.27f},{.78f,.82f,.75f},128},{{.52f,.38f,.10f},{1,.82f,.42f},256}};
void v3(GLuint p,const char* n,glm::vec3 v){glUniform3fv(glGetUniformLocation(p,n),1,glm::value_ptr(v));}
void setCamera(GLuint p){matrix(p,"view",glm::lookAt(camPos,camPos+front,up));matrix(p,"projection",glm::perspective(glm::radians(fov),float(width)/height,.05f,120.f));}
void setModel(GLuint p,glm::mat4 m){matrix(p,"model",m);auto nm=glm::transpose(glm::inverse(glm::mat3(m)));glUniformMatrix3fv(glGetUniformLocation(p,"normalMatrix"),1,GL_FALSE,glm::value_ptr(nm));}
void setMaterial(GLuint p,const Preset& m,const State&s){v3(p,"material.base",m.base);v3(p,"material.specular",m.spec);uniform(p,"material.shininess",std::clamp(m.shine*s.shineScale,2.f,512.f));}
glm::vec3 lightPosition(const State&s,float t){return s.moving?glm::vec3(4.6f*sin(t*.65f),1.75f,1.6f):glm::vec3(0,1.75f,1.6f);}
void render(const Cube&c,GLuint prog,GLuint lamp,const State&s,float t){
 glViewport(0,0,width,height);glClearColor(.008f,.012f,.024f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glm::vec3 lp=lightPosition(s,t);
 glUseProgram(prog);glBindVertexArray(c.vao);setCamera(prog);v3(prog,"viewPos",camPos);v3(prog,"light.position",lp);v3(prog,"light.direction",glm::normalize(glm::vec3(0,-.5f,-3)-lp));v3(prog,"light.color",{1.35f,1.05f,.75f});
 uniform(prog,"light.constant",1.f);uniform(prog,"light.linear",.09f);uniform(prog,"light.quadratic",.032f);uniform(prog,"light.cutOff",cos(glm::radians(15.f)));uniform(prog,"light.outerCutOff",cos(glm::radians(23.f)));
 uniform(prog,"useBlinn",s.blinn?1:0);uniform(prog,"useAttenuation",s.attenuation?1:0);uniform(prog,"useSpotlight",s.spotlight?1:0);uniform(prog,"useMask",s.mask?1:0);
 for(int i=0;i<5;++i){setMaterial(prog,presets[i],s);auto m=glm::translate(glm::mat4(1),glm::vec3(-4.f+2.f*i,0,-2.8f));m=glm::rotate(m,glm::radians(16.f-8.f*i),glm::vec3(0,1,0));setModel(prog,m);glDrawArrays(GL_TRIANGLES,0,36);}
 const float z[]={-5,-8,-12,-17,-23};for(int i=0;i<5;++i){setMaterial(prog,presets[2],s);auto m=glm::translate(glm::mat4(1),glm::vec3((i%2?.9f:-.9f),-1.45f,z[i]));m=glm::scale(m,glm::vec3(.85f));setModel(prog,m);glDrawArrays(GL_TRIANGLES,0,36);}
 setMaterial(prog,{{.09f,.11f,.16f},{.18f,.18f,.2f},18},s);auto floor=glm::translate(glm::mat4(1),glm::vec3(0,-2.25f,-11));floor=glm::scale(floor,glm::vec3(8,.12f,26));setModel(prog,floor);glDrawArrays(GL_TRIANGLES,0,36);
 glUseProgram(lamp);setCamera(lamp);auto lm=glm::translate(glm::mat4(1),lp);lm=glm::scale(lm,glm::vec3(.16f));matrix(lamp,"model",lm);v3(lamp,"color",{1,.78f,.52f});glDrawArrays(GL_TRIANGLES,0,36);
}
bool captures(GLFWwindow*w,const Cube&c,GLuint p,GLuint l,const std::filesystem::path&dir){
 resetCamera();State s;s.moving=false;bool ok=true;
 auto view=[](glm::vec3 eye,glm::vec3 target,float zoom=45.f){camPos=eye;front=glm::normalize(target-eye);fov=zoom;};
 auto shot=[&](const char*n,float time=0.f){render(c,p,l,s,time);ok&=saveFrame(dir/(std::string(n)+".png"));glfwSwapBuffers(w);glfwPollEvents();};
 view({0,.5f,6.4f},{0,-.1f,-4});shot("01-light-laboratory");
 view({-.2f,.35f,.4f},{0,0,-2.8f},34);s.blinn=false;s.mask=false;shot("02-phong-closeup");
 view({-3.0f,.2f,.3f},{-2,0,-2.8f},32);s.blinn=true;s.mask=true;shot("03-specular-mask-closeup");
 view({4.8f,2.1f,2.6f},{0,-1.2f,-13},50);s.mask=false;s.attenuation=false;shot("04-attenuation-corridor");
 view({0,4.1f,5.5f},{0,-.8f,-6},48);s.attenuation=true;s.spotlight=true;s.mask=true;shot("05-soft-spotlight-top");
 view({3.1f,.25f,.1f},{4,0,-2.8f},30);s.spotlight=false;s.shineScale=.25f;shot("06-low-shininess-gold");
 view({4.8f,.55f,.2f},{4,0,-2.8f},27);s.shineScale=2;shot("07-high-shininess-gold");
 view({-5.5f,1.8f,3.8f},{0,-.2f,-4},52);s.shineScale=1;s.moving=true;shot("08-moving-light-side",2.4f);
 return ok&&noError("srs captures");}
}
int main(int argc,char**argv){GLFWwindow*w=gl_app::start("SRS - Light Laboratory",1280,800,true);if(!w)return 1;prepareWindow(w);int rc=0;if(argc==3){glfwSetFramebufferSizeCallback(w,nullptr);glfwHideWindow(w);}try{Cube c;GLuint p=gl_app::buildProgram(vertexSrc,fragmentSrc),l=gl_app::buildProgram(lampVertex,lampFragment);if(!p||!l)throw std::runtime_error("shader error");
 if(argc==3&&std::string(argv[1])=="--capture")rc=captures(w,c,p,l,argv[2])?0:1;else if(argc==3&&std::string(argv[1])=="--video"){resetCamera();camPos={0,.5f,6.4f};front=glm::normalize(glm::vec3(0,-.09f,-1));State s;for(int i=0;i<300;++i){if(i==180)s.spotlight=true;char n[32];std::snprintf(n,sizeof(n),"frame%04d.png",i);render(c,p,l,s,float(i)/30);if(!saveFrame(std::filesystem::path(argv[2])/n))rc=1;glfwSwapBuffers(w);glfwPollEvents();}}
 else{State s;gl_app::Keyboard k(w);glfwSetInputMode(w,GLFW_CURSOR,GLFW_CURSOR_DISABLED);double last=glfwGetTime();while(!glfwWindowShouldClose(w)){glfwPollEvents();double now=glfwGetTime();float dt=float(now-last);last=now;cameraInput(w,k,dt);if(k.pressed(GLFW_KEY_B))s.blinn=!s.blinn;if(k.pressed(GLFW_KEY_N))s.attenuation=!s.attenuation;if(k.pressed(GLFW_KEY_P))s.spotlight=!s.spotlight;if(k.pressed(GLFW_KEY_M))s.mask=!s.mask;if(k.pressed(GLFW_KEY_ENTER))s.moving=!s.moving;if(k.held(GLFW_KEY_LEFT_BRACKET))s.shineScale=std::max(.25f,s.shineScale-dt);if(k.held(GLFW_KEY_RIGHT_BRACKET))s.shineScale=std::min(4.f,s.shineScale+dt);render(c,p,l,s,float(now));if(k.pressed(GLFW_KEY_F12))saveFrame(std::filesystem::path(ASSET_DIR)/"screenshots/manual.png");std::string title="SRS | "+std::string(s.blinn?"Blinn-Phong":"Phong")+(s.spotlight?" | SPOTLIGHT":" | POINT")+(s.attenuation?" | ATT":" | NO ATT")+" | shine x"+std::to_string(s.shineScale);glfwSetWindowTitle(w,title.c_str());glfwSwapBuffers(w);}}
 glDeleteProgram(p);glDeleteProgram(l);}catch(const std::exception&e){std::cerr<<e.what()<<'\n';rc=1;}gl_app::finish(w);return rc;}
