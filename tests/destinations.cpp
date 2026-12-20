#include "world.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <stdexcept>

int main(){
    World w;
    w.load([](const char* name){
        std::ifstream file(std::string("app/src/main/assets/")+name,std::ios::binary);
        if(!file)throw std::runtime_error(name);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(file),{});
    });
    auto frame=[&](){
        Frame f=w.step(0,360,640);
        assert(f.counts[3]<=32&&f.counts[3]>0&&std::isfinite(length(w.position())));
        return f;
    };
    auto visit=[&](int expected){
        int mode=w.mode(),key=w.anchor();
        double day=w.epoch();
        auto pose=w.position();
        Frame old=frame();
        w.gesture(18);
        assert(w.mode()==expected);
        if(expected==8){
            auto simulation=frame();
            assert(simulation.surface[1][3]>0);
            if(key==3)assert(simulation.surface[1][3]==4);
        }
        for(int j=0;j<20;j++)w.step(.06,360,640);
        w.gesture(19);
        auto now=frame();
        assert(w.mode()==mode&&w.anchor()==key&&day==w.epoch());
        assert(length(pose-w.position())<1.e-12);
        for(int i=0;i<3;i++)assert(now.forward[i]==old.forward[i]);
        assert(now.surface[0][0]==old.surface[0][0]);
    };
    for(int i=1;i<=14;i++){
        w.gesture(15,i);
        frame();
        assert(w.mode()==1&&w.anchor()==(i==14?10:i>10?i:i-1));
        visit(i>=6&&i<=9?21:i==1?14:8);
    }
    for(int i=0;i<16;i++){
        w.gesture(16,i);
        auto f=frame();
        assert(w.mode()==2&&w.anchor()>=1000);
        if(i==0)visit(0);
        if(i>=14)assert(w.anchor()>=5000&&f.primary[0][3]>0);
    }
    for(int i=0;i<22;i++){w.gesture(14,i);assert(w.mode()==i);frame();}
    w.gesture(17,1);
    Frame first=frame();
    assert(first.obj[0].info[0]==12&&first.primary[0][3]>0);
    visit(8);
    w.gesture(17,0);
    assert(frame().surface[0][0]!=first.surface[0][0]);
    w.gesture(17,1);
    assert(frame().surface[0][0]!=first.surface[0][0]);
    w.gesture(17,-1);
    assert(first.surface[0][0]==frame().surface[0][0]);
    w.gesture(23); assert(frame().environment[3]==1);
    w.gesture(23); assert(frame().environment[3]==0);
    for(int i=1;i<=4;i++){
        w.gesture(21);
        auto f=w.step(.016,360,640);
        assert(w.mode()==1&&w.anchor()==3&&f.environment[2]==i);
        assert(f.focus[3]/f.obj[3].pos[3]>1.);
        visit(8);
    }
    w.gesture(25);
    auto horizon=frame();
    assert(horizon.focus[3]<1.002*horizon.obj[3].pos[3]);
    visit(8);
    w.gesture(25);
    assert(frame().focus[3]>4*horizon.obj[3].pos[3]);
    w.gesture(20); assert(frame().environment[1]==0);
    w.gesture(24,2);assert(frame().surface[3][2]==2);
    w.gesture(24,2);assert(frame().surface[3][2]==0);
    w.gesture(9);auto f=frame();assert(f.environment[0]==w.step(.07,360,640).environment[0]);
    w.gesture(22);assert(w.anchor()==-1);
    w.gesture(26);assert(frame().environment[1]==2&&w.epoch()==-652.);
    for(int i=0;i<320;i++)w.step(.1,360,640);
    assert(w.epoch()==-649.);
    w.gesture(26);assert(frame().environment[1]==1);
    std::cout<<"14 solar, 16 atlas, 22 scenes, return pose, generated travel, weather and map switches OK\n";
}
