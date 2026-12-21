#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location=0) in vec3 xyz;
layout(location=1) in vec2 tex;
layout(location=2) in uint style;
layout(location=3) in uvec4 tag;
layout(location=5) out vec3 sheet;
layout(location=4) flat out uint groupId;
layout(location=0) out vec3 p;
layout(location=1) out vec3 tint;
layout(location=2) out vec2 uv;
layout(location=3) flat out uint mat;
void main(){
    uint group=tag.x;
    groupId=group;
    mat=style>>24;
    sheet=vec3(float(tag.y==2u||tag.y==3u),float(tag.y>2u),float(tag.y!=0u));
    vec3 world=xyz;
    if(mat>=20u&&mat<=23u){
        // Coordinates run continuously across the seven hinges.
        sheet.xy=tex;
        vec4 hinges=f.wake[tag.z+(mat>=22u?8u:0u)];
        vec2 offset=(mat&1u)==0u?hinges.xy:hinges.zw;
        world.y+=offset.y;
        world[(tag.w&1u)==0u?2:0]+=tag.w<2u?offset.x:-offset.x;
    }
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
        world.x+=gust*(.031+.21*max(f.storm.y,f.transit.z))+.24*f.wake[7].x;
        world.z+=.09*f.wake[6].x;
    }
    // Tangent ENU patch with +Z south. Match the planet's curvature.
    world.y-=dot(world.xz,world.xz)/12742000.;
    gl_Position=projectPoint(world-f.eye.xyz);
    gl_Position.z=.065; // Reversed infinite depth, near plane in metres.
    p=world;
    uv=tex;
    tint=vec3((style>>16)&255u,(style>>8)&255u,style&255u)/255.;
}
