#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "noise.glsl"
#include "quasar.glsl"
#include "remnant.glsl"
#include "planetary.glsl"
#include "pillars.glsl"
#include "clouds.glsl"
#include "hand.glsl"
#include "starfield.glsl"

layout(location=0) in vec2 screenUV;
layout(location=0) out vec4 layer;

void main(){
    Object body=f.obj[int(f.nebula.x)-1];
    // Fixed object frame, north up on first visit. Body-relative translation
    // was performed in double precision before uploading the uniform.
    vec3 back=-normalize(body.pos.xyz+f.eye.xyz);
    vec3 east=normalize(cross(vec3(0.,1.,0.),back));
    mat3 basis=transpose(mat3(east,cross(back,east),back));
    vec3 ro=basis*(-body.pos.xyz/body.pos.w);
    vec3 rd=basis*viewRay(screenUV);
    mat2 spin=rotate2(body.info.z);
    ro.xz=spin*ro.xz; rd.xz=spin*rd.xz;
    float at=max(0.,-dot(rd,ro));
    vec3 offset=ro+rd*at;
    int kind=int(body.info.x);
    int quality=int(f.state.w);
    float pixel=2.*f.eye.w/f.screen.y;
    // Reduce the exposure of unrelated background sources in close-up.
    float dim=f.nebula.z*(kind==32?.993:.945);
    vec4 integrated=vec4(0.);
    if(dot(offset,offset)<1.){
        if(kind==32)integrated=quasar(ro,rd,pixel,f.screen.z,quality);
        else if(kind==33)integrated=remnant(ro,rd,pixel,f.screen.z,quality);
        else if(kind==35)integrated=pillars(ro,rd,pixel,f.screen.z,quality);
        else if(kind==43)integrated=pulsarHand(ro,rd,pixel,f.screen.z,quality);
        else if(kind>=36)integrated=luminousCloud(kind,body.info.w,ro,rd,pixel,f.screen.z,quality);
        else integrated=planetaryShell(kind,ro,rd,pixel,f.screen.z,quality);
    }
    if(f.nebula.z>.001&&kind!=32)
        integrated.rgb+=(1.-sat(integrated.a))*f.nebula.z*stellarBackdrop(rd,pixel,kind,body.info.w);
    integrated*=f.nebula.y;
    layer=vec4(max(integrated.rgb,vec3(0.)),mix(dim,1.,sat(integrated.a)));
}
