#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location=0) in vec3 xyz;
layout(location=1) in vec2 tex;
layout(location=2) in uint style;
layout(location=3) in uint group;
layout(location=4) flat out uint groupId;
layout(location=0) out vec3 p;
layout(location=1) out vec3 tint;
layout(location=2) out vec2 uv;
layout(location=3) flat out uint mat;
void main(){
    groupId=group;
    vec3 world=xyz;
    if(group>0u){
        vec4 shift=f.shifts[group];
        if(group>=64u && abs(shift.w)>.00001){
            vec3 centre=f.centres[group-64u].xyz;
            vec3 q=world-centre;
            vec3 axis=normalize(vec3(1.,.8,float(int(group%5u)-2)*.73));
            float c=cos(shift.w),s=sin(shift.w);
            world=centre+q*c+cross(axis,q)*s+axis*dot(axis,q)*(1.-c);
        }
        world+=shift.xyz;
    }
    if((style>>24)==9u){
        float gust=sin(.49*world.x+world.z*.18+f.sky.w*2.8);
        world.x+=gust*(.052+.39*max(f.storm.y,f.transit.z));
    }
    // Tangent ENU patch with +Z south. Match the planet's curvature.
    world.y-=dot(world.xz,world.xz)/12742000.;
    gl_Position=projectPoint(world-f.eye.xyz);
    gl_Position.z=.065; // Reversed infinite depth, near plane in metres.
    p=world;
    uv=tex;
    tint=vec3((style>>16)&255u,(style>>8)&255u,style&255u)/255.;
    mat=style>>24;
}
