#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

// GLSL is always read from separate files at runtime.
class Shader {
    GLuint program_=0;
    static std::string read(const std::filesystem::path& path) {
        std::ifstream file(path);
        if(!file) throw std::runtime_error("Cannot read shader: "+path.string());
        std::ostringstream out;out<<file.rdbuf();return out.str();
    }
    static GLuint compile(GLenum type,const std::filesystem::path& path) {
        auto source=read(path);const char* data=source.c_str();
        GLuint shader=glCreateShader(type);glShaderSource(shader,1,&data,nullptr);glCompileShader(shader);
        GLint success=0;glGetShaderiv(shader,GL_COMPILE_STATUS,&success);
        if(!success){char log[8192]={};glGetShaderInfoLog(shader,sizeof(log),nullptr,log);glDeleteShader(shader);throw std::runtime_error(path.string()+"\n"+log);}
        return shader;
    }
public:
    Shader(const std::filesystem::path& vertex,const std::filesystem::path& fragment) {
        auto vs=compile(GL_VERTEX_SHADER,vertex);GLuint fs=0;
        try{fs=compile(GL_FRAGMENT_SHADER,fragment);}catch(...){glDeleteShader(vs);throw;}
        program_=glCreateProgram();glAttachShader(program_,vs);glAttachShader(program_,fs);glLinkProgram(program_);
        glDeleteShader(vs);glDeleteShader(fs);
        GLint success=0;glGetProgramiv(program_,GL_LINK_STATUS,&success);
        if(!success){char log[8192]={};glGetProgramInfoLog(program_,sizeof(log),nullptr,log);glDeleteProgram(program_);program_=0;throw std::runtime_error(std::string("Shader link: ")+log);}
    }
    ~Shader(){if(program_)glDeleteProgram(program_);}
    Shader(const Shader&)=delete;Shader& operator=(const Shader&)=delete;
    void use()const{glUseProgram(program_);}
    GLint location(const std::string& name)const{return glGetUniformLocation(program_,name.c_str());}
    void set(const std::string& n,int v)const{glUniform1i(location(n),v);}
    void set(const std::string& n,float v)const{glUniform1f(location(n),v);}
    void set(const std::string& n,const glm::vec3& v)const{glUniform3fv(location(n),1,glm::value_ptr(v));}
    void set(const std::string& n,const glm::mat4& v)const{glUniformMatrix4fv(location(n),1,GL_FALSE,glm::value_ptr(v));}
};
