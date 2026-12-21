#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"

layout(set=0,binding=4) uniform sampler2D earth;
layout(set=0,binding=8) uniform sampler2D reliefMap;
layout(set=0,binding=9) uniform sampler2D environmentMap;
layout(set=0,binding=10) uniform sampler2D dailyMap;
layout(location=0) in vec2 screenUV;
layout(location=0) out vec4 radiant;

#include "noise.glsl"
layout(set=0,binding=12) uniform sampler2D weatherMap;
layout(set=0,binding=13) uniform sampler2D siteMap;
// Fine distant grains within the stellar fog, independent of catalogued stars.
vec3 grains(vec3 d,float frequency,float pixel){
    vec3 p=d*frequency;
    vec3 r=floor(p);
    vec3 v=fract(p)-.5;
    vec3 q=fract(r*vec3(.1031,.1030,.0973));
    q+=dot(q,q.yxz+33.33);
    float a=fract((q.x+q.y)*q.z);
    float size=clamp(pixel*frequency*.68,.09,.30);
    float l=exp(-dot(v,v)/sq(size))*smoothstep(.963,1.,a);
    return mix(vec3(.56,.73,1.),vec3(1.,.83,.67),hash(a*113.))*l*(.18+.85*sq(l));
}

// Bounded ray integral over visual dust in the same planes and radial bands
// as the GPU tracers. Distances are normalised by the outer dust radius.
vec3 dustVolume(vec3 ray,bool solar){
    const vec3 centre=vec3(-.05465714,-.09771613,.99371231);
    const vec3 pole=vec3(-.86766615,.49714719,.0003516);
    vec3 eye=f.eye.xyz;
    if(solar){
        eye/=3.56;
    }else{
        mat3 basis=transpose(mat3(centre,pole,cross(pole,centre)));
        eye=basis*(eye-centre*8277.)/15800.;
        ray=basis*ray;
    }
    float focus=-dot(ray,eye);
    vec3 offset=eye+ray*focus;
    float chord2=1.-dot(offset,offset);
    if(chord2<=0.||length(eye)>26.) return vec3(0.);
    float halfChord=sqrt(chord2);
    float start=max(0.,focus-halfChord);
    float end=focus+halfChord;
    if(abs(ray.y)>.0001){
        float at=-eye.y/ray.y;
        float along=.116/abs(ray.y);
        start=max(start,at-along);
        end=min(end,at+along);
    }
    if(start>=end)return vec3(0.);
    vec3 c=vec3(0.);
    int samples=3+2*int(f.state.w);
    float stepSize=(end-start)/float(samples);
    float jitter=hash(dot(gl_FragCoord.xy,vec2(.027,.157)));
    for(int j=0;j<samples;++j){
        vec3 p=eye+ray*(start+(float(j)+jitter)*stepSize);
        float r=length(p.xz);
        float field=noise3(p*21.)+noise3(p*64.)*.46;
        if(solar){
            float belt=smoothstep(.54,.66,r)*(1.-smoothstep(.86,.98,r));
            float inner=exp(-sq((r-.24)*6.5));
            float mist=exp(-sq(p.y/(.035*r+.008)));
            c+=vec3(.136,.118,.09)*mist*field*stepSize*(belt+.67*inner);
        }else{
            vec2 q=rotate2(-4.18*log(max(r*1.975,.001)))*p.xz;
            float arm=exp(-sq(min(abs(q.x),abs(q.y))*6.));
            float mist=exp(-sq(p.y/.029));
            float taper=1.-smoothstep(.71,.98,r);
            c+=vec3(.31,.40,.6)*mist*stepSize*field*arm*taper;
            c+=vec3(1.,.75,.47)*exp(-sq(r*7.)-sq(p.y*12.))*field*stepSize;
        }
    }
    // In the central cavity avoid brightening the entire incident hemisphere.
    return solar?c:c*mix(.08,1.,smoothstep(0.,.55,length(eye)));
}
#include "cosmos.glsl"
vec3 background(vec3 d,float pixel){
    // In the atlas align the distant gas lane with the Galactic midplane.
    bool realSky=f.state.x==1u||f.state.x==2u;
    float lat=dot(d,realSky?vec3(-.86766615,.49714719,.0003516):vec3(.364,.871,.33));
    float band=exp(-sq(lat*4.6));
    float haze=fbm(d*5.+vec3(7.,2.,3.));
    vec3 sky=vec3(.0033,.0074,.015)*(haze+.65);
    if(band>.002){
        float lane=fbm(d*19.+haze*2.);
        sky+=vec3(.025,.032,.047)*band*sq(haze+.16)*(.3+lane*1.5);
    }
    sky+=(grains(d,145.,pixel)+grains(d,270.,pixel)*(.29+.74*band))*(realSky?.18:1.);
    if(realSky)sky+=dustVolume(d,f.state.x==1u);
    if(f.state.x==2u){
        sky*=1.-.85*smoothstep(8.e4,1.e6,length(f.eye.xyz));
        sky+=cosmos(d,pixel);
    }
    return sky;
}

