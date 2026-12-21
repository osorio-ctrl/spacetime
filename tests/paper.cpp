#include "world.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <set>
#include <zlib.h>

int main(){
    const auto files=[](const char* name){
        std::ifstream f(std::string("app/src/main/assets/")+name,std::ios::binary);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{});
    };
    auto compressed=files("reparto.rgba.z");
    std::vector<uint8_t> rgba(4032*3920*4);
    uLongf n=rgba.size();
    assert(uncompress(rgba.data(),&n,compressed.data(),compressed.size())==Z_OK&&n==rgba.size());
    std::set<uLong> unique;
    for(int i=0;i<252;i++){
        int ink=0,base=0;
        uLong crc=0;
        for(int y=0;y<280;y++){
            auto p=rgba.data()+((i/18*280+y)*4032+i%18*224)*4;
            crc=crc32(crc,p,224*4);
            for(int x=0;x<224;x++){
                if(p[4*x+3]<120)continue;
                ++ink;base=y;
                assert(x>0&&x<223&&y>0&&y<279);
            }
        }
        assert(base>=241&&ink>2000);
        assert(unique.insert(crc).second);
    }
    std::ifstream titles("app/src/main/assets/acciones.txt");
    std::string text;
    for(auto& action:paper::actions){
        assert(std::getline(titles,text)&&text==action.label);
        for(int i=0;i<action.count;++i)assert(std::abs(action.frames[i])<126);
    }
    assert(!std::getline(titles,text));
    for(bool sprint : {false,true}){
        paper::Actor a;
        a.moving=true;
        a.running=sprint;
        Vec3 right{1,0,0},forward{0,0,-1};
        for(int i=0;i<12;i++){
            a.phase=(i+.5)/12.;
            a.heading=forward;
            assert(a.tile(right,forward)==(sprint?60:0)+i);
            a.heading=-forward;
            assert(a.tile(right,forward)==(sprint?84:72)+i);
            a.heading=right;
            assert(a.tile(right,forward)==(sprint?108:96)+i);
            a.heading=-right;
            assert(a.tile(right,forward)==-(sprint?108:96)-i);
        }
    }
    World world;world.load(files);
    auto tick=[&](int times=1){
        Frame f{};
        while(times-->0)f=world.step(.05,540,960);
        return f;
    };
    world.gesture(35);
    auto spawn=tick();
    assert(spawn.cityMesh&&spawn.geoView[3]==1&&spawn.obj[1].info[0]>=126);
    auto street=spawn.cityMesh;
    world.gesture(36,0,.5);
    auto walk=tick(10);
    double pace=spawn.obj[0].pos[2]-walk.obj[0].pos[2];
    assert(pace>.7&&pace<.8);
    world.gesture(36,0,1);
    auto run=tick(10);
    assert(walk.obj[0].pos[2]-run.obj[0].pos[2]>2.);
    assert(run.obj[1].pos[0]-run.obj[0].pos[0]>.7);
    world.gesture(36,0,0);
    world.gesture(37,-1);
    assert(tick(10).obj[0].info[0]==15);
    world.gesture(36,-.4,0);
    auto low=tick(4);
    assert((low.obj[0].info[0]>=16&&low.obj[0].info[0]<=19)||low.obj[0].info[0]>=124);
    world.gesture(36,0,0);
    world.gesture(37,-2);
    assert(tick(3).obj[0].info[0]==23);
    tick(12);world.gesture(37,-1);tick(12);
    world.gesture(37,paper::feint);
    assert(tick(2).geoView[3]==1);
    assert(tick(6).geoView[3]==5);
    world.gesture(37,-2);
    assert(tick(6).obj[0].info[2]>.2);
    for(int i=0;i<paper::count-1;i++){
        world.gesture(37,i,0);
        auto f=tick();
        assert(f.cityMesh==street&&f.obj[0].info[0]==paper::actions[i].frames[0]);
        for(int j=0;j<88;j++){
            auto view=tick();
            for(int k:{0,1})assert(view.obj[k].info[0]>=k*126&&view.obj[k].info[0]<(k+1)*126);
        }
    }
    world.gesture(3,-8);
    assert(!tick(110).cityMesh);
    std::cout<<unique.size()<<" sprites, "<<paper::count<<" actions, locomotion, timed defense and exit OK\n";
}
