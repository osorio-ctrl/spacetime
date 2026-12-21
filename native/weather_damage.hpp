#pragma once
#include "city_mesh.hpp"
#include "math3.hpp"
#include <array>

namespace city {
// Removable sheet metal, transformer covers and retaining boards. A mesh
// group moves as one rigid piece, with the same local pivot as the GPU.
struct Damage {
    struct Part {
        Vec3 origin{}, delta{}, v{};
        double area=0,mass=1,radius=.25,limit=1e8,angle=0,omega=0;
        bool loose=false;
    };
    std::array<Part,64> pieces{};
    Vec3 transformer{};
    double age=-1,clock=0,wet=0,wind=0;
    bool tripped=false;
    int mode=0;
    void build(Mesh& mesh){
        const float base=mesh.ground(11,-16)+.14f;
        transformer={11,base+1.34,-16};
        mesh.box({10,base-.3f,-17},{12,base+.22f,-15},0x89877e,Concrete);
        mesh.box({10.24f,base+.22f,-16.85f},{11.76f,base+1.41f,-15.15f},0x314645,Metal);
        for(int i=0;i<3;++i){
            float z=-16.52f+.52f*i;
            mesh.beam({11,base+1.41f,z},{11,base+1.96f,z},.083f,0x9d7e61,Metal);
            for(int j=0;j<5;++j){
                float y=base+1.45f+j*.089f;
                mesh.box({10.91f,y,z-.09f},{11.09f,y+.046f,z+.09f},0xbdb098,Stone);
            }
        }
        for(int i=0;i<64;++i){
            Part& b=pieces[i];
            if(i>=48&&i<56){
                Vec3 lo{1.e5,1.e5,1.e5},hi=-lo;
                for(const auto& v:mesh.vertices)if(v.group==64u+unsigned(i)){
                    lo.x=std::min(lo.x,double(v.pos.x)); hi.x=std::max(hi.x,double(v.pos.x));
                    lo.y=std::min(lo.y,double(v.pos.y)); hi.y=std::max(hi.y,double(v.pos.y));
                    lo.z=std::min(lo.z,double(v.pos.z)); hi.z=std::max(hi.z,double(v.pos.z));
                }
                if(lo.y<=hi.y){
                    b.origin=(lo+hi)*.5;b.radius=2.4;b.area=45;b.mass=465;b.limit=46000;
                    continue;
                }
            }
            auto first=mesh.vertices.size();
            bool casePart=i<12;
            float x=casePart?10.18f: i<48?10.5f:13.4f+(i%4)*1.35f;
            float z=casePart?-16.81f+(i%6)*.30f:i<48?-34.f+(i-12)*1.24f:2.7f+(i-48)/4*1.17f;
            float y=casePart?base+.28f+i/6*.56f:mesh.ground(x,z)+.16f;
            if(casePart){
                mesh.box({x,y,z},{x+.06f,y+.55f,z+.278f},0x7a8479,Metal);
                for(int j=0;j<6;j++)mesh.box({x-.02f,y+.05f+j*.063f,z+.022f},{x,y+.08f+j*.063f,z+.255f},0x384440,Metal);
            }else if(i<48){
                mesh.box({x,y,z},{x+.049f,y+2.f,z+1.23f},i%3?0x3c626b:0x496975,Metal);
                for(int k=0;k<7;++k)
                    mesh.box({x-.024f,y,z+.17f*k},{x,y+2,z+.17f*k+.04f},0x648792,Metal);
                if(i%3==1){
                    // Paste the festival print on the street side of the ribs.
                    auto q=[&](float u,float h){return P{x-.031f,y+h,z+u};};
                    mesh.quad(q(.08f,1.85f),q(1.14f,1.85f),q(1.14f,.22f),q(.08f,.22f),
                              (i/3)%2?0x136473:0xcb4932,Poster);
                }
                if(i%6==0)mesh.box({x-.01f,y+1.40f,z+.23f},{x,y+1.75f,z+.91f},0xedb84a,Paint);
            }else{
                mesh.box({x,y,z},{x+1.1f,y+.93f,z+1},0x956b40,Wood);
                for(float side:{.1f,.85f})mesh.box({x+side,y-.01f,z-.02f},{x+side+.072f,y+.96f,z+1.02f},0x725032,Wood);
            }
            mesh.motion(first,64+i);
            P middle=casePart?P{x+.03f,y+.27f,z+.14f}:i<48?P{x,y+1,z+.61f}:P{x+.55f,y+.46f,z+.5f};
            b.origin={middle.x,middle.y,middle.z};
            b.radius=casePart?.15:i<48?.68:.56;
            b.area=casePart?.15:i<48?2.44:1.1;
            b.mass=casePart?2.4:i<48?11.+i%9:28.+i%6;
            b.limit=(casePart?430.:i<48?958.:410.)*(1.+.08*(i%7));
        }
    }
    void fault(){
        age=0;tripped=true;
        for(auto& b:pieces){
            Vec3 r=b.origin+b.delta-transformer;
            double d=length(r);
            if(d>9)continue;
            double impulse=330*b.area/(.35+d*d);
            if(impulse*65.<b.limit)continue;
            b.loose=true;
            b.v+=normalized(r+Vec3{0,.82,0})*std::min(23.,impulse/b.mass);
            b.omega+=5.;
        }
    }
    Vec3 core()const{return {3.+4.*sin(clock*.46),0.,-40.+27.*sin(.22*clock)};}
    // Semi-implicit integration of quadratic drag, gravity and ground impacts.
    void step(const Mesh& mesh,double dt){
        if(dt<=0.)return;
        if(age>=0)age+=dt;
        if(mode>1)clock+=dt;
        wet+=((mode==0?0.:mode==1?.76:1.)-wet)*(-std::expm1(-dt*(mode?1.8:.35)));
        wind+=((mode==2?1.:0.)-wind)*(-std::expm1(-dt*2.));
        if(mode>=2&&!tripped&&clock>5.3)fault();
        for(size_t i=0;i<pieces.size();++i){
            auto& b=pieces[i];
            if(mode<2&&wind<.01&&!b.loose)continue;
            Vec3 p=b.origin+b.delta,d=p-core(); d.y=0;
            double r=std::max(1.,length(d)),a=std::min(r/13.,13./r);
            double gust=1.+.14*sin(3.8*clock+.18*p.x+.12*p.z);
            Vec3 flow=(Vec3{d.z,0,-d.x}*(63.*a/r)-d*(12.*a/r)+Vec3{0,42./(1.+r*r/576.),0})*(wind*gust);
            if(mode==3)flow+=Vec3{-42.,11.,-23.}*gust;
            Vec3 slip=flow-b.v;
            double speed=length(slip);
            double drag=.5*1.225*1.15*b.area*speed;
            if(!b.loose&&drag*speed<b.limit)continue;
            b.loose=true;
            b.v+=slip*std::min(.92,drag*dt/b.mass);
            b.v.y-=9.81*dt;
            b.delta+=b.v*dt;
            b.omega+=(.14*speed*(i%2?1.:-1.)-b.omega)*dt*2.;
            b.angle=std::remainder(b.angle+b.omega*dt,6.283185307179586);
            double floor=mesh.ground(float(p.x),float(p.z))+b.radius-b.origin.y;
            if(b.delta.y<floor){
                b.delta.y=floor;
                b.v.y=std::max(0.,-.24*b.v.y);
                b.v.x*=.88;b.v.z*=.88;b.omega*=.8;
            }
        }
    }
    void advance(const Mesh& mesh,double dt){
        dt=std::clamp(dt,0.,.25);
        int n=int(std::ceil(dt*120.));
        for(int j=0;j<n;j++)step(mesh,dt/n);
    }
};
}
