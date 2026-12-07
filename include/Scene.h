#pragma once
#include "World.h"
#include "Mesh.h"
#include "Glyphs.h"
#include <string>

inline void wallText(Mesh& mesh,glm::vec3 origin,glm::vec3 right,const std::string& text,float size,float material){
    for(char c:text){auto rows=glyph(c);for(int j=0;j<7;j++)for(int i=0;i<5;i++)if(rows[j]&(1<<(4-i))){
        glm::vec3 a=origin+right*(i*size)+glm::vec3(0,(6-j)*size,0);
        mesh.quad(a,a+right*size,a+right*size+glm::vec3(0,size,0),a+glm::vec3(0,size,0),material);
    }origin+=right*6.0f*size;}
}
inline void buildScene(const World& world,Mesh& mesh){
    mesh.vertices.clear();float t=World::Tile,h=World::Height;
    for(int z=0;z<World::Size;z++)for(int x=0;x<World::Size;x++)if(world.open(x,z)){
        float x0=x*t,x1=(x+1)*t,z0=z*t,z1=(z+1)*t,y0=world.floor(x0),y1=world.floor(x1);
        mesh.quad({x0,y0,z0},{x0,y0,z1},{x1,y1,z1},{x1,y1,z0},0,{t,t});
        mesh.quad({x0,y0+h,z1},{x0,y0+h,z0},{x1,y1+h,z0},{x1,y1+h,z1},2,{t,t});
        for(int side=0;side<4;side++){
            auto d=World::directions[side];if(world.open(x+d.x,z+d.z))continue;
            glm::vec3 a,b;
            if(side==0){a={x1,y1,z1};b={x1,y1,z0};}
            if(side==1){a={x0,y0,z1};b={x1,y1,z1};}
            if(side==2){a={x0,y0,z0};b={x0,y0,z1};}
            if(side==3){a={x1,y1,z0};b={x0,y0,z0};}
            mesh.quad(b,a,a+glm::vec3(0,h,0),b+glm::vec3(0,h,0),1,{t,h});
            // Flush sealed doors, behind the collision boundary, never inside walkable space.
            if((x*17+z*11+side*3)%19==0 && world.floor(x0)==world.floor(x1)){
                glm::vec3 along=glm::normalize(b-a),inward=-glm::normalize(glm::cross(b-a,glm::vec3(0,1,0)));
                glm::vec3 mid=(a+b)*0.5f+inward*0.015f;
                glm::vec3 lo=mid-along*0.52f,hi=mid+along*0.52f;
                mesh.quad(lo,hi,hi+glm::vec3(0,2.35f,0),lo+glm::vec3(0,2.35f,0),4);
                wallText(mesh,mid+along*0.39f+glm::vec3(0,2.02f,0)+inward*0.01f,-along,"0"+std::to_string((x+z)%9+1),0.045f,6);
                glm::vec3 handle=mid+along*0.35f+glm::vec3(0,1.1f,0)+inward*0.02f;
                mesh.quad(handle,handle+along*0.09f,handle+along*0.09f+glm::vec3(0,0.045f,0),handle+glm::vec3(0,0.045f,0),7);
            }
            if((x+z+side)%13==0){
                glm::vec3 along=glm::normalize(b-a),inward=-glm::normalize(glm::cross(b-a,glm::vec3(0,1,0)));
                std::string label=x<8?"ANNEX 01":x<12?"RAMP +":"ANNEX 03";
                wallText(mesh,(a+b)*0.5f+along*0.7f+glm::vec3(0,2.45f,0)+inward*0.02f,-along,label,0.027f,5);
            }
        }
    }
    for(auto c:world.lamps){
        auto mid=world.center(c);float x=mid.x,z=mid.z;
        float left=x-0.24f,right=x+0.24f,front=z-0.8f,back=z+0.8f;
        // Sloped fixtures track the exact ceiling profile, never lower than head height.
        float yl=world.floor(left)+h-0.035f,yr=world.floor(right)+h-0.035f;
        mesh.quad({left,yl,back},{left,yl,front},{right,yr,front},{right,yr,back},3,{0.48f,1.6f});
        mesh.quad({left-0.045f,yl+0.009f,back+0.045f},{left-0.045f,yl+0.009f,front-0.045f},{right+0.045f,yr+0.009f,front-0.045f},{right+0.045f,yr+0.009f,back+0.045f},5);
    }
    mesh.upload();
}
