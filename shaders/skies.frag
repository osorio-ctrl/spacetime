#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "noise.glsl"
#include "sky_air.glsl"
#include "sky_ground.glsl"
#include "sky_clouds.glsl"
#include "evening_air.glsl"
#include "evening_ground.glsl"
#include "city_shadow.glsl"
#include "arrival.glsl"
#include "painted_sky.glsl"
layout(location=0) in vec2 screenUV;
layout(location=0) out vec4 radiant;
void main(){
    vec3 rd=viewRay(screenUV);
    vec3 ro=f.eye.xyz;
    vec3 sun=f.skySun.xyz;
    int profile=int(f.sky.x),kind=int(f.sky.y);
    if(f.geo.x==30.){
        // Real scans have finite edges. Leave a neutral surround outside
        // the footprint, without inventing adjacent buildings.
        vec3 backdrop=vec3(.006,.011,.021)*(.6+.4*rd.y);
        if(f.geo.w<100000.||f.geo.w>200000.||rd.y>-.03){
            vec3 haze=vec3(.24,.33,.43);
            backdrop=mix(haze,vec3(.065,.090,.071),smoothstep(.0,.22,-rd.y));
            if(f.geo.w>100000.&&f.geo.w<200000.)backdrop*=smoothstep(-.03,.0,rd.y);
            backdrop*=.011+.989*smoothstep(-.18,.03,sun.y);
            if(rd.y>0.){
                float bank=max(smoothstep(.06,.87,f.storm.x),1.-smoothstep(-.20,-.055,sun.y));
                if(bank<1.)backdrop=paintedSky(ro,rd,sun);
                if(bank>0.)backdrop=mix(backdrop,eveningAir(ro*.001,rd,sun,9,4,0.,f.sky.w,
                    min(1,int(f.state.w)),vec3(0.,-1.,0.)),bank);
            }
        }
        if(f.transit.y>230.)backdrop=descentSurface(ro,rd,sun,backdrop);
        radiant=vec4(cityWeather(backdrop,rd,1400.),1.);
        return;
    }
    vec3 color=vec3(-1.);
    if(profile>=6){
        color=eveningAir(ro,rd,sun,profile,kind,f.sky.z,f.sky.w,int(f.state.w),f.geoView.xyz);
        if(kind==4)color=eveningGround(ro,rd,sun,profile,f.sky.w,color);
        else if(rd.y<.12&&(kind<6||kind>9)){
            vec3 ground=skyGround(ro,rd,sun,color,profile,kind,f.sky.z,f.sky.w);
            if(ground.x>=0.)color=ground*(.009+.991*smoothstep(-.185,-.018,sun.y));
        }
    }else if(rd.y<.12 && (kind<6||kind>9)){
        vec3 tangent=normalize(vec3(rd.x,.001,rd.z));
        color=skyGround(ro,rd,sun,panoramaAir(tangent,sun,profile,kind),profile,kind,f.sky.z,f.sky.w);
    }
    if(color.x<0.)color=panoramaClouds(ro,rd,sun,profile,kind,f.sky.z,f.sky.w,int(f.state.w));
    else if(profile<6)color*=.009+.991*smoothstep(-.185,-.018,sun.y);
    if(profile==4&&(kind==4||kind==5)){
        bool dust=kind==5;
        vec3 eye=ro*1000.;
        eye.y+=1.72;
        if(dust)eye.xz+=vec2(hash(f.sky.z),hash(f.sky.z+73.))*18000.;
        eye.y+=1000.*groundHill(eye.xz*.001,dust?1.37:.75);
        vec2 wind=dust?vec2(8.7,3.15):vec2(3.8,1.25);
        float particles=fallingMatter(eye,rd,skyGroundDepthM,wind,f.sky.w,1000.,dust?2:0,false);
        float daylight=.17+.83*smoothstep(-.15,.14,sun.y);
        if(!dust&&skyGroundDepthM<29.){
            vec3 surface=eye+rd*skyGroundDepthM;
            float width=2.*f.eye.w/f.screen.y*skyGroundDepthM;
            particles+=.34*impactCrown(surface.xz,f.sky.w,width);
        }
        color+=particles*(dust?vec3(.39,.216,.087):vec3(.23,.316,.408))*daylight;
    }
    // A camera with partial exposure compensation retains the difference
    // between an inner planet and a more weakly illuminated outer planet.
    float exposure=clamp(pow(max(.0001,f.skySun.w),.19),.23,1.87);
    radiant=vec4(max(color*exposure,vec3(0.)),1.);
}
