#version 330 core
in vec3 worldPosition;
in vec3 normal;
in vec2 uv;
flat in int material;
out vec4 FragColor;
uniform vec3 cameraPosition;
uniform float time;
uniform float fogDensity;
uniform int lightCount;
uniform vec3 lightPosition[16];
uniform vec3 lightColor[16];
uniform int maze[529];
uniform float tileSize;
float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float noise(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.0-2.0*f);return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+vec2(1,1)),f.x),f.y);}
float fbm(vec2 p){return noise(p)*0.58+noise(p*2.03)*0.28+noise(p*4.01)*0.14;}
bool blocked(vec3 start,vec3 finish){
    // Visibility through the same generated grid used for collisions.
    vec2 a=start.xz/tileSize,b=finish.xz/tileSize;
    int count=int(clamp(ceil(length(b-a)*3.0),2.0,24.0));
    for(int k=1;k<24;k++){
        if(k>=count)break;ivec2 c=ivec2(floor(mix(a,b,float(k)/float(count))));
        if(c.x<0||c.y<0||c.x>=23||c.y>=23)return true;
        if(maze[c.y*23+c.x]==0)return true;
    }return false;
}
void main(){
    vec3 n=normalize(normal);vec3 base;float rough=1.0;
    float grime=fbm(uv*0.43);
    if(material==0){
        vec2 weave=uv*115.0;
        float fibers=hash(floor(weave))*0.18+0.035*sin(weave.x*2.1)*sin(weave.y*2.3);
        base=vec3(0.29,0.255,0.16)*(0.76+grime*0.32+fibers);
        float worn=smoothstep(0.35,0.8,fbm(uv*1.2));base*=1.0-worn*0.16;
        if(worldPosition.x>40.8)base*=vec3(0.8,0.91,1.05);
    }else if(material==1){
        float stripes=0.035*sin(uv.x*36.96);
        vec2 diamond=abs(fract(uv*vec2(3.0,2.4))-0.5);
        float motif=1.0-smoothstep(0.07,0.095,abs(diamond.x+diamond.y-0.36));
        base=vec3(0.72,0.65,0.36)*(0.86+grime*0.16+stripes-motif*0.09);
        float stain=smoothstep(0.54,0.8,fbm(uv*1.8));base*=1.0-stain*0.24;
        if(uv.y<0.13)base=vec3(0.24,0.23,0.15);
        if(uv.y>2.94)base*=0.67;
    }else if(material==2){
        vec2 grid=abs(fract(worldPosition.xz/0.85)-0.5);
        float seam=smoothstep(0.468,0.495,max(grid.x,grid.y));
        base=mix(vec3(0.67,0.66,0.53)*(0.87+0.15*hash(floor(worldPosition.xz/0.85))),vec3(0.24,0.25,0.2),seam);
        base*=0.9+0.12*grime;
    }else if(material==3){
        // Local emission only: bounded modulation, never a full-screen flash.
        float flicker=0.97+0.022*sin(time*1.7+worldPosition.x*0.73)*sin(time*2.3);
        float ribs=0.92+0.08*sin(uv.y*95.0);
        vec3 emission=worldPosition.x>40.8?vec3(0.65,0.88,0.87):vec3(1.0,0.93,0.64);
        FragColor=vec4(emission*flicker*ribs,1);return;
    }else if(material==4){base=vec3(0.09,0.12,0.1);}
    else if(material==5){base=vec3(0.18,0.22,0.18);}
    else if(material==6){FragColor=vec4(0.58,0.81,0.62,1);return;}
    else {base=vec3(0.55,0.36,0.16);}
    vec3 illumination=vec3(0.055,0.052,0.033);
    for(int i=0;i<16;i++){
        if(i>=lightCount)break;
        vec3 delta=lightPosition[i]-worldPosition;float d=length(delta);
        float attenuation=1.0/(1.0+0.18*d+0.11*d*d);
        if(d<14.0 && !blocked(worldPosition+n*0.025,lightPosition[i])){
            float diffuse=max(dot(n,delta/max(d,0.001)),0.0);
            float fluctuation=0.975+0.018*sin(time*1.7+lightPosition[i].x*0.73)*sin(time*2.3);
            illumination+=lightColor[i]*(diffuse+0.07)*attenuation*fluctuation;
        }
    }
    vec3 color=base*illumination;
    float dist=length(cameraPosition-worldPosition);
    float fog=1.0-exp(-pow(dist*fogDensity,1.5));
    vec3 fogColor=vec3(0.095,0.105,0.075);
    color=mix(color,fogColor,clamp(fog,0.0,0.985));
    // Gentle tone mapping and gamma correction; no external post-processing.
    color=color/(color+vec3(0.68));color=pow(max(color,0.0),vec3(1.0/2.2));
    FragColor=vec4(color,1.0);
}
