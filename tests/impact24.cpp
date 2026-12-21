// Offscreen Vulkan test of the actual impact dispatch, independent of UI timing.
#include "renderer.hpp"
#include "frame.hpp"
#include "physics.hpp"
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>

namespace {
constexpr int count=10000;
void put(float* p,Vec3 v,double w=0){
    p[0]=float(v.x);p[1]=float(v.y);p[2]=float(v.z);p[3]=float(w);
}
struct Statistics{
    int flying=0, core=0, landed=0, spray=0;
    float maxRadius=0;
    explicit Statistics(const std::vector<float>& b){
        assert(b.size()==8*count);
        for(float q:b)assert(std::isfinite(q));
        for(int i=0;i<count;i++){
            const float* p=b.data()+8*i;
            if(p[7]<=0)continue;
            if(p[7]>=2000){landed++;continue;}
            flying++;
            if(i%32<8)core++;
            if(i%32>=28)spray++;
            maxRadius=std::max(maxRadius,std::hypot(p[0],p[1],p[2]));
        }
    }
};

void exercise(Renderer& r,int scene){
    physics::Sandbox s(scene);
    s.continueAfterImpact=true;
    Frame f{};
    f.eye[2]=7; f.eye[3]=.58;
    f.forward[2]=-1;f.right[0]=1;f.up[1]=1;
    f.focus[3]=7;f.params[1]=1;f.params[2]=1;
    f.counts[0]=count;f.state[0]=scene;f.state[1]=1;
    auto run=[&](double dt){
        s.advance(dt);
        f.screen[2]=float(s.time);f.screen[3]=float(dt);
        double age=s.eventTime<0?-1:s.time-s.eventTime;
        put(f.eventData,{age,s.eventEnergy,1});
        put(f.impact,s.eventNormal,1);
        put(f.damage,{s.localHeat,s.globalHeat,s.craterSize},s.historyCount);
        put(f.gas,s.impactOffset,s.impactorRadius);
        put(f.wake[0],s.impactVelocity,s.impactorMass);
        put(f.wake[1],s.targetOffset,s.targetRadius);
        for(int i=0;i<8;i++){
            auto& h=s.fallback[i];
            put(f.wake[2+i],h.normal,h.time<0?-1:s.time-h.time);
        }
        for(int j=0;j<s.historyCount;j++){
            auto& h=s.history[j];
            put(f.scars[j],h.normal,h.craterSize);
            f.scarAge[j][0]=float(s.time-h.time);
        }
        f.counts[3]=s.bodies.size();
        for(unsigned j=0;j<f.counts[3];j++){
            auto b=s.bodies[j];
            auto& o=f.obj[j];
            put(o.pos,b.p-s.bodies[1].p-Vec3{0,0,7},b.radius);
            put(o.vel,b.v);
            put(o.info,{double(b.type),b.mass,0},300);
            put(f.primary[j],{-.8,0,.6},1);
        }
        if(scene==11&&age>=0&&age<dt)f.state[1]=1;
        if(!r.draw(f))throw std::runtime_error("draw failed");
        f.state[1]=0;
        return r.readParticles(count);
    };
    assert(Statistics(run(0)).flying==0);
    while(s.eventTime<0&&s.time<6)s.advance(1./240);
    assert(s.eventTime>0);
    auto contact=run(0);
    Statistics first(contact);
    assert(first.core>=2495);
    assert(s.impactorMass>0&&s.targetRadius>0);
    auto sep=length(s.impactOffset-s.targetOffset);
    assert(std::abs(sep-s.impactorRadius-s.targetRadius)<.022);
    assert(dot(s.impactVelocity,s.eventNormal)<0);
    for(int i=0;i<count;i++)if(i%32<8){
        auto p=contact.data()+8*i;
        assert(length(Vec3{p[0],p[1],p[2]}-s.impactOffset)<s.impactorRadius+.001);
    }
    Statistics blast(run(.42));
    assert(blast.flying>1200&&blast.maxRadius>1.2);
    int spray=0;
    Statistics late=blast;
    for(int j=0;j<32;j++){
        late=Statistics(run(.13));
        spray=std::max(spray,late.spray);
    }
    auto frozen=run(0);
    assert(frozen==run(0));
    if(scene!=11){
        assert(s.fallback[0].time>s.eventTime&&s.fallback[0].energy>0);
        assert(late.landed>200&&spray>0);
    }else assert(s.historyCount>0&&spray>0);
    std::cout<<"scene "<<scene<<" contact cores "<<first.core<<" blast "<<blast.flying
             <<" landed "<<late.landed<<" max secondary "<<spray<<std::endl;
    s.reset(scene);
    assert(s.fallback.front().time<0&&s.impactorRadius==0);
}
}
int main(int argc,char**argv){
    if(argc!=2)return 2;
    Renderer r(nullptr,[&](const char* file){
        std::string path=std::string(file).ends_with(".spv")?argv[1]:"app/src/main/assets";
        std::ifstream data(path+"/"+file,std::ios::binary);
        if(!data)throw std::runtime_error("missing "+path+"/"+file);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(data),{});
    },96,96);
    std::cout<<r.deviceName()<<std::endl;
    for(int scene:{6,8,12,11})exercise(r,scene);
}