// Wind a turbulent density field through a Keplerian angular velocity profile.
// Sampling a rotating vector instead of longitude avoids a seam in the plasma.
vec4 diskSample(vec3 dir,float r,float opticalDepth,float angularMomentum,float drag){
    if (r<=1.13 || r>=5.6) return vec4(0.);
    float omega=5.657*inversesqrt(r*r*r);
    float t=f.screen.z;
    vec2 p=rotate2(t*omega*.28+drag)*dir.xz;
    float shear=noise3(vec3(p*4.,r*7.-t*.35))-.5;
    float plasma=fbm(vec3(p*11.,r*15.+shear*1.3-t*.46));
    float filaments=.18+2.8*sq(plasma)*(.8+shear);
    float ring=smoothstep(1.13,1.42,r)*(1.-smoothstep(2.1,5.6,r));
    float alpha=1.-exp(-opticalDepth*ring*filaments);
    float blue=clamp(-angularMomentum/r,-1.,1.);
    float shift=sqrt(1.-.385/r)/(1.-.37*blue*inversesqrt(r));
    float warmth=sat((shift-.64)*1.3+.24*plasma);
    vec3 temp=mix(vec3(1.,.48,.19),vec3(1.,.95,.84),warmth);
    float heat=pow(1.42/r,4.1);
    return vec4(temp*heat*filaments*shift*shift*shift*2.0,alpha);
}

// Null orbit in Schwarzschild geometry: u'' = 3 GM u² - u where u = 1/r.
// The visual radius is the critical impact parameter sqrt(27) GM/c².
// Integrate only rays approaching the disk. Outside use weak-field bending.
vec3 blackHole(vec3 ray,vec4 body,float pixel){
    vec3 center=body.xyz/body.w;
    float distanceBH=length(center);
    vec3 outward=-center/max(distanceBH,1e-7);
    float ca=dot(-outward,ray);
    vec3 tangent=ray+outward*ca;
    float sa=length(tangent);
    float b=distanceBH*sa;
    if(distanceBH>6. && (ca<0. || b>6.)){
        vec3 offset=center-ray*dot(ray,center);
        ray=normalize(ray+offset*(.3849*(1.+ca)/max(.01,b*b)));
        return background(ray,pixel);
    }
    if(distanceBH<.385) return vec3(0.);
    tangent/=max(sa,1e-7);
    float u=1./distanceBH;
    float critical=sqrt(1.-.3849*u);
    float du=ca*critical/max(b,.0001);
    float h=f.state.w==0u?.18:.117;
    int steps=f.state.w==0u?34:55;
    mat2 turn=rotate2(h);
    vec2 orbit=vec2(1.,0.);
    vec3 glow=vec3(0.);
    float trans=1.;
    float spin=dot(cross(outward,tangent),vec3(0.,1.,0.));
    float lastY=outward.y;
    float momentum=b*spin/critical;
    vec3 exitRay=ray;
    float drag=0.;
    for(int i=0;i<steps;i++){
        float a=u*(.577350269*u-1.);
        float un=u+h*(du+.5*h*a);
        du+=.5*h*(a+un*(.577350269*un-1.));
        vec2 next=turn*orbit;
        float nextY=outward.y*next.x+tangent.y*next.y;
        float seg=nextY-lastY;
        // Weak spin perturbation about +Y. Approximate 2J/r³ integrated
        // over ds ~ r dphi, for dimensionless spin 0.6. Not a Kerr solve.
        drag+=.04444*h*u*u;
        if(max(un,u)>.178 && min(un,u)<.89 && abs(lastY+.5*seg)<.125+.5*abs(seg)){
            // Integrate a Gaussian across the entire ray segment, including
            // sub-step disk crossings when observed almost face-on.
            float w=.031+.012*abs(seg)/h;
            float z=abs(seg)/w;
            float sigma=sqrt(1.+z*z*.11);
            float tau=13.*h*exp(-.5*sq((lastY+.5*seg)/(w*sigma)))/sigma;
            if(tau>.002){
                float k=mix(.5,sat(-lastY*seg/(seg*seg+1e-7)),sat(z*.31));
                float r=1./max(mix(u,un,k),.001);
                vec2 uv=mix(orbit,next,k);
                vec3 dir=outward*uv.x+tangent*uv.y;
                vec4 emission=diskSample(dir,r,tau,momentum,drag);
                glow+=trans*emission.rgb*emission.a;
                trans*=1.-emission.a;
            }
        }
        if(un>=2.598 || trans<.002){trans=0.;break;}
        if(un<=0.){
            vec2 uv=mix(orbit,next,sat(u/(u-un)));
            exitRay=normalize(outward*uv.x+tangent*uv.y);
            exitRay.xz=rotate2(drag)*exitRay.xz;
            break;
        }
        u=un; orbit=next; lastY=nextY;
    }
    float width=max(.006,pixel*distanceBH*.51);
    float photon=exp(-sq((b-critical)/width))*smoothstep(0.,.1,ca);
    glow+=vec3(1.2,.94,.73)*photon*min(1.,.028/width);
    return glow+(trans>0.?trans*background(exitRay,pixel):vec3(0.));
}

