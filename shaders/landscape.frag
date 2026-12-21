#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "noise.glsl"
layout(location=0) in vec2 screenUV;
layout(location=0) out vec4 radiant;
layout(std430,set=0,binding=11) readonly buffer Columns {vec4 cells[9216];vec4 extra[9216];} water;
#include "landscape_micro.glsl"
#include "sky_air.glsl"
#include "sky_clouds.glsl"
#include "landscape.glsl"
void main(){
    radiant=vec4(max(landscape(viewRay(screenUV)),vec3(0.)),1.);
}
