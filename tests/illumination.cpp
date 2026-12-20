#include "radiation.hpp"
#include "world.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>

void check(bool condition,const char* message){
    if(!condition) throw std::runtime_error(message);
}
Frame step(World& world,int count=1){
    Frame f{};
    while(count-- >0)f=world.step(.05,540,960,2);
    return f;
}
int main(){
    using namespace radiation;
    double irradiance=flux(1.,{0,0,1});
    check(irradiance==1 && flux(1.,{0,0,2})==.25,"inverse square");
    double T=equilibrium(irradiance,.3);
    check(T>254&&T<255,"Earth energy balance without greenhouse");
    check(reflected(1.,.4,{1,0,0},{2,0,0},1)==.1,"full phase");
    check(reflected(1.,.4,{1,0,0},{-2,0,0},1)<1.e-12,"dark phase");
    std::cout<<"solar reference at 1 and 2 AU: 1, 0.25. Earth equilibrium K: "<<T<<'\n';
    World world;
    world.load([](const char* name){
        std::ifstream stream(std::string("app/src/main/assets/")+name,std::ios::binary);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(stream),{});
    });
    world.scene(1);
    auto sc=step(world);
    check(sc.primary[3][3]>.94&&sc.primary[3][3]<1.06,"sun to Earth");
    check(sc.primary[5][3]<.05&&sc.primary[5][3]>.03,"sun to Jupiter");
    check(sc.bounce[9][3]>0.,"earthshine");
    std::cout<<"Earth, Jupiter, reflected to Moon: "<<sc.primary[3][3]<<", "<<sc.primary[5][3]<<", "<<sc.bounce[9][3]<<'\n';
    world.scene(0);
    world.gesture(7,-1);
    auto f=step(world);
    check(f.state[0]==10&&f.obj[1].info[3]<245&&world.anchor()==1,"start cold");
    float cold=f.obj[1].info[3],peak=cold;
    for(int i=1;i<600;i++){
        f=step(world);
        peak=std::max(peak,f.obj[1].info[3]);
        check(f.obj[1].info[3]>0&&f.obj[1].info[3]<830,"finite temperature");
    }
    std::cout<<"temperature K initial, peak, final: "<<cold<<", "<<peak<<", "<<f.obj[1].info[3]<<'\n';
    check(peak>530&&f.obj[1].info[3]<245,"heating then refreezing");
    world.gesture(9);world.gesture(13,1);
    auto on=step(world,20);
    check(on.eventData[3]>.99&&on.screen[2]==f.screen[2]&&on.obj[1].info[3]==f.obj[1].info[3],"night does not alter physics");
    world.gesture(13,0);
    check(step(world,20).eventData[3]<.01,"night off");
    for(int mode:{6,8}){
        world.scene(mode);
        auto fast=step(world,80);
        check(fast.eventData[0]>0&&fast.eventData[2]==1,"impact");
        world.gesture(10,-.62,0);
        auto slow=step(world,80);
        check(slow.eventData[1]<fast.eventData[1]&&slow.eventData[0]<fast.eventData[0],"speed responds to tap");
        world.scene(mode);
        f=step(world,400);
        int early=0;
        for(unsigned j=2;j<f.counts[3];j++)early+=f.bound[j/4][j%4]>.5f;
        check(early>0,"satellites after 20 seconds");
        std::cout<<"mode "<<mode<<" at 20 s: "<<early<<" candidate satellites\n";
        f=step(world,2000);
        check(f.screen[2]>119.9&&world.anchor()==1&&f.counts[3]>2,"continuous integration");
        int bound=0;
        for(unsigned j=2;j<f.counts[3];j++)bound+=f.bound[j/4][j%4]>.5f;
        std::cout<<"mode "<<mode<<" at t="<<f.screen[2]<<" s: "<<f.counts[3]-2<<" fragments, "<<bound<<" candidate satellites\n";
        // A major impact can destabilize every satellite at periapsis.
        // Check the longer lived population in the lower-energy encounter.
        if(mode==8)check(bound>0,"persistent asteroid-impact satellites");
    }
}
