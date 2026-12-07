#define GLFW_INCLUDE_NONE
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "Camera.h"
#include "World.h"
#include "Scene.h"
#include "Shader.h"
#include "Hud.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <numeric>
#include <set>
#include <functional>
#include <cstring>

namespace fs=std::filesystem;
struct Application {
    Camera camera;bool captured=true,firstMouse=true;double lastX=0,lastY=0;
    std::array<bool,GLFW_KEY_LAST+1> previous{};
    bool pressed(GLFWwindow* window,int key){bool current=glfwGetKey(window,key)==GLFW_PRESS;bool result=current&&!previous[key];previous[key]=current;return result;}
    void capture(GLFWwindow* window,bool value){captured=value;firstMouse=true;glfwSetInputMode(window,GLFW_CURSOR,value?GLFW_CURSOR_DISABLED:GLFW_CURSOR_NORMAL);}
};
static uint32_t freshSeed(){std::random_device device;return device()^uint32_t(std::chrono::high_resolution_clock::now().time_since_epoch().count());}
static void screenshot(const fs::path& file,int width,int height){
    fs::create_directories(file.parent_path());std::vector<unsigned char> rgb(size_t(width)*height*3);
    glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_BACK);glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
    unsigned char header[18]={};header[2]=2;header[12]=width&255;header[13]=(width>>8)&255;header[14]=height&255;header[15]=(height>>8)&255;header[16]=24;header[17]=32;
    std::ofstream out(file,std::ios::binary);out.write(reinterpret_cast<char*>(header),18);
    for(int y=height-1;y>=0;y--)for(int x=0;x<width;x++){auto index=(size_t(y)*width+x)*3;char bgr[3]={char(rgb[index+2]),char(rgb[index+1]),char(rgb[index])};out.write(bgr,3);}
    if(!out)throw std::runtime_error("Screenshot write failed: "+file.string());
}
static void require(bool value,const std::string& detail){if(!value)throw std::runtime_error("Self-test failed: "+detail);}
static void selfTest(const fs::path& output){
    constexpr int seeds=250;int moves=0,branches=0;std::set<std::array<int,World::Size*World::Size>> layouts;
    for(uint32_t seed=1;seed<=seeds;seed++){
        World world;world.generate(seed);layouts.insert(world.cells);
        int total=std::accumulate(world.cells.begin(),world.cells.end(),0),reached=0,branch=0;
        std::array<bool,World::Size*World::Size> seen{};std::queue<Cell> todo;todo.push(world.spawn);seen[world.spawn.z*World::Size+world.spawn.x]=true;
        while(!todo.empty()){auto c=todo.front();todo.pop();reached++;branch+=world.degree(c)>=3;
            for(auto d:World::directions){Cell n{c.x+d.x,c.z+d.z};if(world.open(n.x,n.z)&&!seen[n.z*World::Size+n.x]){seen[n.z*World::Size+n.x]=true;todo.push(n);}}}
        require(total==reached,"disconnected walkable cells");require(branch>=1,"no branching");branches+=branch;
        require(world.lamps.size()>=2,"fewer than two lights");
        int corridors=0;
        for(int z=1;z<World::Size-1;z++)for(int x=1;x<World::Size-1;x++){
            if(world.open(x,z)&&(!world.open(x-1,z))&&world.open(x+1,z)&&world.open(x+2,z))corridors++;
            if(world.open(x,z)&&(!world.open(x,z-1))&&world.open(x,z+1)&&world.open(x,z+2))corridors++;
        }require(corridors>=6,"fewer than six straight corridor segments");
        require(world.floor(World::Tile*2)==0&&world.floor(World::Tile*20)==2.4f,"missing flat levels");
        require(world.floor(World::Tile*10)>0&&world.floor(World::Tile*10)<2.4f,"missing slope");
        for(auto to:std::array<Cell,3>{Cell{21,21},Cell{1,21},Cell{21,1}}){auto path=world.route(world.spawn,to);require(!path.empty(),"route missing");
            auto p=world.center(world.spawn);
            for(auto c:path){auto target=world.center(c);glm::vec2 delta{target.x-p.x,target.z-p.z};int n=std::max(1,int(std::ceil(glm::length(delta)/0.12f)));
                for(int i=0;i<n;i++){p=world.move(p,delta/float(n));moves++;require(world.valid(p.x,p.z),"route collision");require(std::abs(p.y-world.floor(p.x)-World::Eye)<0.0001f,"incorrect ground height");}
                require(glm::length(glm::vec2(p.x-target.x,p.z-target.z))<0.02f,"route not traversable");
            }
        }
        std::mt19937 random(seed);auto p=world.center(world.spawn);
        for(int i=0;i<800;i++){glm::vec2 delta{(int(random()%2001)-1000)/500.0f,(int(random()%2001)-1000)/500.0f};p=world.move(p,delta);moves++;require(world.valid(p.x,p.z),"random movement crossed wall");}
        require(!world.valid(-1,-1),"outer boundary leak");
        World same;same.generate(seed);require(same.cells==world.cells,"seed not reproducible");
    }
    require(layouts.size()==seeds,"different seeds reused layouts");
    fs::create_directories(output.parent_path());std::ofstream out(output);
    out<<"{\n  \"result\": \"PASS\",\n  \"seeds\": "<<seeds<<",\n  \"uniqueLayouts\": "<<layouts.size()<<",\n  \"movementSteps\": "<<moves<<",\n  \"branchesAcrossLayouts\": "<<branches<<",\n  \"checks\": [\"all cells connected\",\"at least six corridors\",\"branching\",\"flat and sloped floors\",\"three full walking routes per seed\",\"collision and outer boundaries\",\"deterministic seed\",\"multiple lamps\"]\n}\n";
    std::cout<<"PASS: "<<seeds<<" layouts, "<<moves<<" movement steps, collision / ramps / routes.\n";
}
struct Photo {std::string name;Cell cell;float yaw,pitch;};
static std::vector<Photo> photoSpots(const World& world){
    std::vector<Photo> result;
    std::array<Cell,8> targets={Cell{3,3},Cell{3,17},Cell{7,1},Cell{12,1},Cell{17,17},Cell{19,5},Cell{15,9},Cell{21,21}};
    const char* names[]={"01-arrival","02-yellow-corridor","03-ramp-ascent","04-ramp-descent","05-cold-waiting-room","06-distant-light","07-sealed-doors","08-last-turn"};
    for(size_t k=0;k<targets.size();k++){
        Cell best=world.spawn;int score=-100000;float yaw=0;
        for(int z=1;z<World::Size-1;z++)for(int x=1;x<World::Size-1;x++)if(world.open(x,z)){
            for(auto d:World::directions){if(!world.open(x+d.x,z+d.z))continue;
                if(k==2&&(d.x!=1||x<6||x>9))continue;
                if(k==3&&(d.x!=-1||x<11||x>14))continue;
                int run=0;for(int n=1;n<=8&&world.open(x+d.x*n,z+d.z*n);n++)run++;
                int value=run*5-(std::abs(x-targets[k].x)+std::abs(z-targets[k].z))*4;
                if(k==2&&d.x==1)value+=14;if(k==3&&d.x==-1)value+=14;
                if(k==0&&x==3&&z==3)value+=20;
                if(value>score){score=value;best={x,z};yaw=glm::degrees(std::atan2(float(d.z),float(d.x)));}
            }
        }
        result.push_back({names[k],best,yaw+(k%2==0?9.0f:-8.0f),k==2?5.0f:k==3?-5.0f:0.0f});
    }return result;
}
static fs::path shaderDirectory(const fs::path& executable){
    for(auto base:{fs::current_path(),fs::absolute(executable).parent_path(),fs::absolute(executable).parent_path().parent_path()}){
        if(fs::exists(base/"shaders/scene.vert"))return base/"shaders";
    }throw std::runtime_error("shaders/scene.vert not found. Keep shaders folder next to the executable.");
}
int main(int argc,char** argv){
    GLFWwindow* window=nullptr;
    try{
        bool test=false,capture=false;uint32_t seed=freshSeed();fs::path output="screenshots",testOut="docs/self-test.json";
        for(int i=1;i<argc;i++){
            std::string arg=argv[i];
            if(arg=="--self-test")test=true;
            else if(arg=="--seed"&&i+1<argc)seed=static_cast<uint32_t>(std::stoul(argv[++i]));
            else if(arg=="--capture"&&i+1<argc){capture=true;output=fs::path(argv[++i]);}
            else if(arg=="--test-output"&&i+1<argc)testOut=fs::path(argv[++i]);
            else throw std::runtime_error("Arguments: --seed NUMBER | --capture DIRECTORY | --self-test [--test-output FILE]");
        }
        if(test){selfTest(testOut);return 0;}
        glfwSetErrorCallback([](int code,const char* message){std::cerr<<"GLFW "<<code<<": "<<message<<"\n";});
        if(!glfwInit())throw std::runtime_error("Cannot initialize GLFW");
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_SAMPLES,4);
        window=glfwCreateWindow(1440,900,"The Quiet Annex / OpenGL",nullptr,nullptr);if(!window)throw std::runtime_error("Cannot create OpenGL 3.3 window; update graphics driver");
        glfwMakeContextCurrent(window);
        if(!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))throw std::runtime_error("GLAD initialization failed");
        glfwSwapInterval(1);glEnable(GL_DEPTH_TEST);glEnable(GL_MULTISAMPLE);
        int glErrors=0;auto checkGl=[&](){for(GLenum error;(error=glGetError())!=GL_NO_ERROR;){glErrors++;std::cerr<<"OpenGL error "<<error<<"\n";}};
        {
            auto shaders=shaderDirectory(argv[0]);Shader scene(shaders/"scene.vert",shaders/"scene.frag"),ui(shaders/"ui.vert",shaders/"ui.frag");Mesh mesh;Hud hud;World world;world.generate(seed);buildScene(world,mesh);
            Application app;app.camera.position=world.center(world.spawn);app.camera.yaw=world.open(2,1)?0.0f:90.0f;
            glfwSetWindowUserPointer(window,&app);app.capture(window,!capture);
            glfwSetCursorPosCallback(window,[](GLFWwindow* w,double x,double y){auto& a=*static_cast<Application*>(glfwGetWindowUserPointer(w));if(!a.captured)return;if(a.firstMouse){a.lastX=x;a.lastY=y;a.firstMouse=false;}a.camera.look(float(x-a.lastX),float(a.lastY-y));a.lastX=x;a.lastY=y;});
            bool help=true;double previous=glfwGetTime(),titleTime=previous;float fps=60;int frames=0,captureFrames=0,photo=0;auto spots=photoSpots(world);std::ofstream manifest;
            if(capture){fs::create_directories(output);manifest.open(output/"capture-manifest.json");manifest<<"{\n\"seed\": "<<seed<<",\n\"opengl\": \""<<glGetString(GL_VERSION)<<"\",\n\"renderer\": \""<<glGetString(GL_RENDERER)<<"\",\n\"vertices\": "<<mesh.vertices.size()<<",\n\"lampCount\": "<<world.lamps.size()<<",\n\"photos\": [\n";}
            while(!glfwWindowShouldClose(window)){
                double now=glfwGetTime();float elapsed=float(now-previous);float dt=std::min(elapsed,0.05f);previous=now;glfwPollEvents();
                if(elapsed>0.000001f)fps=fps*0.92f+0.08f/elapsed;
                if(app.pressed(window,GLFW_KEY_F10))glfwSetWindowShouldClose(window,GLFW_TRUE);
                if(app.pressed(window,GLFW_KEY_ESCAPE))app.capture(window,!app.captured);
                if(!app.captured&&glfwGetMouseButton(window,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS&&!capture)app.capture(window,true);
                if(app.pressed(window,GLFW_KEY_H))help=!help;
                if(!capture&&app.pressed(window,GLFW_KEY_R)){world.generate(freshSeed());buildScene(world,mesh);app.camera.position=world.center(world.spawn);app.camera.yaw=world.open(2,1)?0.0f:90.0f;app.camera.pitch=0;}
                if(!capture&&app.captured){
                    glm::vec3 front=app.camera.front();front.y=0;front=glm::normalize(front);glm::vec3 right=app.camera.right();glm::vec3 move{};
                    if(glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS)move+=front;if(glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS)move-=front;
                    if(glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS)move+=right;if(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS)move-=right;
                    if(glm::length(move)>0.001f){move=glm::normalize(move)*(glfwGetKey(window,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS?1.15f:2.5f)*dt;app.camera.position=world.move(app.camera.position,{move.x,move.z});}
                }
                if(capture){app.camera.position=world.center(spots[photo].cell);app.camera.yaw=spots[photo].yaw;app.camera.pitch=spots[photo].pitch;}
                int width,height;glfwGetFramebufferSize(window,&width,&height);if(width<=0||height<=0){glfwWaitEventsTimeout(0.05);continue;}
                glViewport(0,0,width,height);glClearColor(0.12f,0.14f,0.09f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                scene.use();scene.set("view",app.camera.view());scene.set("projection",glm::perspective(glm::radians(72.0f),float(width)/height,0.06f,130.0f));
                scene.set("cameraPosition",app.camera.position);scene.set("time",capture?float(photo)*7.0f:float(now));scene.set("fogDensity",0.038f);scene.set("tileSize",World::Tile);
                glUniform1iv(scene.location("maze[0]"),GLsizei(world.cells.size()),world.cells.data());
                std::vector<size_t> order(world.lamps.size());std::iota(order.begin(),order.end(),0);
                std::partial_sort(order.begin(),order.begin()+std::min<size_t>(16,order.size()),order.end(),[&](size_t a,size_t b){return glm::distance(world.center(world.lamps[a]),app.camera.position)<glm::distance(world.center(world.lamps[b]),app.camera.position);});
                int count=int(std::min<size_t>(16,order.size()));scene.set("lightCount",count);
                for(int i=0;i<count;i++){
                    auto position=world.center(world.lamps[order[i]]);position.y=world.floor(position.x)+World::Height-0.12f;
                    glm::vec3 color=position.x>40.8f?glm::vec3(2.2f,3.3f,3.3f):glm::vec3(4.0f,3.65f,2.35f);
                    scene.set("lightPosition["+std::to_string(i)+"]",position);scene.set("lightColor["+std::to_string(i)+"]",color);
                }
                mesh.draw();hud.draw(ui,world,app.camera,width,height,fps,!app.captured&&!capture,help);checkGl();
                if(app.pressed(window,GLFW_KEY_F12)&&!capture){auto stamp=std::chrono::system_clock::now().time_since_epoch().count();screenshot(fs::path("screenshots")/("photo-"+std::to_string(stamp)+".tga"),width,height);}
                if(capture&&++captureFrames>=60){
                    screenshot(output/(spots[photo].name+".tga"),width,height);auto p=app.camera.position;
                    manifest<<(photo?",\n":"")<<"{\"file\":\""<<spots[photo].name<<".png\",\"x\":"<<p.x<<",\"y\":"<<p.y<<",\"z\":"<<p.z<<",\"yaw\":"<<app.camera.yaw<<",\"pitch\":"<<app.camera.pitch<<"}";
                    std::cout<<"Captured "<<spots[photo].name<<"\n";photo++;captureFrames=0;
                    if(photo>=int(spots.size())){manifest<<"\n],\n\"glErrors\": "<<glErrors<<"\n}\n";glfwSetWindowShouldClose(window,GLFW_TRUE);}
                }
                glfwSwapBuffers(window);frames++;
                if(now-titleTime>=0.5){fps=frames/float(now-titleTime);frames=0;titleTime=now;std::ostringstream title;title<<"The Quiet Annex | FPS "<<int(fps)<<" | ("<<std::fixed<<std::setprecision(2)<<app.camera.position.x<<", "<<app.camera.position.y<<", "<<app.camera.position.z<<") | Seed "<<world.seed;glfwSetWindowTitle(window,title.str().c_str());}
            }
            if(glErrors)throw std::runtime_error("OpenGL validation reported errors");
        }
        glfwDestroyWindow(window);glfwTerminate();return 0;
    }catch(const std::exception& error){
        std::cerr<<error.what()<<"\n";std::ofstream("last-error.log")<<error.what()<<"\n";
        if(window)glfwDestroyWindow(window);glfwTerminate();return 1;
    }
}
