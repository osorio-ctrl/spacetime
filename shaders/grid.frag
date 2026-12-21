#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location=0) in vec3 light;
layout(location=1) in vec3 rel;
layout(location=2) in float across;
layout(location=0) out vec4 color;
void main(){
    vec3 v=normalize(rel);
    for(uint i=0u;i<min(f.counts.w,16u);i++){
        vec4 p=f.obj[i].pos;
        if(f.obj[i].info.x>=20.) continue;
        float t=dot(p.xyz,v);
        bool clouds=(f.state.x==21u||f.state.x==19u)&&i==0u;
        if(t>0.&&(clouds||t<length(rel)+p.w)&&length(p.xyz-t*v)<p.w*(clouds?1.105:1.015)) discard;
    }
    float gain=f.state.x==2u?1.-.96*smoothstep(1.e5,8.e6,f.focus.w):1.;
    color=vec4(gain*light*exp(-3.6*across*across),0.);
}