// Synthetic ionised gas for unresolved atlas objects. Only the volume inside
// the catalogue bounding sphere is marched. Morphology is illustrative.
vec3 deepSky(vec3 offset,vec3 ray,float halfChord,float depth,int kind,vec2 rotation,vec3 center){
    if(kind==20){
        // Catalogue position angle east of ICRS north, then disk inclination.
        vec3 los=normalize(center);
        vec3 east=normalize(cross(vec3(0.,.917482,-.397777),los));
        vec3 north=cross(los,east);
        vec3 major=north*cos(rotation.x)+east*sin(rotation.x);
        vec3 minor=cross(major,los);
        vec3 axis=los*cos(rotation.y)+minor*sin(rotation.y);
        mat3 worldToDisk=transpose(mat3(major,axis,cross(major,axis)));
        ray=worldToDisk*ray;
        offset=worldToDisk*offset;
    }
    float near=max(-depth,-halfChord);
    int samples=5+3*int(f.state.w);
    float ds=(halfChord-near)/float(samples);
    float jitter=hash(dot(gl_FragCoord.xy,vec2(.027,.157)));
    vec3 c=vec3(0.);
    float trans=1.;
    for(int i=0;i<samples;i++){
        vec3 p=offset+ray*(near+(float(i)+jitter)*ds);
        float r=dot(p,p);
        float envelope=sq(sat(1.-r));
        if(kind==20){
            float radius=length(p.xz);
            p.xz=rotate2(-5.*log(.14+radius))*p.xz;
            float knots=fbm(p*17.);
            float arm=exp(-sq(p.z*6.));
            float disk=exp(-abs(p.y)*14.)*(.25+arm)*knots;
            vec3 bulge=vec3(1.,.69,.39)*3.*exp(-sqrt(r)*12.);
            c+=trans*(bulge+vec3(.22,.44,.83)*disk)*ds*envelope;
            trans*=exp(-ds*envelope*disk*5.);
        } else if(kind==21){
            float filament=fbm(p*4.+fbm(p*3.));
            float gas=2.*smoothstep(.33,.78,filament)*envelope;
            vec3 ion=mix(vec3(.06,.28,.37),vec3(.86,.21,.12),smoothstep(.37,.84,filament));
            c+=trans*gas*ion*ds;
            trans*=exp(-ds*gas*1.5);
        } else {
            c+=vec3(.78,.69,.57)*ds*envelope*exp(-9.*sqrt(r))*(.3+noise3(p*140.));
        }
    }
    return c+volumeStars(offset-ray*depth,ray,2.*f.eye.w/f.screen.y,kind,0.,int(f.state.w),1.-trans);
}

#include "landscape_micro.glsl"

vec3 photosphere(vec3 n,float facing,float spin,float kelvin,float dx){
    n.xz=rotate2(spin)*n.xz;
    float t=mod(f.screen.z*.19,90.);
    vec3 cell=n*13.+vec3(0.,t,3.);
    float pixelSize=detailFootprint(dx,facing);
    float plume=mix(fbm(cell+fbm(cell*.54+t)),.5,smoothstep(.005,.032,pixelSize));
    float hot=mix(fbm(n*35.+vec3(0.,plume*4.,-t)),.5,smoothstep(.001,.012,pixelSize));
    vec3 tint=mix(vec3(1.,.20,.052),vec3(1.,.80,.48),hot);
    if(kelvin>0.){
        // Relative black-body spectral radiance near 620, 530, 460 nm.
        vec3 nm=vec3(620.,530.,460.);
        vec3 emission=pow(530./nm,vec3(5.))/(exp(1.43878e7/(nm*max(1000.,kelvin)))-1.);
        tint=mix(tint,emission/max(max(emission.r,emission.g),emission.b),.8);
    }
    float limb=.27+.73*sqrt(facing);
    // Hot upflows bounded by thin dark intergranular lanes.
    vec4 granules=microBands(n,pixelSize,128.,6.,vec3(.0,t*.70,.0));
    float contrast=1.-smoothstep(.0008,.0032,pixelSize);
    float flow=smoothstep(-.17,.14,granules.w+.033*(plume-.5));
    float granulation=mix(1.,.75+.50*flow+.42*granules.w-.12*dot(granules.xyz,granules.xyz),contrast);
    return tint*limb*(.25+6.*sq(.52*hot+.48*plume))*granulation;
}

vec3 airColor(int kind){
    if(kind==4||kind==12) return vec3(.048,.18,.43);
    if(kind==3) return vec3(.65,.42,.19);
    if(kind==5) return vec3(.40,.16,.07);
    if(kind>=6&&kind<=9) return vec3(.15,.26,.46);
    return vec3(0.);
}
#include "rings.glsl"
#include "nursery.glsl"
#include "rock.glsl"
#include "asteroid.glsl"
#include "relief.glsl"
#include "climate.glsl"
#include "weather.glsl"
#include "geography.glsl"

// A single representative optical depth for cloud filaments. Keep the
// full column solver responsible for extinction and subsurface impacts.
vec3 gasMicro(uint id,vec3 ray,vec3 color,float opacity,float pixel){
    if(opacity<.08)return color;
    vec4 body=f.obj[id].pos;
    vec3 eye=-body.xyz/body.w;
    float center=-dot(eye,ray);
    vec3 mid=eye+ray*center;
    float h2=1.-dot(mid,mid);
    if(h2<=0.||center<=0.)return color;
    float chord=sqrt(h2);
    float depth=max(.012,center-chord);
    float width=detailFootprint(pixel*depth,chord)*2.4;
    if(width>=.0085)return color;
    vec3 p=normalize(eye+ray*depth);
    vec3 pole=f.state.x==21u?vec3(0.,1.,0.):ringPole(int(f.obj[id].info.x+.5));
    vec3 east=normalize(cross(pole,vec3(0.,0.,1.)));
    vec3 local=f.poles[id].w!=0.?transpose(bodyFrame(id))*p:vec3(dot(p,east),dot(p,pole),dot(p,cross(east,pole)));
    float time=f.state.x==1u?mod(f.screen.z,20.)*1.87:f.screen.z;
    local.xz=rotate2(f.obj[id].info.z+.021*sin(36.*local.y)*sin(time*.32))*local.xz;
    float eddy=microLattice(local*43.+vec3(0.,time*.07,0.)).w;
    local.y=2.2*local.y+.024*eddy;
    vec4 mist=microBands(local,width,48.,5.,vec3(time*.08,0.,.0));
    float strength=smoothstep(.08,.93,opacity)*smoothstep(.0,.28,chord)
        *smoothstep(.92,1.,length(eye));
    return color*(1.+strength*(.70*mist.w+.096*mist.y));
}

