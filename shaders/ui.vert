#version 330 core
layout(location=0) in vec2 aPosition;
layout(location=1) in vec4 aColor;
uniform vec2 screen;
out vec4 color;
void main(){gl_Position=vec4(aPosition.x/screen.x*2.0-1.0,1.0-aPosition.y/screen.y*2.0,0,1);color=aColor;}
