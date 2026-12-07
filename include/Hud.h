#pragma once
#include "Glyphs.h"
#include "Shader.h"
#include "World.h"
#include "Camera.h"
#include <glm/glm.hpp>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>

struct UiVertex{glm::vec2 p;glm::vec4 c;};
class Hud{
    GLuint vao=0,vbo=0;
    std::vector<UiVertex> vertices;
    glm::vec4 ink{0.87f,0.87f,0.71f,1},muted{0.49f,0.56f,0.48f,1},accent{0.85f,0.68f,0.32f,1};
public:
    Hud(){glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);}
    ~Hud(){glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);}
    void triangle(glm::vec2 a,glm::vec2 b,glm::vec2 c,glm::vec4 color){vertices.insert(vertices.end(),{{a,color},{b,color},{c,color}});}
    void rect(float x,float y,float w,float h,glm::vec4 c){triangle({x,y},{x+w,y},{x+w,y+h},c);triangle({x,y},{x+w,y+h},{x,y+h},c);}
    void text(float x,float y,const std::string& string,float scale,glm::vec4 color){
        for(char c:string){auto rows=glyph(c);for(int j=0;j<7;j++)for(int i=0;i<5;i++)if(rows[j]&(1<<(4-i)))rect(x+i*scale,y+j*scale,scale,scale,color);x+=6*scale;}
    }
    void draw(const Shader& shader,const World& world,const Camera& camera,int width,int height,float fps,bool paused,bool help){
        vertices.clear();float unit=std::clamp(width/1280.0f,0.65f,1.4f);float margin=26*unit;
        rect(margin,margin,250*unit,76*unit,{0.035f,0.055f,0.047f,0.88f});rect(margin,margin,3*unit,76*unit,accent);
        text(margin+17*unit,margin+13*unit,"THE QUIET ANNEX",2*unit,ink);
        text(margin+17*unit,margin+38*unit,"LEVEL 00 / FIELD RECORD",1*unit,muted);
        std::ostringstream status;status<<"FPS "<<int(fps)<<"  ELEV "<<std::fixed<<std::setprecision(1)<<world.floor(camera.position.x)<<" M";
        text(margin+17*unit,margin+56*unit,status.str(),1*unit,accent);
        float mapSize=207*unit,mapX=width-margin-mapSize-26*unit,mapY=margin;
        rect(mapX,mapY,mapSize+26*unit,mapSize+65*unit,{0.035f,0.055f,0.047f,0.94f});
        text(mapX+13*unit,mapY+13*unit,"SURVEY / LIVE",1.5f*unit,ink);
        float tile=mapSize/World::Size,x0=mapX+13*unit,y0=mapY+34*unit;
        for(int z=0;z<World::Size;z++)for(int x=0;x<World::Size;x++){
            glm::vec4 color=world.open(x,z)?glm::vec4(0.57f,0.53f,0.33f,1):glm::vec4(0.095f,0.13f,0.105f,1);
            if(world.open(x,z)&&x>=8&&x<12)color={0.63f,0.49f,0.25f,1};
            rect(x0+x*tile,y0+z*tile,tile-0.5f,tile-0.5f,color);
        }
        for(auto lamp:world.lamps)rect(x0+(lamp.x+0.44f)*tile,y0+(lamp.z+0.44f)*tile,1.2f*unit,1.2f*unit,{0.91f,0.86f,0.54f,1});
        glm::vec2 p{x0+camera.position.x/World::Tile*tile,y0+camera.position.z/World::Tile*tile};
        glm::vec3 front=camera.front();glm::vec2 f=glm::normalize(glm::vec2(front.x,front.z)),r{-f.y,f.x};
        triangle(p+f*6.0f*unit,p-f*4.0f*unit+r*3.5f*unit,p-f*4.0f*unit-r*3.5f*unit,{0.55f,1,0.79f,1});
        text(mapX+13*unit,y0+mapSize+10*unit,"N UP  /  AMBER = RAMP",1*unit,muted);
        std::string sector=camera.position.x<8*World::Tile?"01 / YELLOW OFFICES":camera.position.x<12*World::Tile?"02 / GRADED PASSAGE":"03 / COLD ANNEX";
        float bottom=height-margin-70*unit;
        rect(margin,bottom,425*unit,70*unit,{0.035f,0.055f,0.047f,0.85f});
        text(margin+16*unit,bottom+12*unit,sector,1.5f*unit,ink);
        std::ostringstream pos;pos<<std::fixed<<std::setprecision(1)<<"X "<<camera.position.x<<"   Y "<<camera.position.y<<"   Z "<<camera.position.z;
        text(margin+16*unit,bottom+34*unit,pos.str(),1*unit,muted);
        text(margin+16*unit,bottom+51*unit,"SEED "+std::to_string(world.seed),1*unit,accent);
        if(help){
            float hx=width-385*unit-margin,hy=height-margin-66*unit;
            rect(hx,hy,385*unit,66*unit,{0.035f,0.055f,0.047f,0.85f});
            text(hx+14*unit,hy+12*unit,"WASD MOVE  /  MOUSE LOOK",1.2f*unit,ink);
            text(hx+14*unit,hy+31*unit,"SHIFT WALK  F12 PHOTO  R NEW MAP",1*unit,muted);
            text(hx+14*unit,hy+47*unit,"ESC CURSOR  H HELP  F10 QUIT",1*unit,muted);
        }
        rect(width/2.0f-1,height/2.0f-1,2,2,{0.94f,0.89f,0.62f,0.65f});
        if(paused){rect(width/2.0f-180,height/2.0f-35,360,70,{0.035f,0.055f,0.047f,0.95f});text(width/2.0f-145,height/2.0f-7,"CLICK TO CONTINUE",2,ink);}
        shader.use();glUniform2f(shader.location("screen"),float(width),float(height));
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(UiVertex),vertices.data(),GL_STREAM_DRAW);
        glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(UiVertex),(void*)offsetof(UiVertex,p));
        glEnableVertexAttribArray(1);glVertexAttribPointer(1,4,GL_FLOAT,GL_FALSE,sizeof(UiVertex),(void*)offsetof(UiVertex,c));
        glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDrawArrays(GL_TRIANGLES,0,GLsizei(vertices.size()));glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);
    }
};
