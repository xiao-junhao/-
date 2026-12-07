#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>
#include <cstddef>

struct Vertex{glm::vec3 p,n;glm::vec2 uv;float material;};
class Mesh {
    GLuint vao=0,vbo=0;
public:
    std::vector<Vertex> vertices;
    void quad(glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,float material,glm::vec2 scale={1,1}){
        glm::vec3 normal=glm::normalize(glm::cross(b-a,c-a));
        vertices.insert(vertices.end(),{{a,normal,{0,0},material},{b,normal,{scale.x,0},material},{c,normal,scale,material},
            {a,normal,{0,0},material},{c,normal,scale,material},{d,normal,{0,scale.y},material}});
    }
    void box(glm::vec3 lo,glm::vec3 hi,float material){
        quad({lo.x,lo.y,lo.z},{lo.x,lo.y,hi.z},{hi.x,lo.y,hi.z},{hi.x,lo.y,lo.z},material);
        quad({lo.x,hi.y,lo.z},{hi.x,hi.y,lo.z},{hi.x,hi.y,hi.z},{lo.x,hi.y,hi.z},material);
        quad({lo.x,lo.y,lo.z},{hi.x,lo.y,lo.z},{hi.x,hi.y,lo.z},{lo.x,hi.y,lo.z},material);
        quad({hi.x,lo.y,hi.z},{lo.x,lo.y,hi.z},{lo.x,hi.y,hi.z},{hi.x,hi.y,hi.z},material);
        quad({lo.x,lo.y,hi.z},{lo.x,lo.y,lo.z},{lo.x,hi.y,lo.z},{lo.x,hi.y,hi.z},material);
        quad({hi.x,lo.y,lo.z},{hi.x,lo.y,hi.z},{hi.x,hi.y,hi.z},{hi.x,hi.y,lo.z},material);
    }
    void upload(){
        if(!vao)glGenVertexArrays(1,&vao);if(!vbo)glGenBuffers(1,&vbo);
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Vertex),vertices.data(),GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,p));
        glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,n));
        glEnableVertexAttribArray(2);glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,uv));
        glEnableVertexAttribArray(3);glVertexAttribPointer(3,1,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,material));
        glBindVertexArray(0);
    }
    void draw()const{glBindVertexArray(vao);glDrawArrays(GL_TRIANGLES,0,GLsizei(vertices.size()));}
    ~Mesh(){if(vbo)glDeleteBuffers(1,&vbo);if(vao)glDeleteVertexArrays(1,&vao);}
};
