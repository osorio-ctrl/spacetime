#pragma once
#include "city_mesh.hpp"
#include <cmath>

namespace city::rail {
constexpr float axis=-90, gauge=1.435f;
constexpr uint32_t cream=0xffedc4, iron=0x28323f, green=0x14706b, red=0xb64039;
inline float grade(const Mesh& m){
    float highest=-100;
    for(int z=-450;z<=450;z+=90)highest=std::max(highest,m.ground(axis,z));
    return highest+7.2f;
}
// One journey out and back. Ease to rest for six seconds at each terminus.
inline float position(double time){
    double t=std::fmod(std::abs(time),100.);
    bool reverse=t>=50;
    double u=std::clamp((t-(reverse?50:0)-6)/44.,0.,1.);
    return float((reverse?1:-1)*320*(1-2*u*u*(3-2*u)));
}
inline void build(Mesh& m){
    float y=grade(m);
    auto p=[&](float x,float h,float z){return P{axis+x,y+h,z};};
    auto box=[&](float x,float h,float z,float w,float a,float d,uint32_t c,Material mat=Solid){
        m.box(p(x-w/2,h,z-d/2),p(x+w/2,h+a,z+d/2),c,mat);
    };
    for(int i=-12;i<=12;i++){
        float z=30.f*i;
        if(std::abs(i)==12)z=346.f*(i>0?1:-1);
        float bottom=m.ground(axis,z)-y-.1f;
        box(0,bottom,z,1.25f,-bottom-1.1f,1.55f,0xab9d8c,Stone);
        box(0,-1.24f,z,6.9f,.54f,1.88f,0xdacbb2);
        for(float s:{-1.f,1.f}){
            m.beam(p(.42f*s,-2.9f,z),p(2.94f*s,-1.22f,z),.41f,green);
            box(s*3.4f,-.38f,z,.13f,5.7f,.16f,iron);
        }
        box(0,5.17f,z,7,.16f,.22f,iron);
    }
    for(int i=-7;i<7;i++){
        float z=i*50+25;
        box(0,-.74f,z,7.18f,.52f,50,0x907563,Concrete);
        for(float s:{-1.f,1.f}){
            box(s*3.52f,-.54f,z,.17f,.65f,50,green);
            box(s*1.7f,4.79f,z,.038f,.035f,50,iron);
            for(float k:{-1.f,1.f})box(s*1.7f+k*gauge*.5f,-.10f,z,.095f,.1f,50,0xbdbfc4,Metal);
        }
    }
    for(int i=-435;i<=435;i++){
        float z=i*.8f;
        // A transverse strip passes under both pairs of rails.
        m.quad(p(-2.91f,-.098f,z-.13f),p(2.91f,-.098f,z-.13f),
               p(2.91f,-.098f,z+.13f),p(-2.91f,-.098f,z+.13f),0x614335,Wood);
    }
    for(float end:{-320.f,320.f})for(float s:{-1.f,1.f}){
        box(s*4.92f,.18f,end,3.36f,.68f,52,0xe4c498,Tile);
        box(s*3.46f,.86f,end,.29f,.02f,52,0xf9ba47,Paint);
        box(s*4.96f,4.14f,end,3.63f,.16f,46,green,Roof);
        box(s*6.5f,.86f,end,.09f,.94f,52,iron);
        for(int i=-3;i<=3;i++){
            float z=end+7*i;
            box(6*s,.86f,z,.19f,3.29f,.19f,green);
            box(5*s,3.98f,z,1.84f,.11f,.17f,cream,Glow);
            box(5.68f*s,1.25f,z,.64f,.16f,2.95f,0x854934,Wood);
            for(float k:{-1.f,1.f})box(5.68f*s,.86f,z+k,.48f,.39f,.1f,iron);
        }
        // End buffers and a two-aspect signal outside the loading gauge.
        box(1.7f*s,0,end*1.087f,2.4f,1.2f,.4f,red);
        box(3.04f*s,0,end*.91f,.12f,3.52f,.13f,iron);
        box(3.04f*s,2.69f,end*.91f,.5f,.89f,.24f,iron);
        box(3.04f*s,3.14f,end*.91f,.26f,.26f,.27f,0xee6b46,Glow);
    }
    for(int line=0;line<2;line++){
        auto start=m.vertices.size();
        float x=line?1.7f:-1.7f;
        uint32_t paint=line?red:green;
        for(int car=-1;car<=1;car++){
            float z=car*14.6f;
            box(x,.53f,z,2.7f,2.94f,14.3f,cream);
            box(x,.43f,z,2.78f,.74f,14.37f,paint,Coachwork);
            box(x,3.47f,z,2.43f,.24f,14.1f,paint);
            box(x,3.71f,z,1.52f,.27f,5,0x928f85,Metal);
            if(car!=1)box(x,1,z+7.3f,2.34f,2.1f,.32f,iron);
            for(float s:{-1.f,1.f}){
                box(x,.03f,z+s*4.81f,1.86f,.46f,2.36f,iron);
                box(x+1.36f*s,1.28f,z,.045f,.127f,14.27f,paint);
                for(int i=-4;i<=4;i++){
                    float a=z+1.49f*i;
                    if(std::abs(i)==3){
                        box(x+s*1.365f,.88f,a,.044f,2.24f,1.26f,paint);
                        box(x+s*1.39f,.88f,a,.02f,2.24f,.045f,iron);
                    }
                    box(x+s*1.39f,1.64f,a,.042f,1.17f,1.08f,iron,Windshield);
                }
                if(car){
                    box(x+.59f*s,1.57f,z+7.17f*car,1.09f,1.35f,.06f,iron,Windshield);
                    box(x+.84f*s,.86f,z+7.21f*car,.32f,.22f,.1f,cream,Glow);
                }
            }
            m.beam(p(x,3.97f,z-1),p(x,4.4f,z+.6f),.065f,iron);
            m.beam(p(x,4.4f,z+.6f),p(x,4.78f,z-.6f),.065f,iron);
        }
        m.motion(start,57+line);
    }
}
}
