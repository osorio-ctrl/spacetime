#include "world.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
static void require(bool a,const char* reason){ if(!a)throw std::runtime_error(reason); }
int main(){
    World w;
    w.load([](const char* name){
        std::ifstream stream(std::string("app/src/main/assets/")+name,std::ios::binary);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(stream),{});
    });
    auto tick=[&](int frames){Frame f{};while(frames-->0)f=w.step(.05,360,640,2);return f;};
    require(w.mode()==1&&w.anchor()==3,"atlas launch");
    w.scene(0);
    w.gesture(10,-.5);
    require(w.mode()==21&&w.anchor()==0,"shortcut");
    for(int i=0;i<4;i++){
        w.scene(1);
        for(int visit=0;visit<4+i;++visit)w.gesture(10);
        tick(40);
        double date=w.epoch();
        w.gesture(10,-.5);
        Frame f=tick(1);
        require(w.mode()==21 && f.obj[0].info[0]==6+i && f.counts[3]==2,"giant selection");
        require(f.counts[0]==32768 && f.state[1] && f.gas[3]==0 && f.gas[2]==1,"clean entry");
        f=tick(62);
        require(f.gas[0]>.9&&f.gas[1]>.61&&f.gas[2]<1&&f.gas[3]>=10,"deposition");
        w.gesture(9);
        Frame still=tick(35);
        require(still.screen[2]==f.screen[2] && still.gas[2]==f.gas[2] && still.screen[3]==0,"paused");
        w.gesture(9);
        f=tick(55);
        require(f.obj[1].pos[3]==0 && f.wake[0][3]>0&&f.gas[2]==0,"vapor survives");
        f=tick(166);
        require(f.screen[2]<.25&&f.gas[3]==0&&f.gas[2]==1,"cycle");
        w.gesture(10,-.8);
        Frame slow=tick(60);
        w.gesture(10,.8);
        Frame fast=tick(60);
        require(slow.gas[2]>fast.gas[2],"speed responds");
        require(w.epoch()==date,"atlas unchanged");
        std::cout<<"gas world "<<6+i<<" remaining slow/fast at 3s "<<slow.gas[2]<<" "<<fast.gas[2]<<"\n";
    }
    w.scene(19);
    require(tick(1).counts[0]>0,"growth vapor");
    w.gesture(10,-.6);
    require(w.mode()==21&&tick(1).obj[0].info[0]==6,"formation shortcut");
}
