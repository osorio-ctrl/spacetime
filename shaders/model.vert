#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location=0) in vec3 xyz;
layout(location=1) in vec2 tex;
layout(location=2) in uint style;
layout(location=3) in vec3 normal;
layout(location=4) in float weight;
layout(location=0) out vec3 p;
layout(location=1) out vec3 tint;
layout(location=2) out vec2 uv;
layout(location=3) flat out uint mat;
layout(location=4) out vec3 N;
layout(location=5) out float bone;
void main(){
    gl_Position=projectPoint(xyz-f.eye.xyz);
    gl_Position.z=.009;
    mat=style>>24;
    if(gl_InstanceIndex!=0){
        mat=99u;
        gl_Position.z=f.geo.x==2.?gl_Position.w*.99:.009016;
    }
    p=xyz;
    tint=vec3((style>>16)&255u,(style>>8)&255u,style&255u)/255.;
    uv=tex; N=normal; bone=weight;
}
