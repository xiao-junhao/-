#version 330 core
layout(location=0) in vec3 aPosition;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aUV;
layout(location=3) in float aMaterial;
out vec3 worldPosition;
out vec3 normal;
out vec2 uv;
flat out int material;
uniform mat4 view;
uniform mat4 projection;
void main(){
    worldPosition=aPosition;normal=aNormal;uv=aUV;material=int(aMaterial+0.5);
    gl_Position=projection*view*vec4(aPosition,1.0);
}
