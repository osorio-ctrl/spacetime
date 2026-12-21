#include "world.hpp"
#include <cassert>
#include <iostream>
#include <fstream>
#include <cmath>

int main(){
    World w;
    w.load([](const char* name){
        std::ifstream input(std::string("app/src/main/assets/")+name,std::ios::binary);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(input),{});
    });
    auto run=[&](int steps){
        Frame f{};
        for(int k=0;k<steps;++k){
            f=w.step(.05,360,640);
            assert(std::isfinite(length(w.position()))&&std::isfinite(f.focus[3]));
            assert(f.transit[0]<=128&&f.counts[3]<=32);
        }
        return f;
    };
    auto earth=run(50);
    assert(w.anchor()==3&&earth.obj[3].info[0]==4);
    for(int i=0;i<24;++i){w.gesture(3,.14);run(1);}
    auto foot=run(185);
    assert(foot.cityMesh&&foot.cityMesh->key==5&&foot.transit[1]<3);
    for(int i=0;i<35;++i){w.gesture(3,-.20);run(1);}
    assert(!run(150).cityMesh&&w.anchor()==3);
    std::cout<<"Atlas first, continuous pinch Earth to street and back OK\n";
    for(int poi:{3,4}){
        w.gesture(33,poi);auto outside=run(3);int parent=w.anchor();
        assert(outside.transit[0]>30.);
        w.gesture(3,6);
        auto inner=run(100);
        assert(w.anchor()==20000&&inner.obj[0].info[0]==1&&inner.transit[1]>0);
        w.gesture(3,1.5);
        auto planet=run(60);
        assert(w.anchor()>20000&&planet.obj[0].info[0]==12&&planet.primary[0][3]>0.);
        auto seed=planet.surface[0][0];
        w.gesture(3,-38);run(90);assert(w.anchor()==parent);
        w.gesture(33,poi);run(5);w.gesture(3,6);run(80);w.gesture(3,2);
        assert(run(65).surface[0][0]==seed);
        std::cout<<"Volume "<<parent<<" to stellar orbit, temperate planet, exit and reproducible seed "<<seed<<" OK\n";
    }
    w.gesture(33,4);run(60);w.gesture(14,8);
    auto e=run(1);
    assert(w.mode()==8&&e.screen[2]>.2);
    auto impact=run(85);
    assert(impact.eventData[0]>=0&&impact.gas[3]>0);
    w.gesture(3,-7);run(30);
    assert(w.mode()==2&&w.anchor()==4006);
    w.gesture(14,8);auto again=run(1);
    assert(again.screen[2]>impact.screen[2]);
    std::cout<<"Background physics, collision, zoom out and retained damage OK\n";
    w.gesture(33,4);auto f=run(3);
    bool selected=false;
    for(int j=0;j<int(f.transit[0]);++j){
        auto a=f.shifts[j];
        auto view=[&](float* axis){return axis[0]*a[0]+axis[1]*a[1]+axis[2]*a[2];};
        double depth=view(f.forward);
        double x=.5+.5*view(f.right)/depth/f.eye[3]*640./360.;
        double y=.5-.5*view(f.up)/depth/f.eye[3];
        if(std::abs(x-.5)<.11||x<.02||x>.98||y<.02||y>.98)continue;
        w.gesture(5,x,y);run(90);
        assert(w.mode()!=2||w.anchor()==20000);
        selected=true;break;
    }
    assert(selected);
    std::cout<<"Projected in-volume source selected by double tap OK\n";
}
