#include "world.hpp"
#include "nebula_catalog.hpp"
#include <cassert>
#include <cstring>
#include <memory>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
void driftPose(const Frame& f,int epoch){
    assert(f.geo[0]==10 && std::abs(f.geoView[2]-epoch)<1.e-4);
    for(int i=0;i<8;++i){
        const auto& block=geography::blocks[i];
        const float* q=f.rotors[i];
        // The shader stores the inverse map from the displayed globe to the
        // current geography. Check both the rotation and the resulting location.
        Rotation toDisplayed{q[3],{-q[0],-q[1],-q[2]}};
        assert(std::abs(dot(toDisplayed.v,toDisplayed.v)+toDisplayed.w*toDisplayed.w-1.)<1.e-6);
        const Vec3 present=geography::point(block.lat,block.lon);
        const Vec3 expected=epoch<0 ? geography::point(block.oldLat,block.oldLon) :
                            epoch>0 ? geography::point(block.newLat,block.newLon) : present;
        assert(length(toDisplayed.apply(present)-expected)<1.e-6);
    }
}

void regions(World& w){
    std::ifstream map("app/src/main/assets/weather.rgba",std::ios::binary);
    const std::vector<uint8_t> weather(std::istreambuf_iterator<char>(map),{});
    assert(weather.size()==512*256*4);
    const auto tick=[&](double dt=0.) {return w.step(dt,360,640);};
    for(int i=1;i<=12;++i){
        w.gesture(27,float(i));
        Frame initial=tick();
        assert(w.mode()==1 && w.anchor()==3 && initial.geo[0]==i && initial.geo[1]==0);
        assert(initial.state[1]==1 && initial.environment[3]==0);
        const bool water=i<=4;
        assert((initial.water!=nullptr)==water);
        float expected[4]{};
        geography::meteorology(weather,geography::sites[i],expected);
        for(int k=0;k<4;++k)assert(initial.meteo[k]==expected[k]);
        // Frame::water is borrowed. Preserve the grid before any further step.
        std::unique_ptr<WaterGrid> baseline;
        if(water)baseline=std::make_unique<WaterGrid>(*initial.water);
        else {
            const auto r=initial.obj[3].pos[3];
            const double ratio=i==10 ? 4.2 : 1.+geography::sites[i].height/6371000.;
            assert(initial.counts[3]>3 && std::abs(initial.focus[3]/r-ratio)<1.e-6);
        }
        double day=w.epoch();
        Frame active{};
        for(int k=0;k<20;++k)active=tick(.1);
        assert(std::abs(active.geo[1]-(i==3||i==4?3.:2.))<1.e-5);
        assert(w.epoch()==day && std::isfinite(length(w.position())));
        std::unique_ptr<WaterGrid> running;
        if(water){
            running=std::make_unique<WaterGrid>(*active.water);
            assert(std::memcmp(baseline.get(),running.get(),sizeof(WaterGrid))!=0);
        }
        w.gesture(9);
        auto paused=tick(.1);
        assert(paused.geo[1]==active.geo[1] && paused.environment[0]==active.environment[0]);
        if(water)assert(std::memcmp(running.get(),paused.water,sizeof(WaterGrid))==0);
        w.gesture(1,.16f,-.08f);
        if(water)w.gesture(3,.52f);
        auto adjusted=tick(.1);
        assert(adjusted.geo[2]==-.16f && adjusted.geo[3]==.08f);
        assert(adjusted.geo[1]==paused.geo[1] && (!water || adjusted.geoView[0]<1));
        if(water)assert(std::memcmp(running.get(),adjusted.water,sizeof(WaterGrid))==0);
        w.gesture(9);
        assert(tick(.1).geo[1]>paused.geo[1]);
        w.gesture(10);
        auto reset=tick();
        assert(reset.state[1]==1 && reset.geo[0]==i && reset.geo[1]==0 &&
               reset.geo[2]==0 && reset.geo[3]==0 && reset.geoView[0]==1);
        if(water)assert(std::memcmp(baseline.get(),reset.water,sizeof(WaterGrid))==0);
        if(i==10){
            driftPose(reset,-250);
            Frame drift{};
            for(int n=0;n<250;++n)drift=tick(.1);
            driftPose(drift,0);
            for(int n=0;n<250;++n)drift=tick(.1);
            driftPose(drift,250);
            driftPose(tick(.1),250);
        }
    }
    w.gesture(22);
    const auto released=tick();
    assert(released.geo[0]==0 && !released.water && w.anchor()==-1);
}
}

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
    constexpr double distances[]={0,5.e4,1.48e6,5.2e7,2.1e9,1.4e10};
    for(int scale=1;scale<=5;++scale){
        w.gesture(23,float(scale));
        auto sky=frame();
        assert(w.mode()==2 && w.anchor()==-1 && sky.environment[3]==scale);
        assert(std::abs(sky.focus[3]/distances[scale]-1.)<1.e-6);
        Vec3 pivot{};
        assert(sky.geoView[3]+sky.counts[1]<=w.catalog.stars.size());
        if(scale==5)assert(!sky.counts[0]&&!sky.counts[1]);
        if(sky.geoView[3]>0){
            assert(size_t(sky.geoView[3])==w.catalog.gaiaCount);
            for(size_t j=0;j<w.catalog.gaiaCount;++j){
                auto s=w.catalog.stars[j];
                Vec3 relative=Vec3{s.x,s.y,s.z}-w.position();
                assert(s.lum/dot(relative,relative)<4.e-7);
            }
        }
        if(scale==1)pivot=w.catalog.atlas.at(0).p;
        if(scale==2)pivot=(w.catalog.atlas.at(0).p+w.catalog.atlas.at(1).p)*.5;
        if(scale==3)pivot=w.catalog.atlas.at(7).p;
        assert(std::abs(length(w.position()-pivot)/distances[scale]-1.)<1.e-10);
        visit(7);
        assert(frame().environment[3]==scale);
    }
    for(int id=1;id<=5;++id){
        w.gesture(28,float(id));
        const auto& d=nebulaCatalog[id-1];
        const Frame near=frame();
        assert(w.mode()==2&&w.anchor()==3999+id&&near.nebula[0]==1&&near.nebula[1]==1);
        assert(near.obj[0].info[0]==d.type&&d.type==29+id);
        double range=length(w.position()-d.p);
        assert(std::abs(range-near.focus[3])<1e-6);
        assert(range>d.radius*2&&range<4*d.radius);
        visit(id==3?0:id==4?4:3);
        w.gesture(1,.62f,.28f);
        auto turn=w.step(.1,360,640);
        assert(std::abs(turn.forward[0]-near.forward[0])+std::abs(turn.forward[2]-near.forward[2])>.05);
        assert(std::abs(length(w.position()-d.p)-range)<1.e-6);
        w.gesture(3,2.f);
        for(int j=0;j<14;j++)w.step(.08,360,640);
        auto inside=frame();
        assert(inside.focus[3]<d.radius&&inside.nebula[0]==1);
        assert(std::abs(length(w.position()-d.p)-inside.focus[3])<1.e-6);
        w.gesture(9);
        assert(frame().screen[2]==w.step(.05,360,640).screen[2]);
        w.gesture(28,float(id));
        w.gesture(22);
        assert(w.anchor()==-1);
        w.gesture(5,.5f,.5f);
        assert(w.anchor()==3999+id);
    }
    std::cout<<"5 deep-sky targets, orbit, entry, pause, release and picking OK\n";
    regions(w);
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
    for(int layer=1;layer<=4;++layer){
        w.gesture(24,float(layer));
        auto map=frame();
        assert(map.surface[3][2]==layer && map.geo[0]==0 && !map.water);
        assert(w.mode()==1 && w.anchor()==3 && map.state[1]);
        w.gesture(24,float(layer));
        assert(frame().surface[3][2]==0);
    }
    w.gesture(9);auto f=frame();assert(f.environment[0]==w.step(.07,360,640).environment[0]);
    w.gesture(22);assert(w.anchor()==-1);
    w.gesture(26);assert(frame().environment[1]==2&&w.epoch()==-652.);
    for(int i=0;i<320;i++)w.step(.1,360,640);
    assert(w.epoch()==-649.);
    w.gesture(26);assert(frame().environment[1]==1);
    std::cout<<"14 solar, 16 atlas, 22 scenes, 5 scales, 12 regions, 4 layers, return pose, generated travel, drift, pause, reset and weather OK\n";
}
