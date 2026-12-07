#pragma once
#include <glm/glm.hpp>
#include <algorithm>
#include <array>
#include <cstdint>
#include <queue>
#include <random>
#include <vector>
#include <cmath>
#include <stdexcept>

struct Cell {int x,z; bool operator==(const Cell& other)const{return x==other.x&&z==other.z;}};
class World {
public:
    static constexpr int Size=23;
    static constexpr float Tile=3.4f,Height=3.1f,Eye=1.64f,Radius=0.25f;
    std::array<int,Size*Size> cells{};
    uint32_t seed=0;
    Cell spawn{1,1};
    std::vector<Cell> lamps;
    static constexpr std::array<Cell,4> directions={Cell{1,0},Cell{0,1},Cell{-1,0},Cell{0,-1}};
    bool open(int x,int z)const{return x>=0&&z>=0&&x<Size&&z<Size&&cells[z*Size+x]!=0;}
    float floor(float x)const{return std::clamp((x-8*Tile)/(4*Tile),0.0f,1.0f)*2.4f;}
    glm::vec3 center(Cell c)const{float x=(c.x+0.5f)*Tile;return {x,floor(x)+Eye,(c.z+0.5f)*Tile};}
    int degree(Cell c)const{int n=0;for(auto d:directions)n+=open(c.x+d.x,c.z+d.z);return n;}
    void generate(uint32_t newSeed){
        seed=newSeed;cells.fill(0);lamps.clear();std::mt19937 random(seed);
        std::vector<Cell> stack{spawn};cells[spawn.z*Size+spawn.x]=1;
        while(!stack.empty()){
            Cell here=stack.back();auto choices=directions;std::shuffle(choices.begin(),choices.end(),random);bool extended=false;
            for(auto d:choices){Cell next{here.x+d.x*2,here.z+d.z*2};
                if(next.x<1||next.z<1||next.x>=Size-1||next.z>=Size-1||open(next.x,next.z))continue;
                cells[(here.z+d.z)*Size+here.x+d.x]=1;cells[next.z*Size+next.x]=1;stack.push_back(next);extended=true;break;
            }if(!extended)stack.pop_back();
        }
        // Add a few loops; the original spanning maze guarantees connectivity.
        for(int i=0;i<14;i++){int x=2+int(random()%(Size-4)),z=2+int(random()%(Size-4));
            if(!open(x,z)&&((open(x-1,z)&&open(x+1,z))||(open(x,z-1)&&open(x,z+1))))cells[z*Size+x]=1;
        }
        // A small waiting room and a cross junction provide breathing space.
        for(auto room:std::array<Cell,2>{Cell{3,3},Cell{17,17}})
            for(int dz=-1;dz<=1;dz++)for(int dx=-1;dx<=1;dx++)cells[(room.z+dz)*Size+room.x+dx]=1;
        for(int z=1;z<Size-1;z++)for(int x=1;x<Size-1;x++)
            if(open(x,z)&&(((x+z)%4==2)||degree({x,z})>=3))lamps.push_back({x,z});
        if(lamps.size()<2)throw std::runtime_error("Generator did not produce enough lights");
    }
    bool valid(float x,float z)const{
        int minX=int(std::floor((x-Radius)/Tile)),maxX=int(std::floor((x+Radius)/Tile));
        int minZ=int(std::floor((z-Radius)/Tile)),maxZ=int(std::floor((z+Radius)/Tile));
        for(int iz=minZ;iz<=maxZ;iz++)for(int ix=minX;ix<=maxX;ix++)if(!open(ix,iz)){
            float closestX=std::clamp(x,ix*Tile,(ix+1)*Tile),closestZ=std::clamp(z,iz*Tile,(iz+1)*Tile);
            float dx=x-closestX,dz=z-closestZ;
            if(dx*dx+dz*dz<Radius*Radius)return false;
        }return true;
    }
    glm::vec3 move(glm::vec3 position,glm::vec2 delta)const{
        // Substeps prevent tunneling even after an unusually long rendered frame.
        int steps=std::max(1,int(std::ceil(glm::length(delta)/0.07f)));delta/=float(steps);
        for(int i=0;i<steps;i++){
            if(valid(position.x+delta.x,position.z))position.x+=delta.x;
            if(valid(position.x,position.z+delta.y))position.z+=delta.y;
        }position.y=floor(position.x)+Eye;return position;
    }
    std::vector<Cell> route(Cell from,Cell to)const{
        std::array<int,Size*Size> parent;parent.fill(-1);int start=from.z*Size+from.x,target=to.z*Size+to.x;
        std::queue<int> queue;queue.push(start);parent[start]=start;
        while(!queue.empty()&&parent[target]<0){int at=queue.front();queue.pop();Cell c{at%Size,at/Size};
            for(auto d:directions){Cell next{c.x+d.x,c.z+d.z};int id=next.z*Size+next.x;
                if(open(next.x,next.z)&&parent[id]<0){parent[id]=at;queue.push(id);}}
        }
        if(parent[target]<0)return {};
        std::vector<Cell> result;for(int at=target;;at=parent[at]){result.push_back({at%Size,at/Size});if(at==start)break;}
        std::reverse(result.begin(),result.end());return result;
    }
};