vec3 planet(uint id,vec3 n,vec3 ray,vec3 light,int kind,float spin,float dx,vec3 radial,vec4 land){
    mat3 basis=bodyFrame(id);
    vec3 p=transpose(basis)*radial;
    if(kind==4&&f.poles[id].w==0.)p.yz=mat2(.917482,.397777,-.397777,.917482)*p.yz;
    if(kind>=6&&kind<=9&&f.poles[id].w==0.){
        vec3 saturnPole=ringPole(kind);
        vec3 east=normalize(cross(saturnPole,vec3(0.,0.,1.)));
        p=vec3(dot(east,n),dot(saturnPole,n),dot(cross(east,saturnPole),n));
    }
    p.xz=rotate2(spin)*p.xz;
    float facing=sat(-dot(ray,n));
    float incidence=dot(light,n);
    float day=sat(incidence);
    float rim=pow(1.-facing,3.);
    float width=detailFootprint(dx,dot(ray,n));
    float detailMask=kind==12?1.-land.y:1.;
    vec4 grit=vec4(0.);
    if((kind<6||kind>9)&&width<.00228){
        grit=microBands(p,width,180.,6.,vec3(hash(f.surface[id].x+3.7)*12.));
    }
    float hills=fbm(p*19.);
    float grain=fbm(p*113.);
    vec3 rock=vec3(.12,.111,.098)*(.12+grain+hills);
    vec3 localEmission=vec3(0.);
    vec3 albedo=rock;
    vec3 specular=vec3(0.);
    if(kind==4){
        vec2 uv=vec2(.5-atan(p.z,p.x)/TAU,.5-asin(clamp(p.y,-1.,1.))*(2./TAU));
        float lod=clamp(log2(max(dx*326.,1.)),0.,7.);
        float edge=exp2(lod)/2048.;
        vec4 atlas=textureLod(earth,vec2(uv.x,.5*clamp(uv.y,edge,1.-edge)),lod);
        albedo=atlas.rgb;
        if(f.state.x==1u&&incidence<.08){
            float grainLight=fbm(p*2000.);
            localEmission=vec3(.51,.272,.096)*atlas.a*(1.-smoothstep(-.24,.08,incidence))
                *mix(.61,smoothstep(.31,.78,grainLight),1.-smoothstep(.0002,.002,dx));
        }
        vec4 layers=textureLod(environmentMap,uv,max(0.,lod-1.));
        int overlay=int(f.surface[id].z);
        land.z=smoothstep(.08,.82,layers.b);
        float water=mix(land.y,layers.g,.78);
        if(f.geo.x==10.)return driftColor(p,day,rim);
        if(overlay>=3)return weatherLayer(overlay,uv,albedo,day,lod);
        if(overlay!=0){
            float measure=overlay==1?layers.b:layers.a;
            vec3 tint=overlay==1?vec3(.036,.57,.21):vec3(.97,.38,.036);
            return (.22*albedo+measure*measure*tint)*(.36+.64*day);
        }
        if(dx<.00022){
            float close=1.-smoothstep(.000012,.00022,dx);
            float cliff=1.-sat(dot(n,radial));
            float stone=.5+grit.w;
            float snow=smoothstep(.405,.53,land.x+.14*stone-1.2*cliff-.125);
            vec3 slope=mix(vec3(.083,.119,.037),vec3(.15,.128,.113),smoothstep(.01,.26,cliff+land.x*.31));
            float scree=sat(.5+.22*grit.x);
            slope*=(.33+1.39*stone)*(.67+.71*scree);
            slope=mix(slope,vec3(.39,.315,.19),1.-smoothstep(.0006,.003,land.x+cliff*.142));
            slope=mix(slope,vec3(.65,.76,.85)*(.42+.94*stone),snow);
            float ocean=1.-smoothstep(.00002,.00018,land.x);
            water=mix(water,ocean,close);
            albedo=mix(albedo,slope,close*(1.-ocean));
        }
        detailMask=1.-water;
        float glint=pow(sat(dot(reflect(ray,n),light)),136.);
        albedo*=.94+.28*hills;
        if(water>.01&&dx<.00038){
            float wind=f.environment.x*3.;
            vec2 velocity=textureLod(weatherMap,uv,0.).gb*127.5-64.;
            vec3 east=normalize(vec3(p.z,.000001,-p.x));
            vec3 drift=velocity.x*east+velocity.y*cross(p,east);
            float waves=mix(fbm(p*5300.-drift*wind*.064),.5,smoothstep(.00001,.00008,width));
            vec3 swellPos=vec3(p.z+p.x*.44,p.x-.33*p.z,p.y);
            vec4 chop=microBands(swellPos,width,1100.,5.,vec3(0.,wind,-wind)-wind*drift*.19);
            float ripple=.5+chop.w;
            float close=water*(1.-smoothstep(.00006,.00038,dx));
            float crest=smoothstep(.61,.86,ripple+.22*(waves-.5));
            vec3 swell=mix(vec3(.002,.019,.044),vec3(.03,.19,.21),waves*ripple);
            albedo=mix(albedo,swell+vec3(.21,.30,.32)*crest,close);
            glint+=close*pow(sat(dot(reflect(ray,n),light)+.24*(ripple-.5)),36.);
        }
        specular+=vec3(.74,.85,.96)*glint*water;
    } else if(kind==12||kind==14||kind==13){
        float pigment=hash(f.surface[id].x+237.);
        vec3 soil=mix(vec3(.16,.062,.028),vec3(.52,.39,.205),pigment);
        if(kind==13)soil=mix(vec3(.09,.078,.073),vec3(.34,.36,.41),pigment);
        albedo=soil*(.28+grain*.58+hills*.24+max(0.,land.x)*.73);
        if(kind==12){
            vec3 sea=mix(vec3(.016,.12,.14),vec3(.003,.019,.055),smoothstep(.0,.22,-land.x));
            albedo=mix(albedo,sea,land.y);
            specular=vec3(.8,.92,1.)*land.y*pow(sat(dot(reflect(ray,n),light)),118.);
            float ice=smoothstep(.73,.91,abs(p.y)+.33*land.x+grain*.09+(271.-f.surface[id].y)*.009);
            albedo=mix(albedo,vec3(.67,.76,.8),ice);
        }
    } else if(kind==10){
        float lod=clamp(log2(max(dx*326.,1.)),0.,6.);
        float texel=exp2(lod)/2048.;
        vec2 uv=vec2(.5-atan(p.z,p.x)/TAU,.75-asin(clamp(p.y,-1.,1.))/TAU);
        uv.y=clamp(uv.y,.5+2.*texel,1.-2.*texel);
        albedo=textureLod(earth,uv,lod).rgb*.56;
    } else if(kind==3) {
        albedo=vec3(.8,.59,.34)*(.5+hills*.45+grain*.3);
    } else if(kind==5) {
        albedo=mix(vec3(.13,.046,.024),vec3(.56,.24,.105),hills)*(.52+grain);
        albedo=mix(albedo,vec3(.61),smoothstep(.92,.99,abs(p.y)+grain*.05));
    } else if(kind>=6&&kind<=9){
        float lat=p.y+.031*(hills-.5)+.006*(grain-.5);
        float stripes=.58+.28*sin(lat*37.)+.14*sin(lat*91.);
        vec3 base=kind==6?vec3(.57,.32,.17):kind==7?vec3(.68,.52,.29):
                  kind==8?vec3(.22,.57,.61):vec3(.065,.16,.55);
        albedo=mix(base*.56,base+.13,stripes);
        if(kind==6){
            float eye=length((p.xy-vec2(.27,-.35))*vec2(6.,12.));
            albedo=mix(albedo,vec3(.63,.206,.102),float(p.z>.0)*(1.-smoothstep(.57,1.23,eye)));
        }
    }
    if(kind>=15){
        // Height perturbation, attenuated beyond the sampling limit.
        vec3 grad=vec3(noise3(p*113.+vec3(.11,0,0)),noise3(p*113.+vec3(0,.11,0)),noise3(p*113.+vec3(0,0,.11)))-noise3(p*113.);
        grad.xz=rotate2(-spin)*grad.xz;
        grad=basis*grad;
        vec3 normal=normalize(n-grad*.85*(1.-smoothstep(.005,.08,dx)));
        day=sat(dot(light,normal));
    }
    vec3 shadeNormal=n;
    if((kind<6||kind>9)&&width<.00228&&detailMask>0.){
        vec3 grad=grit.xyz;
        grad.xz=rotate2(-spin)*grad.xz;
        grad=basis*grad;
        if(kind==4&&f.poles[id].w==0.)grad.yz=mat2(.917482,-.397777,.397777,.917482)*grad.yz;
        vec3 tangent=grad-n*dot(n,grad);
        shadeNormal=normalize(n-tangent*detailMask*(kind==3?.09:.34));
        day=sat(day+dot(light,shadeNormal-n))*smoothstep(-.16,.02,incidence);
        albedo*=1.+grit.w*detailMask*(kind==4||kind==3?.32:.72);
    }
    // Approximate single scattering at the terminator and forward Mie lobe.
    float mu=dot(ray,light);
    float mie=.006/pow(1.64-1.6*mu,1.5);
    vec3 air=airColor(kind)*smoothstep(-.31,.22,incidence)*(rim+.09)*(1.+mu*mu+mie);
    vec4 primary=f.primary[id], bounce=f.bounce[id];
    float visibility=sunlight(id,f.obj[id].pos.xyz+f.obj[id].pos.w*n);
    float flux=min(primary.w,350.)*visibility;
    if(f.state.x==1u&&f.rings.w>0.&&(id==uint(f.rings.x)||kind>=15))
        flux=mix(flux,pow(max(.0001,primary.w),.22)*visibility,f.rings.w);
    if(f.state.x==3u)flux*=.1+.9*ignition();
    vec3 direct=vec3(1.,.957,.907)*day*flux;
    if(f.state.x==14u||f.state.x==17u){
        direct=vec3(0.);
        vec3 point=f.obj[id].pos.xyz+n*f.obj[id].pos.w;
        for(uint star=0u;star<min(3u,f.counts.w);++star){
            if(f.obj[star].info.x!=1.)continue;
            vec3 d=f.obj[star].pos.xyz-point;
            float temp=f.obj[star].info.w;
            float lum=sq(f.obj[star].pos.w)*pow(temp/5772.,4.);
            vec3 tint=mix(vec3(1.,.45,.22),vec3(.55,.72,1.),smoothstep(3000.,9600.,temp));
            direct+=tint*sat(dot(shadeNormal,normalize(d)))*min(15.,95.*lum/max(dot(d,d),.01));
        }
    }
    if(f.state.x==19u){
        float depth=smoothstep(.06,.65,f.damage.x);
        albedo=mix(rock,albedo,depth);
    }
    vec3 diffuse=vec3(.81,.87,1.)*bounce.w*sat(dot(n,bounce.xyz));
    if(f.state.x==6u || f.state.x==8u || f.state.x==10u || f.state.x==11u || f.state.x==12u)
        return thermalRock(n,ray,light,direct,diffuse,p,f.obj[id].info.w,id,albedo);
    // Night vision adds an artificial camera-aligned response so that even
    // a hemisphere receiving no light preserves its surface texture.
    vec3 sensing=f.eventData.w*vec3(.28,.95,.79)*(.18+.82*facing);
    if((f.state.x==1u||f.state.x==2u)&&kind<15){
        float altitude=length(f.obj[id].pos.xyz)/f.obj[id].pos.w-1.;
        air*=mix(.045,1.,smoothstep(.002,.047,altitude));
    }
    vec3 lit=localEmission+albedo*(direct+diffuse+sensing)+(air+specular*day)*flux;
    if(f.geo.x<5.&&f.geoView.y<.5&&(f.state.x==1u||f.state.x==2u)&&(kind==4||kind==5||kind==12||kind==14))
        lit=climate(id,kind,p,n,ray,light,land,albedo,lit,dx);
    return lit;
}

