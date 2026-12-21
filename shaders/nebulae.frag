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
#include "stellar_volume.glsl"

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
    vec3 ray=viewRay(screenUV);
    vec3 rd=basis*ray;
    // This pass uses premultiplied alpha over the main HDR pass. Leave
    // nearby stellar photospheres and planetary surfaces unobscured.
    float foreground=1.;
    for(uint i=0u;i<f.counts.w;++i){
        vec4 sphere=f.obj[i].pos;
        float type=f.obj[i].info.x;
        if(type>=20.||sphere.w<=0.)continue;
        float depth=dot(sphere.xyz,ray);
        if(depth<=0.||depth>length(body.pos.xyz)+body.pos.w)continue;
        float radius=sphere.w*(type==0.?2.598076:1.);
        float miss=length(cross(ray,sphere.xyz));
        float filterRadius=max(1.e-23,depth*f.eye.w/f.screen.y);
        float edge=max(radius,type==1.?1.85*filterRadius:0.);
        foreground=min(foreground,smoothstep(edge-filterRadius,edge+filterRadius,miss));
    }
    if(foreground<=0.){layer=vec4(0.);return;}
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
    // Lower exposure inside bright emission gas so nearby sources
    // remain separable even in the central cavity.
    if(kind>=35&&kind<=42)
        integrated.rgb*=mix(.22,1.,smoothstep(.12,1.16,length(ro)));
    if(dot(offset,offset)<1.)
        integrated.rgb+=volumeStars(ro,rd,pixel,kind,body.info.w,quality,integrated.a);
    if(f.nebula.z>.001&&kind!=32)
        integrated.rgb+=(1.-sat(integrated.a))*f.nebula.z*stellarBackdrop(rd,pixel,kind,body.info.w)*mix(.32,1.,smoothstep(1.,3.2,length(ro)));
    integrated*=f.nebula.y;
    // The cloud surrounds the system. Retain its background through
    // the local orbit transition while resolving nearby light sources.
    if(f.transit.y>0.)foreground*=.58;
    layer=foreground*vec4(max(integrated.rgb,vec3(0.)),mix(dim,1.,sat(integrated.a)));
}
