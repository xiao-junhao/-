#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

class Camera {
public:
    glm::vec3 position{5.1f,1.65f,5.1f};
    float yaw=-90.0f,pitch=0.0f;
    glm::vec3 front()const{
        return glm::normalize(glm::vec3(std::cos(glm::radians(yaw))*std::cos(glm::radians(pitch)),std::sin(glm::radians(pitch)),std::sin(glm::radians(yaw))*std::cos(glm::radians(pitch))));
    }
    glm::vec3 right()const{return glm::normalize(glm::cross(front(),glm::vec3(0,1,0)));}
    glm::mat4 view()const{return glm::lookAt(position,position+front(),glm::vec3(0,1,0));}
    void look(float dx,float dy){yaw+=dx*0.085f;pitch=std::clamp(pitch+dy*0.085f,-78.0f,78.0f);}
};
