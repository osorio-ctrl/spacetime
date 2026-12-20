#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#define PARTICLE_ACCESS readonly
#include "particle.glsl"

struct Star { vec4 positionLum; vec4 rgbSize; };
layout(std430,set=0,binding=5) readonly buffer Stars { Star stars[]; };
layout(location=0) out vec2 local;
layout(location=1) flat out vec3 energy;

const vec2 corners[6]=vec2[6](vec2(-1,-1),vec2(1,-1),vec2(-1,1),
                              vec2(-1,1),vec2(1,-1),vec2(1,1));
const float auPerPc=206264.806;
const vec3 cool=vec3(.56,.73,1.);
const vec3 warm=vec3(1.,.69,.42);

// Radius in physical pixels. Preserve integrated energy when stretching
// a particle along its projected velocity during the virtual exposure.
void sprite(vec4 clip, vec3 color, float radius, vec2 trail) {
    if (clip.w<=0. || any(greaterThan(abs(clip.xy),vec2(clip.w*1.15)))) return;
    vec2 q=corners[gl_VertexIndex];
    float motion=length(trail);
    vec2 axis=motion>.001?trail/motion:vec2(1.,0.);
    float halfLength=radius+min(motion,7.);
    vec2 delta=q.x*halfLength*axis+q.y*radius*vec2(-axis.y,axis.x);
    clip.xy+=delta*(2.*clip.w/f.screen.xy);
    gl_Position=clip;
    energy=color*(radius/halfLength);
    local=q;
}

void catalog(uint i, float focal, float px) {
    Star s=stars[i];
    bool solar=f.state.x==1u;
    vec3 rel=s.positionLum.xyz-f.eye.xyz/(solar?auPerPc:1.);
    vec4 clip=projectPoint(rel);
    if (clip.w<=0. || any(greaterThan(abs(clip.xy),vec2(clip.w*1.1)))) return;
    float d2=max(dot(rel,rel),1.e-28);
    vec3 rgb=s.rgbSize.rgb;
    if (s.rgbSize.w>=1.) {
        if (solar) return;
        // Spectroscopic positions. Radiometry and apparent width are illustrative.
        float fade=smoothstep(1.e5,9.e5,length(f.eye.xyz));
        float size=s.rgbSize.w*focal/clip.w;
        float power=fade*(s.rgbSize.w>1.? .21:.28)*s.positionLum.w;
        power*=1./(1.+d2*3.e-20);
        if (power<.001) return;
        sprite(clip,rgb*power,clamp(size,1.38*px,10.),vec2(0.));
    } else {
        // Stellar flux in units of L_sun/pc². Compress to fit the HDR bloom.
        float flux=max(s.positionLum.w,0.)/d2;
        if (flux<4.e-7) return;
        float power=clamp(2.6*pow(flux,.37),.007,16.);
        float width=clamp(1.39+.22*power,1.39,3.2)*px;
        sprite(clip,rgb*power,width,vec2(0.));
    }
}

void main() {
    gl_Position=vec4(2.,2.,.5,1.);
    energy=vec3(0.);
    local=vec2(0.);
    uint id=gl_InstanceIndex;
    float focal=.5*f.screen.y/f.eye.w;
    float px=clamp(min(f.screen.x,f.screen.y)/840.,.82,1.5);
    if (id>=f.counts.x) {
        catalog(id-f.counts.x,focal,px);
        return;
    }
    Particle a=p[id];
    if (a.vL.w<=0.) return;
    uint mode=f.state.x;
    vec3 rel=a.xT.xyz+(mode==0u?f.obj[0].pos.xyz:-f.eye.xyz);
    vec4 clip=projectPoint(rel);
    if (clip.w<=0. || any(greaterThan(abs(clip.xy),vec2(clip.w*1.15)))) return;
    float t=a.xT.w;
    float grain=uniformSample(id+5231u);
    float sparkle=grain*grain*grain*grain;
    float countGain=32768./max(float(f.counts.x),1.);
    float radius=1.44*px;
    float proj=focal/clip.w;
    vec3 color;
    vec2 trail=vec2(0.);
    if (mode==0u) {
        if (donor(id)) {
            float visible=.032+.968*smoothstep(.12,.74,f.params.x);
            float kernel=proj*sqrt(countGain)*.020;
            radius=clamp(kernel,1.72*px,8.);
            float thin=clamp(kernel/radius,.12,1.);
            float lum=(.135+1.8*sparkle)*(.42+t)*visible*thin;
            color=mix(vec3(1.,.44,.14),vec3(1.,.94,.82),t)*lum;
        } else {
            float lum=(.009+.28*sparkle)*(.23+t*t);
            color=mix(warm,vec3(1.,.93,.82),t)*lum*countGain*clamp(proj/38.,.25,1.);
        }
        vec3 v=a.vL.xyz;
        // Time derivative of perspective projection (including depth change).
        v-=rel*(dot(v,f.forward.xyz)/clip.w);
        trail=vec2(dot(v,f.right.xyz),-dot(v,f.up.xyz))*proj*.0055;
        color*=smoothstep(.7,3.5,clip.w)*(1.-smoothstep(65.,180.,clip.w));
    } else if (mode==1u) {
        float fade=1.-smoothstep(27.,95.,clip.w/t);
        vec3 grains=mix(vec3(1.,.79,.59),cool,smoothstep(2.,4.5,t));
        color=grains*(.018+.56*sparkle)*fade*countGain*a.vL.w;
    } else if (mode==2u) {
        float fade=1.-smoothstep(25000.,165000.,length(f.eye.xyz));
        color=mix(warm,cool,smoothstep(.03,.42,t))*(.033+.38*sparkle)*countGain*fade;
    } else if(mode==3u) {
        vec3 grains=mix(vec3(1.,.73,.46),vec3(.65,.79,1.),smoothstep(2.,6.8,t));
        float fade=1.-smoothstep(33.,124.,clip.w);
        float dim=.40+.60*smoothstep(1.,5.5,t);
        float weight=(.024+.34*sparkle)*sqrt(countGain)*a.vL.w*dim;
        radius=clamp((.97+.48*grain)*px,.94,2.2);
        color=grains*weight*fade;
        vec3 v=a.vL.xyz-rel*(dot(a.vL.xyz,f.forward.xyz)/clip.w);
        trail=vec2(dot(v,f.right.xyz),-dot(v,f.up.xyz))*proj*.006;
    } else {
        color=mix(warm,cool,t)*(.019+.32*sparkle)*countGain;
        if (mode==4u || mode==6u) {
            color*=a.vL.w>1. ? (.43+2.9*f.params.x):.27;
            trail=vec2(dot(a.vL.xyz,f.right.xyz),-dot(a.vL.xyz,f.up.xyz))*proj*.007;
        }
        color*=1.-smoothstep(34.,130.,clip.w);
    }
    if (max(max(color.r,color.g),color.b)<.001) return;
    sprite(clip,color,radius,trail);
}
