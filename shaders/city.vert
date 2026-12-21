#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location=0) in vec3 xyz;
layout(location=1) in vec2 tex;
layout(location=2) in uint style;
layout(location=0) out vec3 p;
layout(location=1) out vec3 tint;
layout(location=2) out vec2 uv;
layout(location=3) flat out uint mat;
void main(){
    gl_Position=projectPoint(xyz-f.eye.xyz);
    gl_Position.z=.065; // Reversed infinite depth, near plane in metres.
    p=xyz;
    uv=tex;
    tint=vec3((style>>16)&255u,(style>>8)&255u,style&255u)/255.;
    mat=style>>24;
}
