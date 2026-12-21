#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "noise.glsl"
#include "sky_air.glsl"
#include "sky_ground.glsl"
#include "sky_clouds.glsl"
layout(location=0) in vec2 screenUV;
layout(location=0) out vec4 radiant;
void main(){
    vec3 rd=viewRay(screenUV);
    vec3 ro=f.eye.xyz;
    vec3 sun=f.skySun.xyz;
    int profile=int(f.sky.x),kind=int(f.sky.y);
    vec3 color=vec3(-1.);
    if(rd.y<.12 && (kind<6||kind>9)){
        vec3 tangent=normalize(vec3(rd.x,.001,rd.z));
        color=skyGround(ro,rd,sun,panoramaAir(tangent,sun,profile,kind),profile,kind,f.sky.z,f.sky.w);
    }
    if(color.x<0.)color=panoramaClouds(ro,rd,sun,profile,kind,f.sky.z,f.sky.w,int(f.state.w));
    else color*=.009+.991*smoothstep(-.185,-.018,sun.y);
    // A camera with partial exposure compensation retains the difference
    // between an inner planet and a more weakly illuminated outer planet.
    float exposure=clamp(pow(max(.0001,f.skySun.w),.19),.23,1.87);
    radiant=vec4(max(color*exposure,vec3(0.)),1.);
}
