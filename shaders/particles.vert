#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#define PARTICLE_ACCESS readonly
#include "particle.glsl"

struct Star { vec4 positionLum; vec4 rgbSize; };
layout(std430,set=0,binding=5) readonly buffer Stars { Star stars[]; };
layout(location=0) out vec2 local;
layout(location=1) flat out vec3 energy;
layout(location=2) flat out vec4 fracture;
layout(location=3) flat out vec3 sunlight;

bool blocked(vec3 rel,vec4 host) {
    float k=clamp(dot(host.xyz,rel)/max(1.e-28,dot(rel,rel)),0.,1.);
    vec3 d=host.xyz-k*rel;
    return dot(d,d)<host.w*host.w;
}
void faceted(uint id,float weight,vec3 sun,float angle) {
    if(weight<=0.)return;
    fracture=vec4(weight,uniformSample(id+4883u),cos(angle),sin(angle));
    sunlight=vec3(dot(sun,f.right.xyz),-dot(sun,f.up.xyz),-dot(sun,f.forward.xyz));
}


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
    if(solar && f.rings.w>0. && blocked(rel*auPerPc,f.obj[uint(f.rings.x)].pos))return;
    float d2=max(dot(rel,rel),1.e-28);
    vec3 rgb=s.rgbSize.rgb;
    if (s.rgbSize.w>=1.) {
        if (solar) return;
        // Spectroscopic positions. Radiometry and apparent width are illustrative.
        float distancePC=length(f.eye.xyz);
        float fade=smoothstep(1.e5,9.e5,distancePC)*(1.-smoothstep(4.5e9,1.31e10,distancePC));
        float size=s.rgbSize.w*focal/clip.w;
        float power=fade*(s.rgbSize.w>1.? .21:.28)*s.positionLum.w;
        // Reduce blend saturation where deep survey cones collapse
        // to a few pixels at cosmological zoom levels.
        float cone=length(s.positionLum.xyz)/max(1.,distancePC);
        power*=(.018+.982*smoothstep(.06,.79,cone))/(1.+d2*2.e-19);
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
    fracture=vec4(0.);
    sunlight=vec3(0.);
    local=vec2(0.);
    uint id=gl_InstanceIndex;
    float focal=.5*f.screen.y/f.eye.w;
    float px=clamp(min(f.screen.x,f.screen.y)/840.,.82,1.5);
    if(id>=f.counts.x+f.counts.y){
        uint index=id-f.counts.x-f.counts.y;
        if(index>=uint(f.transit.x)){
            index-=uint(f.transit.x);
            uint body=index/48u;
            uint sampleId=index%48u;
            vec4 origin=f.centres[2u*body],motion=f.centres[2u*body+1u];
            vec3 stepDir=normalize(motion.xyz+vec3(1.e-30));
            float u=float(sampleId)/47.;
            vec3 trail=origin.xyz-stepDir*length(origin.xyz)*(.05*u);
            vec4 pos=projectPoint(trail);
            if(pos.w<=0.)return;
            for(uint j=0u;j<f.counts.w;++j){
                if(f.obj[j].info.x<20.&&length(f.obj[j].pos.xyz-origin.xyz)>.001*pos.w&&blocked(trail,f.obj[j].pos))return;
            }
            vec3 rgb=mix(cool,warm,smoothstep(200.,470.,motion.w));
            float power=sampleId==0u?3.8:.091*(1.-u);
            sprite(pos,rgb*power*origin.w,px*(sampleId==0u?3.9:1.23),vec2(0.));
            return;
        }
        vec4 site=f.shifts[index];
        vec4 projected=projectPoint(site.xyz);
        if(projected.w<=0.)return;
        for(uint j=0u;j<f.counts.w;++j){
            if(f.obj[j].info.x<20.&&blocked(site.xyz,f.obj[j].pos))return;
        }
        float seed=uniformSample(id+2311u);
        float code=floor(site.w)-1.;
        bool event=code!=2.;
        vec3 tint=event?mix(vec3(1.,.54,.21),vec3(.33,.74,1.),step(13.,code)):mix(cool,warm,seed);
        float phase=sin(f.params.w*(code==16.?9.:1.8)+seed*18.);
        float brightness=event?1.85+phase*.72+fract(site.w)*15.:.45+1.85*seed;
        sprite(projected,tint*brightness,px*(event?3.6+.29*phase:1.9+seed*.6),vec2(0.));
        return;
    }
    if (id>=f.counts.x) {
        catalog(id-f.counts.x+uint(f.geoView.w),focal,px);
        return;
    }
    Particle a=p[id];
    if (a.vL.w<=0.) return;
    uint mode=f.state.x;
    bool localHit=mode==11u || mode==12u;
    bool planetary=mode==6u || mode==8u || localHit;
    bool stellar=mode==4u || mode==9u;
    uint source=planetary?uint(f.eventData.z):0u;
    vec3 origin=(planetary||stellar||mode==0u)?f.obj[source].pos.xyz:-f.eye.xyz;
    bool weather=mode==1u && a.xT.w==-20.;
    bool ice=mode==1u && !weather && a.xT.w<0.;
    bool transfer=mode==14u||mode==15u;
    bool deposited=planetary&&a.vL.w>=2000.;
    vec3 rel=a.xT.xyz+origin;
    if(transfer)rel=a.xT.xyz+f.obj[0].pos.xyz;
    if(planetary){
        if(deposited){
            if(f.eventData.x-(a.vL.w-2000.)>.68)return;
            rel=origin+a.xT.xyz*f.obj[source].pos.w*1.006;
        }else if(id%32u<8u){
            rel-=(1.-smoothstep(0.,.32,f.eventData.x))*f.wake[1].xyz;
        }
    }
    bool vapor=mode==21u || mode==19u || weather;
    uint vaporHost=weather?uint(f.rings.x):0u;
    if(vapor) {
        vec4 giant=f.obj[vaporHost].pos;
        rel=giant.xyz+giant.w*a.xT.xyz;
        if(blocked(rel,vec4(giant.xyz,.98*giant.w)))return;
        if(mode==21u && f.obj[1].pos.w>0. && blocked(rel,f.obj[1].pos))return;
    }
    if (mode==1u && f.rings.w>0.) {
        vec4 host=f.obj[uint(f.rings.x)].pos;
        if(ice)rel=host.xyz+a.xT.xyz*host.w;
        if(blocked(rel,host))return;
    }
    vec4 clip=projectPoint(rel);
    if (clip.w<=0. || any(greaterThan(abs(clip.xy),vec2(clip.w*1.15)))) return;
    float t=weather?0.:a.xT.w;
    float grain=uniformSample(id+5231u);
    float sparkle=grain*grain*grain*grain;
    float countGain=32768./max(float(f.counts.x),1.);
    float radius=1.44*px;
    float proj=focal/clip.w;
    vec3 color;
    vec2 trail=vec2(0.);
    if(vapor) {
        bool steam=mode==21u && (id&3u)==0u;
        vec3 x=a.xT.xyz;
        float altitude=length(x);
        float visible=smoothstep(.98,1.002,altitude)*(1.-smoothstep(1.072,1.12,altitude));
        if(mode==19u)visible*=smoothstep(.06,.65,f.damage.x);
        if(steam)visible*=smoothstep(.0,.41,a.vL.w)*(1.-smoothstep(.82,1.,a.vL.w));
        if(visible<.001)return;
        if(weather)visible*=a.vL.w;
        vec3 sun=f.primary[vaporHost].xyz;
        float light=max(0.,dot(x/altitude,sun));
        vec3 haze=f.obj[vaporHost].info.x>=8.?vec3(.42,.75,.96):vec3(1.,.82,.65);
        vec3 hot=mix(vec3(1.,.51,.23),vec3(1.,.87,.66),t);
        float glow=.2+.8*light;
        float size=f.obj[vaporHost].pos.w*proj;
        float visibility=visible*countGain;
        if(steam) {
            radius=clamp(size*(.017+.020*(1.-a.vL.w)+.013*grain),2.,18.);
            color=(hot*(.0012+.0023*f.gas.y)*t+.00058*haze*glow)*visibility;
        } else {
            float stripes=.58+.42*sin(38.*x.y+4.*x.z+2.*x.x);
            radius=clamp(size*(.036+.030*grain),2.,23.);
            color=(haze*glow*stripes*.007+hot*t*.015)*visibility;
        }
        vec3 v=a.vL.xyz-rel*(dot(a.vL.xyz,f.forward.xyz)/clip.w);
        trail=vec2(dot(v,f.right.xyz),-dot(v,f.up.xyz))*size*.41;
        // Mask the projected rock even when a nearby wisp overlaps its limb.
        if(mode==21u && f.obj[1].pos.w>0.) {
            vec4 rock=projectPoint(f.obj[1].pos.xyz);
            if(rock.w>0. && clip.w>rock.w-f.obj[1].pos.w) {
                vec2 centre=(rock.xy/rock.w*.5+.5)*f.screen.xy;
                fracture=vec4(-1.,centre,focal*f.obj[1].pos.w/rock.w);
            }
        }
        sprite(clip,color,radius,trail);
        return;
    }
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
    } else if (ice) {
        uint host=uint(f.rings.x);
        vec3 x=a.xT.xyz;
        vec3 sun=f.primary[host].xyz;
        float lit=dot(x,sun)<0.?smoothstep(.96,1.033,length(cross(x,sun))):1.;
        float flux=clamp(pow(max(f.primary[host].w,.0001),.22),.20,1.);
        float scale=proj*f.obj[host].pos.w;
        float pebble=.0012+.0058*sparkle;
        float size=pebble*scale;
        float solid=smoothstep(1.05,2.75,size);
        radius=clamp(max(1.41*px,size),1.18,65.);
        float albedo=(.095+.56*sparkle)*mix(sqrt(countGain),1.,solid);
        vec3 iceColor=mix(vec3(.64,.74,.86),vec3(1.,.85,.64),grain);
        float daylight=flux*(lit+.15)+.23*f.eventData.w;
        color=iceColor*albedo*daylight*a.vL.w*mix(.92,2.05,solid);
        float spin=grain*6.2831853+f.rings.y*(.0002+.0009*grain);
        faceted(id,solid,sun,spin);
    } else if (mode==1u) {
        float fade=1.-smoothstep(27.,95.,clip.w/t);
        vec3 grains=mix(vec3(1.,.79,.59),cool,smoothstep(2.,4.5,t));
        color=grains*(.018+.56*sparkle)*fade*countGain*a.vL.w;
    } else if (mode==2u) {
        if(t<0.) {
            // A grain is a galaxy in the local volume, an unresolved
            // association farther out. Keep its world radius independent
            // of the zoom and its luminosity bounded for grazing cameras.
            float level=-t-1.;
            float kind=uniformSample(id+93551u);
            float k2=kind*kind;
            float sizePC=(350.+11700.*k2*k2*k2*k2)*pow(3.1,level);
            float sizePx=proj*sizePC;
            float resolve=smoothstep(1.1,4.3,sizePx);
            radius=clamp(max(sizePx,px*(1.11+.45*grain)),.95,98.);
            float energyScale=(.049+.76*sparkle+2.6*sparkle*sparkle*sparkle)*sqrt(countGain);
            color=a.vL.xyz*a.vL.w*energyScale*mix(1.,.55,resolve);
            if(resolve>0.){
                float angle=6.2831853*uniformSample(id+7471u);
                fracture=vec4(-2.-resolve,uniformSample(id+14711u),cos(angle),sin(angle));
                sunlight=vec3(grain,kind,sizePx);
            }
            color*=smoothstep(.0,.41,clip.w/sizePC);
        } else {
            float fade=1.-smoothstep(46000.,195000.,length(f.eye.xyz));
            color=mix(vec3(1.,.89,.74),vec3(.51,.57,1.),smoothstep(.03,.42,t))*(.017+.23*sparkle)*sqrt(countGain)*fade*a.vL.w;
        }
    } else if(mode==3u) {
        vec3 grains=mix(vec3(1.,.73,.46),vec3(.65,.79,1.),smoothstep(2.,6.8,t));
        float fade=1.-smoothstep(33.,124.,clip.w);
        float dim=.40+.60*smoothstep(1.,5.5,t);
        float weight=(.024+.34*sparkle)*sqrt(countGain)*a.vL.w*dim;
        radius=clamp((.97+.48*grain)*px,.94,2.2);
        color=grains*weight*fade;
        vec3 v=a.vL.xyz-rel*(dot(a.vL.xyz,f.forward.xyz)/clip.w);
        trail=vec2(dot(v,f.right.xyz),-dot(v,f.up.xyz))*proj*.006;
    } else if(transfer){
        if(blocked(rel,f.obj[0].pos))return;
        if((mode==14u?f.counts.w>=4u:f.counts.w>=2u)&&blocked(rel,f.obj[1].pos))return;
        vec3 v=a.vL.xyz-rel*(dot(a.vL.xyz,f.forward.xyz)/clip.w);
        trail=vec2(dot(v,f.right.xyz),-dot(v,f.up.xyz))*proj*.024;
        color=mix(vec3(1.,.39,.14),vec3(.61,.83,1.),t)*(.022+.48*sparkle)
              *a.vL.w*sqrt(countGain);
        radius=clamp(px*(1.41+grain),1.,2.55);
    } else if (planetary || stellar) {
        // Closest point on the *finite* eye-to-particle segment. Keep grains
        // over the near side of a world and conceal those behind its limb.
        uint n=mode==4u && f.eventData.x<0.?2u:1u;
        for (uint i=source;i<source+n;i++) {
            vec4 body=f.obj[i].pos;
            float k=clamp(dot(body.xyz,rel)/dot(rel,rel),0.,1.);
            vec3 off=body.xyz-k*rel;
            if (dot(off,off)<body.w*body.w) return;
        }
        vec3 v=a.vL.xyz-rel*(dot(a.vL.xyz,f.forward.xyz)/clip.w);
        vec2 flow=vec2(dot(v,f.right.xyz),-dot(v,f.up.xyz))*proj;
        if (planetary) {
            float age=max(0.,(a.vL.w-1.)/90.);
            uint family=id%32u;
            float duration=f.eventData.x;
            float scale=clamp(f.gas.w*1.78,.15,1.);
            float power=clamp(sqrt(max(0.,f.eventData.y)*3.5),.22,1.3);
            vec3 hot=mix(vec3(1.,.103,.009),vec3(1.,.72,.35),t*t);
            float gain=(.27+.73*power)*sqrt(countGain);
            if(localHit)gain*=clamp(f.damage.x,.08,1.);
            if(deposited){
                float lag=max(0.,duration-(a.vL.w-2000.));
                radius=clamp(proj*(.013+lag*.083),1.24,8.);
                float flash=exp(-lag*7.8)*(1.-smoothstep(.38,.68,lag));
                color=hot*flash*t*(.029+.17*sparkle);
            }else if(family<16u){
                bool core=family<8u;
                float phase=core?smoothstep(0.,.14,age):1.;
                float shade=max(0.,dot(normalize(a.xT.xyz),f.primary[source].xyz));
                vec3 ambient=vec3(.109,.078,.053)*(.22+.78*shade);
                color=hot*(t*(.061+1.35*sparkle))+ambient*.48;
                radius=clamp((1.13+1.96*sparkle)*px,.97,3.8);
                float chunk=proj*f.obj[source].pos.w*(.003+.022*sparkle);
                if(core){
                    // An approximately constant projected filling fraction
                    // as the number of samples and camera distance change.
                    float grainSize=proj*f.gas.w*.049*sqrt(countGain);
                    chunk=mix(grainSize*(1.03+.51*grain),chunk,phase);
                    float rockHeat=.15+.62*t;
                    color=mix(ambient*.47+hot*rockHeat*.21,color,phase);
                    gain=mix(1.,gain,phase);
                }else color*=smoothstep(0.,.07,age);
                if(localHit)chunk*=clamp(f.damage.z*3.,.24,1.);
                radius=max(radius,min(48.,chunk));
                float solid=smoothstep(1.27,3.1,radius);
                faceted(id,solid,f.primary[source].xyz,grain*6.2831853+age*(2.+grain*4.));
                trail=flow*mix(.019,.004,solid)*phase;
                color*=1.-smoothstep(8.,13.8,age);
            }else if(family<23u){
                color=hot*t*(.11+3.25*sparkle)*(1.-smoothstep(2.4,3.9,age));
                color*=smoothstep(.0,.043,age);
                trail=flow*.056;
                radius=clamp(1.29*px,1.02,1.89);
            }else{
                bool replay=family>=28u;
                float coverage=replay?.067:.14+.86*scale;
                radius=clamp(proj*(.04+.12*age)*coverage,1.8,23.);
                color=mix(vec3(.42,.33,.29),hot,t)*(.022+.058*grain)*t;
                color*=smoothstep(0.,.07,age)*(1.-smoothstep(3.5,6.7,age));
                if(replay)color*=5.1;
                trail=flow*.016;
            }
            color*=gain*smoothstep(.20,.82,clip.w)*(.31+.46*exp(-duration*1.31));
            color*=1.-smoothstep(18.,52.,clip.w);
        } else {
            vec3 ejecta=mix(vec3(1.,.36,.12),vec3(.61,.8,1.),smoothstep(.32,.83,t));
            color=ejecta*(.025+.86*sparkle)*a.vL.w*sqrt(countGain);
            radius=clamp((1.23+.75*grain)*px,1.,2.4);
            trail=flow*.024;
            color*=smoothstep(.7,2.4,clip.w)*(1.-smoothstep(40.,125.,clip.w));
        }
    } else {
        color=mix(warm,cool,t)*(.019+.32*sparkle)*countGain;
        color*=1.-smoothstep(34.,130.,clip.w);
    }
    if (max(max(color.r,color.g),color.b)<.001) return;
    sprite(clip,color,radius,trail);
}