#include "atmosphere.glsl"
#include "growth.glsl"
#include "binary.glsl"

#include "nova.glsl"

void main(){
    vec3 ray=viewRay(screenUV);
    float pixel=2.*f.eye.w/f.screen.y;
    // TDE integrates the background along the bent ray from body zero.
    bool hidden=f.state.x==0u&&f.counts.w>0u;
    // Conservative inner ball. No dust integration behind opaque terrain.
    if((f.state.x==1u||f.state.x==2u)&&f.counts.w>0u){
        uint slot=f.state.x==1u?3u:0u;
        vec4 anchor=f.obj[slot].pos;
        int material=int(f.obj[slot].info.x);
        if((material==4||material==12||material==14)&&dot(anchor.xyz,ray)>0.){
            vec3 offset=cross(anchor.xyz,ray);
            hidden=dot(offset,offset)<sq(.98*anchor.w)&&length(anchor.xyz)>.99*anchor.w;
        }
    }
    vec3 color=hidden?vec3(0.):background(ray,pixel);
    if(f.state.x==3u)color=youngDisk(color*.42,ray);
    bool planetary=f.state.x==6u||f.state.x==8u||f.state.x==11u||f.state.x==12u;
    bool burst=f.state.x==4u||f.state.x==9u;
    vec3 distantSky=color;
    float nearest=1e30;
    if(f.state.x==21u){
        // Draw the actual irregular projectile first, then integrate only
        // up to its nearest facet. A submerged object fades by optical depth.
        vec4 rock=f.obj[1].pos;
        if(rock.w>0.&&length(cross(rock.xyz,ray))<rock.w*1.41)
            asteroid(1u,ray,127.,pixel,nearest,color);
        float obscuration;
        color=gasColumn(0u,ray,color,nearest,obscuration);
        color=gasMicro(0u,ray,color,obscuration,pixel);
        radiant=vec4(max(color,vec3(0.)),1.);
        return;
    }
    for(uint i=0u;i<f.counts.w;i++){
        vec4 body=f.obj[i].pos;
        if(body.w<=0.) continue;
        vec4 info=f.obj[i].info;
        int kind=int(info.x+.5);
        float depth=dot(ray,body.xyz);
        float radius=body.w;
        if(depth < -1.41*radius && !(kind==0&&f.state.x==0u)) continue;
        vec3 offset=ray*depth-body.xyz;
        float miss=length(offset);
        float dx=max(1.e-18,pixel*abs(depth));
        if(kind==0){
            if(f.state.x==15u){
                if(depth<=0.||depth>nearest)continue;
                float b=miss/radius;
                if(b<1.){color=vec3(0.); nearest=depth-radius*sqrt(max(0.,1.-b*b));}
                else if(b<6.){
                    float weight=1.-smoothstep(3.,6.,b);
                    vec3 warped=normalize(ray+offset*(.63/(miss*b)));
                    color+=weight*(background(warped,pixel)-background(ray,pixel));
                    color+=vec3(1.,.83,.61)*exp(-sq((b-1.061)/max(.023,dx/radius)))*1.8;
                }
                continue;
            }
            if(f.state.x==2u){
                // Atlas radius is Schwarzschild Rs. A distant observer sees
                // the larger critical lensing silhouette (sqrt(27)/2 Rs).
                body.w*=2.598076;
                radius=body.w;
            }
            if(depth<nearest && (f.state.x==0u || miss<6.*radius)){
                color=blackHole(ray,body,pixel);
                if(miss<radius && depth>0.) nearest=depth;
            }
            continue;
        }
        if(depth-1.41*radius>nearest) continue;
        // Most bodies occupy a tiny solid angle. Cull fragments outside
        // the largest halo before entering the per-material branches.
        if(kind!=1 && kind!=3 && miss>max(2.60*radius,2.5*dx)) continue;
        if(kind==1 && f.state.x!=1u && miss>7.*max(radius,dx)) continue;
        if(kind>=30&&kind<=43){
            // Smooth transition from unresolved light to the separate HDR pass.
            float w=max(pixel*max(depth,0.),radius);
            float fade=(float(i+1u)==f.nebula.x)?1.-f.nebula.y:1.;
            if(depth>0.&&miss<2.*w&&fade>0.)
                color+=fade*vec3(.28,.30,.38)*exp(-sq(miss/w)*3.)*min(1.,radius*8./w);
            continue;
        }
        if(kind>=20){
            if(miss<radius){
                float chord=sqrt(max(0.,1.-sq(miss/radius)));
                vec2 tilt=vec2(info.z,info.w==0.?.74:acos(clamp(info.w,-1.,1.)));
                // Hand off unresolved bulge light to its resolved nucleus.
                float visibility=kind==20?smoothstep(.00002,.005,length(body.xyz)/radius):1.;
                if(visibility>.001)
                    color+=visibility*deepSky(offset/radius,ray,chord,depth/radius,kind,tilt,body.xyz+f.eye.xyz);
            } else if(radius<dx && miss<dx){
                color+=vec3(.23,.24,.29)*exp(-sq(miss/dx)*3.);
            }
            continue;
        }
        bool solar=f.state.x==1u;
        bool star=kind==1 || (!solar&&kind==3) || (f.state.x==18u&&kind==4);
        bool saturn=(solar&&kind>=6&&kind<=9)||(f.state.x==3u&&kind==7);
        float stretch=0.;
        vec3 axis=vec3(0.,1.,0.);
        if(star&&f.state.x==14u&&i==1u){
            axis=normalize(body.xyz-f.obj[0].pos.xyz);
            stretch=1.14+1.45*smoothstep(.02,.85,f.eventData.z);
        }
        if(star&&f.state.x==0u){
            float disruption=sat(f.params.x);
            axis=normalize(body.xyz-f.obj[0].pos.xyz);
            stretch=1.+2.*disruption;
            radius*=1.-smoothstep(.28,.86,disruption);
            if(radius<1.e-6) continue;
        }
        if(star){
            float width=max(radius,1.01*dx);
            float halo=exp(-2.*max(0.,miss/width-1.))*smoothstep(0.,width,depth);
            if(f.state.x==3u){
                float glow=.02+.18*ignition()+.70*flashStrength();
                color+=vec3(1.,.65,.34)*glow*(halo+.16*exp(-.56*miss/width));
            }else if(f.state.x>=14u){
                vec3 tint=mix(vec3(1.,.36,.13),vec3(.49,.69,1.),smoothstep(3200.,9600.,info.w));
                color+=tint*halo*(f.state.x==20u?.06+.52*f.damage.y:.18);
            }else color+=vec3(1.,.60,.31)*halo*min(1.,radius/dx+.36)*.34;
            if(solar){
                // Camera glare preserves an unresolved solar disk. It does
                // not change the physical radius used by intersection tests.
                float x=miss/max(dx,.5*radius);
                float gain=sat(1.94*radius/dx)*(1.-smoothstep(1.,16.,radius/dx));
                color+=vec3(1.,.76,.42)*gain*(9./(1.+x*x)+.34*exp(-.09*x));
            }
        } else if(radius<dx && miss<2.5*dx && depth>0.){
            float illum=min(f.primary[i].w,2.)*sat(.5-.5*dot(ray,f.primary[i].xyz));
            color+=vec3(.55,.51,.46)*exp(-sq(miss/dx)*1.7)*(illum+.38*f.eventData.w);
        }
        if(f.state.x==10u&&!star&&miss>=radius&&miss<1.49*radius&&depth<nearest)
            color+=ablatingLimb(offset/radius,f.primary[i].xyz,info.w);
        // The accretion sandbox and small shepherd moons share the same
        // local-space intersection as macroscopic impact fragments.
        float rockSeed=planetary?f.obj[i].vel.w:0.;
        if(f.state.x==13u&&!star)rockSeed=f.obj[i].vel.w>0.?f.obj[i].vel.w:float(i+1u);
        if(solar&&kind==11&&(i==12u||i==13u))rockSeed=float(i);
        if(solar&&kind>=15&&kind<=19)rockSeed=37.*float(kind)+float(i);
        if(rockSeed>0.){
            if(miss<=1.41*radius)asteroid(i,ray,rockSeed,pixel,nearest,color);
            continue;
        }
        if(miss>radius*(saturn?ringExtent(kind):star?max(1.001,stretch):1.13)) continue;
        // Ray vs stretched donor in a volume-preserving tidal basis.
        vec3 ro=-body.xyz/radius;
        vec3 rd=ray;
        if(stretch>1.){
            float transverse=sqrt(stretch);
            ro=ro*transverse+axis*dot(ro,axis)*(1./stretch-transverse);
            rd=rd*transverse+axis*dot(rd,axis)*(1./stretch-transverse);
        }
        float t=-dot(ro,rd)/dot(rd,rd);
        vec3 delta=ro+t*rd;
        float impact=length(delta);
        float boundary=1.;
        if(star&&(solar||f.state.x==2u)&&impact>.98&&impact<1.01&&dx<.02*radius){
            vec3 granule=transpose(bodyFrame(i))*normalize(delta);
            granule.xz=rotate2(info.z)*granule.xz;
            boundary+=.0018*(fbm(granule*99.+vec3(0.,mod(f.screen.z*.19,90.),0.))-.5);
        }
        float chord=sqrt(max(0.,(boundary*boundary-impact*impact)/dot(rd,rd)));
        float hit=t-chord;
        vec3 sun=f.primary[i].xyz;
        vec3 pole=ringPole(kind);
        bool cloudWorld=kind>=6&&kind<=9&&(solar||f.state.x==2u||f.state.x==3u||
            (f.state.x==19u&&f.damage.x>.16));
        vec3 radial=normalize(delta-rd*chord),normal=radial;
        vec4 land=vec4(0.);
        bool solid=impact<boundary&&hit>0.;
        bool localImpact=f.surface[i].w>0.;
        if(localImpact)kind=int(f.surface[i].w);
        bool terrain=(solar||f.state.x==2u||localImpact||(planetary&&i==1u))&&!star&&!cloudWorld&&kind<=14;
        float footprint=dx/radius;
        if(terrain&&radius>dx*3.&&f.geo.x!=10.){
            solid=terrainHit(i,kind,ro,rd,info.z,footprint,hit,radial,normal,land);
            footprint=pixel*max(hit,.0001);
        }
        if(cloudWorld&&radius>dx*6.){
            float opacity;
            color=gasColumn(i,ray,color,nearest,opacity);
            color=gasMicro(i,ray,color,opacity,pixel);
            if(opacity>.55)nearest=min(nearest,max(0.,t-sqrt(max(0.,1.-impact*impact)))*radius);
        }else if(solid && hit*radius<nearest){
            vec3 n=normal;
            if(star){
                float kelvin=info.w;
                if(f.state.x==4u) kelvin=i==0u?4100.:9200.;
                color=photosphere(transpose(bodyFrame(i))*n,sat(-dot(n,ray)),info.z,kelvin,pixel*max(hit,.0001));
                if(solar)color*=1.+6.*(1.-smoothstep(1.,16.,radius/dx));
                if(f.state.x==3u){
                    vec3 cold=vec3(.123,.048,.021);
                    color*=mix(cold,vec3(1.14,.93,.68),ignition())*(1.+2.5*flashStrength());
                }
                if(f.state.x==17u||f.state.x==14u){
                    vec3 tint=mix(vec3(1.,.21,.073),vec3(1.,.83,.46),smoothstep(3450.,5950.,kelvin));
                    color*=mix(tint,vec3(.33,.56,1.),smoothstep(5900.,10400.,kelvin));
                }
                if(kind==3)color=color.bgr*2.;
                if(f.state.x==20u)color*=.065+.94*f.damage.y;
            } else {
                if(f.state.x!=2u&&i>0u) sun=normalize(f.obj[0].pos.xyz-body.xyz-n*radius);
                color=planet(i,n,ray,sun,kind,info.z,footprint,radial,land);
                if(saturn && abs(dot(sun,pole))>1e-5){
                    float shadow=-dot(n,pole)/dot(sun,pole);
                    if(shadow>0.)color*=1.-ringOpacity(kind,length(n+sun*shadow));
                }
            }
            nearest=hit*radius;
        } else if(!star&&terrain&&length(ro)<1.09){
            // From inside the atmosphere the closest point may be behind
            // the observer. Use the local zenith instead of clipping at t=0.
            float z=dot(normalize(ro),ray);
            float day=smoothstep(-.20,.54,dot(normalize(ro),sun));
            float optical=day*exp(-max(0.,length(ro)-1.)*65.)/(.19+max(0.,z));
            vec3 a=airColor(kind)*min(2.,f.primary[i].w)*optical;
            color=color*exp(-4.*length(a))+.54*a;
            if(length(a)>.12)nearest=min(nearest,radius);
        } else if(!star&&t>0.&&impact>=1.){
            float a=exp(-58.*(impact-1.))*smoothstep(-.24,.47,dot(delta,sun));
            color+=a*airColor(kind)*min(3.,f.primary[i].w);
        }
        if(solar&&kind==4&&f.geo.x>=11.&&solid){
            float airMass=1.-exp(-hit*(f.geo.x==11.?94.:168.));
            color+=vec3(.017,.024,.035)*(.67+.33*dot(normal,radial));
            color=mix(color,vec3(.25,.46,.67),airMass*.79);
        }
        if(solar&&kind==4&&((f.geo.x>=5.&&f.geo.x<=9.)||f.geoView.y>.5)){
            color=aerial(i,ro,rd,solid?hit:1.e5,sun,info.z,color);
            if(dot(normalize(ro),sun)>.02)nearest=min(nearest,radius);
        }
        if(saturn && abs(dot(ray,pole))>1e-5){
            float plane=-dot(ro,pole)/dot(ray,pole);
            if(plane>0.&&plane*radius<nearest){
                vec3 p=ro+ray*plane;
                float light=dot(p,sun)<0. ? smoothstep(.92,1.05,length(cross(p,sun))) : 1.;
                float activeRing=f.rings.x==float(i)?f.rings.w:0.;
                float opacity=ringOpacity(kind,length(p))*(1.-.55*activeRing);
                opacity*=mix(.12,1.,smoothstep(.14,1.5,plane));
                float power=min(f.primary[i].w,4.);
                power=mix(power,pow(max(.0001,power),.22),activeRing);
                vec3 ice=kind==7?vec3(.51,.418,.32):vec3(.35,.38,.41);
                color=mix(color,ice*(.22*f.eventData.w+light*power),opacity);
            }
        }
    }
    if(f.state.x==2u)color=mix(color,distantSky,smoothstep(1.21e10,1.36e10,length(f.eye.xyz)));
    if(planetary)color=impactGlare(color,ray,nearest);
    if(f.state.x>=14u&&f.state.x<=18u)color=binaryEffects(color,ray,nearest);
    if(f.state.x==19u||f.state.x==20u)color=feedingDisk(color,ray,nearest);
    if(burst)color=nova(color,ray,nearest);
    // Collision particles use an explicit occlusion test to permit splashes
    // between the camera and the target. The grid performs its own test.
    radiant=vec4(max(color,vec3(0.)),(planetary||burst||f.state.x==19u||f.rings.w>0.||nearest>=1e30)?1.:0.);
}
