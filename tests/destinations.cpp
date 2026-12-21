#include "world.hpp"
#include "rotation.hpp"
#include "nebula_catalog.hpp"
#include "cloud_population.hpp"
#include <cassert>
#include <cstring>
#include <memory>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
bool relative(double value,double expected,double tolerance=1.e-6){
    return std::abs(value/expected-1.)<tolerance;
}

void radiusScale(World& w){
    // Compare physical radii in one unit. The Solar System supplies AU,
    // whereas the atlas and the black hole targets supply parsecs.
    constexpr double auKm=149597870.7, auPerPc=206264.80624709636;
    constexpr double parsecKm=auKm*auPerPc;
    constexpr double solarGM=1.3271244e20, c=299792458.;
    constexpr double rsKm=2.*solarGM/(c*c)/1000.;
    w.gesture(15,1);
    const auto solar=w.step(0,360,640);
    assert(solar.counts[3]>5 && solar.obj[0].info[0]==1 && solar.obj[5].info[0]==6);
    const double sun=solar.obj[0].pos[3]/auPerPc;
    const double jupiter=solar.obj[5].pos[3]/auPerPc;
    assert(relative(sun,695700./parsecKm) && relative(jupiter,69911./parsecKm));
    assert(relative(sun/jupiter,695700./69911.));
    w.gesture(3,-13);
    Frame atlas{};
    for(int i=0;i<40;++i)atlas=w.step(.1,360,640);
    assert(w.mode()==2 && w.anchor()==0 && atlas.obj[0].info[0]==1);
    assert(relative(atlas.obj[0].pos[3],sun,2.e-6));

    auto horizon=[&](int action,int slot,int key,double mass){
        w.gesture(action,float(slot));
        const Frame f=w.step(0,360,640);
        assert(w.mode()==2 && w.anchor()==key && f.counts[3]>0 && f.obj[0].info[0]==0);
        const double radius=f.obj[0].pos[3];
        assert(relative(f.obj[0].info[1],mass));
        assert(relative(radius,rsKm*mass/parsecKm,5.e-5));
        assert(relative(f.focus[3],24*radius));
        return radius;
    };
    const double sgr=horizon(16,0,1000,4.297e6);
    const double m87=horizon(28,14,4013,6.5e9);
    assert(relative(m87/sgr,6.5e9/4.297e6,5.e-5));
    assert(relative(sgr/sun,rsKm*4.297e6/695700.,5.e-5));
    assert(relative(m87/jupiter,rsKm*6.5e9/69911.,5.e-5));
    const double offset=length(w.position()-w.catalog.atlas.at(7).p);
    assert(relative(offset,24*m87));
    w.gesture(22);
    w.gesture(5,.5f,.5f);
    assert(w.anchor()==4013); // the encompassing galaxy must not steal the tap
    std::cout<<"radii pc: Sun "<<sun<<" Jupiter "<<jupiter<<" Sgr A* "<<sgr<<" M87* "<<m87<<"\n";
}

void cosmicFlight(World& w){
    constexpr double start=5.e4,limit=1.4e10;
    const Vec3 center=w.catalog.atlas.at(0).p;
    w.gesture(23,6);
    const auto initial=w.step(0,360,640);
    assert(w.mode()==2 && w.anchor()==-1 && initial.environment[3]==6);
    assert(relative(initial.focus[3],start) && relative(length(w.position()-center),start));
    w.gesture(1,.53f,-.27f);
    Frame f{};
    for(int i=0;i<20;++i) f=w.step(.1,360,640);
    assert(std::abs(f.forward[0]-initial.forward[0])+std::abs(f.forward[1]-initial.forward[1])>.1);
    assert(relative(length(w.position()-center),start));
    const Vec3 rotated=w.position();
    for(int sign:{1,-1}){
        w.gesture(3,3.f*sign);
        bool inside=false;
        for(int step=0;step<80;++step){
            const double prev=f.focus[3];
            f=w.step(.05,360,640);
            const double distance=f.focus[3];
            assert(f.environment[3]==6 && w.mode()==2 && w.anchor()==-1);
            assert(distance>=start*.999999 && distance<=limit*1.000001);
            assert(sign*(distance-prev)>=0 && std::abs(std::log(distance/prev))<=.60001);
            assert(std::isfinite(length(w.position())) && f.counts[3]<=32);
            assert(f.geoView[3]+f.counts[1]<=w.catalog.stars.size());
            if(distance>1.5e6 && distance<2.1e9)inside=true;
        }
        assert(inside && relative(f.focus[3],sign>0?limit:start));
        if(sign>0)assert(!f.counts[0] && !f.counts[1]);
    }
    assert(length(w.position()-rotated)<1.e-5);
    std::cout<<"cosmic flight 50 kpc to 14 Gpc and back, rotation and zoom bounds OK\n";
}

void localSkies(World& w){
    auto tick=[&](double dt=0.){return w.step(dt,360,640);};
    auto check=[](const Frame& f,int profile,int type){
        assert(f.sky[0]==profile && f.sky[1]==type && std::isfinite(f.sky[2]));
        assert(!f.counts[0] && !f.counts[1] && !f.counts[2]);
        assert(!f.water && !f.geo[0] && !f.environment[3]);
        assert(f.eye[3]>0 && std::isfinite(f.eye[3]));
        assert(f.skySun[3]>0 && std::isfinite(f.skySun[3]));
        assert(relative(length({f.skySun[0],f.skySun[1],f.skySun[2]}),1.));
    };
    auto enter=[&](int profile,int type,int choice=0){
        w.gesture(29,float(profile),float(choice));
        auto f=tick();
        check(f,profile,type);
        assert(f.sky[3]==0 && f.state[1]);
        return f;
    };
    auto orbit=[&](){
        int mode=w.mode(),key=w.anchor();
        w.gesture(29,0);
        auto f=tick();
        assert(w.mode()==mode && w.anchor()==key && key>=0 && (mode!=1 || key<32));
        assert(!f.sky[0] && f.counts[3] && f.state[1]);
        const auto& body=f.obj[mode==1?key:0];
        assert(body.pos[3]>0 && f.focus[3]>2.*body.pos[3]);
    };
    // Reusing the current anchor must not turn Mars or a giant into Earth.
    for(int type=3;type<=9;++type){
        w.gesture(15,float(type));
        const Vec3 position=w.catalog.solar(w.epoch()).at(type-1).p;
        for(int profile=1;profile<=10;++profile){
            auto initial=enter(profile,type);
            assert(w.mode()==1 && w.anchor()==type-1);
            assert(relative(initial.skySun[3],1./dot(position,position)));
            if(profile==1){
                // Solar altitude decreases at sunset except on retrograde worlds.
                for(int i=0;i<9;++i)tick(.1);
                const auto later=tick(.1);
                const double sign=type==3 || type==8 ? 1. : -1.;
                assert(sign*(later.skySun[1]-initial.skySun[1])>0);
            }
            orbit();
        }
    }
    for(int slot:{14,15}){
        w.gesture(16,float(slot));
        int key=w.anchor();
        enter(2,14);
        assert(w.mode()==2 && w.anchor()==key && key>=5000);
        orbit();
    }
    w.gesture(17,1);
    int seedKey=w.anchor();
    auto generated=enter(5,14);
    assert(w.mode()==2 && w.anchor()==seedKey && seedKey>=20000);
    orbit();
    assert(enter(5,14).sky[2]==generated.sky[2]);
    orbit();
    assert(enter(5,14,-1).sky[2]!=generated.sky[2]);
    assert(w.mode()==2 && w.anchor()>=20000);
    orbit();
    for(int type:{4,5,3,6}){
        enter(1,type,type);
        assert(w.mode()==1 && w.anchor()==type-1);
        orbit();
    }
    for(int source:{1,2,10}){ // Sun, Mercury, Moon
        w.gesture(15,float(source));
        enter(3,4);
        assert(w.mode()==1 && w.anchor()==3);
        orbit();
    }
    for(int source:{0,8,21}){
        w.scene(source);
        enter(4,4);
        assert(w.mode()==1 && w.anchor()==3);
        orbit();
    }
    w.gesture(27,2); // Leave the river and its grid behind.
    assert(tick().water);
    const auto start=enter(2,4);
    Frame f{};
    for(int i=1;i<=8;++i){
        f=tick(.05);
        check(f,2,4);
        assert(relative(f.sky[3],.05*i) && f.sky[2]==start.sky[2]);
    }
    w.gesture(9);
    const float held=f.sky[3];
    const auto frozen=tick(.1);
    assert(frozen.sky[3]==held && frozen.skySun[1]==f.skySun[1]);
    w.gesture(1,.65f,-.22f);
    for(int i=0;i<5;++i)f=tick(.1);
    double cosine=0;
    for(int i=0;i<3;++i)cosine+=start.forward[i]*f.forward[i];
    assert(cosine<.99 && f.sky[3]==held);
    w.gesture(3,.65f);
    for(int i=0;i<5;++i)f=tick(.1);
    check(f,2,4);
    assert(f.eye[3]<start.eye[3] && f.sky[3]==held);
    const float zoomed=f.eye[3];
    w.gesture(3,-.65f);
    for(int i=0;i<5;++i)f=tick(.1);
    assert(f.eye[3]>zoomed && f.sky[3]==held);
    w.gesture(2,.4f,-.3f);
    w.gesture(4,.35f);
    auto moved=tick(.1);
    assert(moved.sky[3]==held && moved.eye[1]==f.eye[1]);
    assert(std::hypot(moved.eye[0]-f.eye[0],moved.eye[2]-f.eye[2])>.01);
    const Vec3 up{moved.up[0],moved.up[1],moved.up[2]};
    const Vec3 right{moved.right[0],moved.right[1],moved.right[2]};
    const Vec3 forward{moved.forward[0],moved.forward[1],moved.forward[2]};
    assert(dot(up,{f.up[0],f.up[1],f.up[2]})<.99);
    assert(length(cross(right,up)+forward)<1.e-5);
    w.gesture(9);
    assert(relative(tick(.1).sky[3],held+.1));
    const double epoch=w.epoch();
    w.gesture(8,std::log(4.));
    assert(relative(tick(.1).sky[3],held+.5) && w.epoch()==epoch);
    w.gesture(9);
    orbit();
    w.gesture(15,5);
    w.gesture(25);
    auto horizon=tick();
    assert(!horizon.sky[0] && w.anchor()==4 && relative(horizon.focus[3]/horizon.obj[4].pos[3],1.005));
    w.gesture(25);
    assert(!tick().sky[0] && w.anchor()==4);
    enter(3,5);
    w.gesture(25);
    auto returned=tick();
    assert(!returned.sky[0] && w.anchor()==4 && returned.focus[3]>4.*returned.obj[4].pos[3]);
    enter(3,5);
    w.gesture(28,14);
    assert(!tick().sky[0] && w.anchor()==4013);
    std::cout<<"10 local sky profiles, 7 Solar atmospheres, exoplanets, generated worlds, fallback, time, zoom and orbit OK\n";
}

void cycles(World& w){
    const auto tick=[&](double delta=0.){return w.step(delta,360,640);};
    auto vec=[](const float* p){return Vec3{p[0],p[1],p[2]};};
    for(int profile=1;profile<=10;++profile){
        w.gesture(29,profile,4);
        w.gesture(31,1);
        auto first=tick();
        Vec3 sun=vec(first.skySun);
        double epoch=w.epoch();
        for(int i=0;i<300;++i)tick(.1);
        assert(length(sun+vec(tick().skySun))<1.e-5);
        w.gesture(9);
        for(int i=0;i<20;++i)tick(.1);
        assert(length(sun+vec(tick().skySun))<1.e-5);
        w.gesture(9);
        for(int i=0;i<300;++i)tick(.1);
        assert(length(sun-vec(tick().skySun))<1.e-5 && epoch==w.epoch());
        w.gesture(31,0);
        assert(length(sun-vec(tick(.1).skySun))<.0001);
    }
    w.gesture(30,5);
    auto town=tick();
    assert(town.cityMesh);
    w.gesture(31,1);
    float minimum=1;
    for(int i=0;i<600;++i)minimum=std::min(minimum,tick(.1).skySun[1]);
    assert(minimum<0 && length(vec(town.skySun)-vec(tick().skySun))<1.e-5);
    w.gesture(31,2);
    w.gesture(31,1);
    const double start=w.epoch();
    for(int i=0;i<600;++i){
        auto f=tick(.1);
        assert(w.anchor()==9 && w.mode()==1 && f.counts[2]==0);
        Vec3 line=normalized(vec(f.obj[9].pos)-vec(f.obj[3].pos));
        assert(length(line-vec(f.forward))<1.e-6);
        assert(relative(length(vec(f.obj[3].pos))/f.obj[3].pos[3],1.10));
        assert(f.eye[3]>.006 && f.eye[3]<.02);
        for(int j=0;j<19;++j){
            assert(std::abs(f.poles[j][3]-rotation::period(j))<1.e-5);
            assert(length(vec(f.poles[j])-rotation::pole(j))<1.e-6);
            if(j<14)assert(std::abs(f.obj[j].info[2]-rotation::angle(j,w.epoch()))<1.e-5);
        }
    }
    assert(relative(w.epoch()-start,rotation::solarDay(9)));
    w.gesture(9); float before=tick().eye[3];
    w.gesture(3,.3);assert(tick(.1).eye[3]<before);
    w.gesture(1,.1);assert(tick(.1).eye[3]>.5);
    w.gesture(15,4);
    w.gesture(25);
    w.gesture(31,1);
    const auto begin=tick();
    for(int i=0;i<300;++i)tick(.1);
    const auto half=tick();
    const Vec3 initial=normalized(vec(begin.obj[3].pos));
    const Vec3 expected=Rotation::axis(normalized(rotation::pole(3)),std::numbers::pi/rotation::period(3)).apply(initial);
    assert(length(expected-normalized(vec(half.obj[3].pos)))<1.e-5);
    w.gesture(15,4);
    std::cout<<"Local day, pause, recovery, city night, Earth horizon, 19 GPU poles and tracking one lunation OK\n";
}

void living(World& w){
    auto tick=[&](double dt=0.){return w.step(dt,360,640,2);};
    auto go=[&](int id){w.gesture(30,id);return tick();};
    auto shift=[](const Frame& f,int i){auto* p=f.shifts[i];return Vec3{p[0],p[1],p[2]};};
    auto landing=go(5);
    for(int id:{-7,-8,-9,-10}){
        auto view=go(id);
        assert(view.cityMesh==landing.cityMesh&&view.focus[3]==1);
    }
    auto first=go(-12);
    assert(first.transit[1]>1.e7);
    w.gesture(3,7.);
    for(int i=0;i<90;i++){
        auto next=tick(.1);
        assert(next.transit[1]<=first.transit[1]+.20);
        assert(next.cityMesh==landing.cityMesh);
        first=next;
    }
    assert(first.transit[1]>.7&&first.transit[1]<3.);
    go(0); // The optical axis is now over São Paulo, no destination argument.
    w.gesture(3,12.);
    for(int i=0;i<25;i++)first=tick(.1);
    assert(first.cityMesh&&first.cityMesh->key==5&&first.eye[1]<4.);
    w.gesture(32,1);
    for(int i=0;i<25;i++)first=tick(.1);
    assert(first.storm[0]>.72&&first.storm[1]==0.);
    w.gesture(32,2);
    int moved=0;
    for(int i=0;i<80;i++){
        first=tick(.1);
        for(int j=64;j<128;++j)assert(std::isfinite(length(shift(first,j))));
    }
    for(int i=64;i<128;i++)if(length(shift(first,i))>.5)moved++;
    assert(moved>=30);
    w.gesture(9);
    auto held=tick(.1);
    assert(length(shift(first,80)-shift(held,80))<1e-6);
    assert(held.screen[2]==first.screen[2]&&held.transit[3]==first.transit[3]);
    w.gesture(9);w.gesture(32,0);w.gesture(32,4);
    auto blackout=tick();
    assert(blackout.eventData[0]==0.);
    for(auto& r:blackout.energy)for(float x:r)assert(x==0);
    go(0);
    for(int i=0;i<250;++i)tick(.1);
    auto restored=go(5);
    for(auto& r:restored.energy)for(float x:r)assert(x>.95);
    assert(restored.transit[3]!=blackout.transit[3]);
    for(int id:{300689,305746}){
        auto airport=go(id);
        assert(airport.cityMesh->key==id&&airport.cityMesh->runwayLength>0);
        go(-13);
        for(int i=0;i<140;i++)first=tick(.1);
        assert(shift(first,1).y>5);
    }
    city::Walls walls;
    city::Mesh m;
    m.box({-2,0,-2},{2,3,-1},0,city::Brick);walls.build(m);
    assert(relative(length(walls.sweep(m,{0,1.8,0},{0,0,-5})),.79));
    assert(relative(length(walls.sweep(m,{3,1.8,0},{0,0,-5})),5.));
    go(0);
    std::cout<<"Landing, automatic geolocation, wall sweep, rain, "<<moved
             <<" moving parts, freeze, outage and recovery away from the city, two departures OK\n";
}

void cityDestinations(World& w){
    auto tick=[&](double dt=0.){return w.step(dt,640,360);};
    auto go=[&](int key){
        w.gesture(30,float(key));
        return tick();
    };
    auto xyz=[](const float* a){return Vec3{a[0],a[1],a[2]};};
    auto clearance=[](const Frame& f){
        return f.eye[1]-f.cityMesh->ground(f.eye[0],f.eye[2]);
    };
    auto local=[&](const Frame& f,int key){
        assert(w.mode()==1 && w.anchor()==3 && f.cityMesh && f.cityMesh->key==key);
        assert(f.geo[0]==30 && f.geo[3]==key && !f.water);
        for(auto count:f.counts)assert(!count);
        assert(std::isfinite(length(xyz(f.eye))) && f.eye[3]>0 && f.focus[3]>0);
        assert(length(cross(xyz(f.right),xyz(f.up))+xyz(f.forward))<1.e-5);
        assert(length(xyz(f.eye)+xyz(f.forward)*f.focus[3]-xyz(f.focus))<.002);
        assert(clearance(f)>.32f);
    };
    auto select=[&](int key,double lat,double lon){
        auto f=go(key);
        local(f,key);
        assert(f.state[1] && std::abs(f.geo[1]-lat)<2.e-5 && std::abs(f.geo[2]-lon)<2.e-5);
        const auto& m=*f.cityMesh;
        assert(m.triangles()>1000 && m.indices.size()%3==0 && m.radius>0);
        for(auto index:m.indices)assert(index<m.vertices.size());
        bool road=false,paint=false,terrain=false;
        for(const auto& vertex:m.vertices){
            auto p=vertex.pos;
            assert(std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z));
            assert(std::isfinite(vertex.u)&&std::isfinite(vertex.v));
            auto material=vertex.style>>24;
            road|=material==city::Asphalt;
            paint|=material==city::Paint;
            terrain|=material==city::Soil || material==city::Grass;
            if(key>100000)assert(material==city::Photo);
        }
        if(key>100000){
            assert(!m.texture.empty() && m.texture.size()%4==0);
            size_t side=size_t(std::sqrt(m.texture.size()/4));
            assert(side*side*4==m.texture.size());
            if(key==100001 || key==100007){
                // Coarsening the periphery must preserve the central pixel
                // pitch and both edges of the full-resolution photograph.
                const size_t n=size_t(std::sqrt(m.vertices.size()));
                assert(n*n==m.vertices.size() && n<=side && n>2);
                assert(m.triangles()==2*(n-1)*(n-1));
                const double pitch=key==100001?.4:.045;
                assert(relative(m.vertices[n/2].pos.x-m.vertices[n/2-1].pos.x,pitch));
                assert(relative(m.vertices[n-1].pos.x-m.vertices[0].pos.x,(side-1)*pitch));
                for(size_t i=1;i<n;++i)assert(m.vertices[i].u>m.vertices[i-1].u);
            }
        }else if(key==-6)assert(terrain && !road);
        else assert(road && paint);
        return f;
    };
    auto leave=[&](){
        auto f=go(0);
        assert(!f.cityMesh && !f.sky[0] && f.geo[0]==0 && f.counts[3]>3);
        assert(w.mode()==1 && w.anchor()==3 && f.obj[3].info[0]==4);
    };
    w.scene(0);
    constexpr double tokyoLat=35.686963,tokyoLon=139.749462;
    auto tokyo=select(1,tokyoLat,tokyoLon);
    size_t triangles=tokyo.cityMesh->triangles();
    leave();
    // Query before the ephemeris clock advances. Changing the view to
    // the illuminated side of Earth during exit would select another town.
    auto nearest=go(-4);
    local(nearest,1);
    assert(nearest.cityMesh->triangles()==triangles);
    leave();
    select(-6,tokyoLat,tokyoLon);
    leave();
    for(int key:{-29,7293,100000,150010,999999})assert(!go(key).cityMesh);
    select(7292,25.233303,-11.583309);
    auto city=select(5,-23.556734,-46.626966);
    auto mesh=city.cityMesh;
    const double epoch=w.epoch();
    for(int key:{-29,7293,100000,150010,999999})assert(go(key).cityMesh==mesh);

    auto low=go(-5);
    local(low,5);
    assert(low.cityMesh==mesh && clearance(low)>.4 && clearance(low)<1.25);
    auto foot=go(-1);
    local(foot,5);
    assert(foot.cityMesh==mesh && clearance(foot)>1.45 && clearance(foot)<2.35);
    assert(foot.forward[1]>low.forward[1]);
    auto move=[&](int gesture,float x,float y=0){
        w.gesture(gesture,x,y);
        Frame f{};
        for(int i=0;i<10;++i){
            f=tick(.1);
            local(f,5);
            assert(f.cityMesh==mesh && w.epoch()==epoch);
        }
        return f;
    };
    w.gesture(9);
    const auto turn=move(1,.57f,.21f);
    assert(turn.screen[2]==foot.screen[2] && !turn.screen[3]);
    assert(length(xyz(foot.eye)-xyz(turn.eye))<1.e-4);
    assert(dot(xyz(foot.forward),xyz(turn.forward))<.95);
    const auto bank=move(4,.43f);
    assert(dot(xyz(turn.up),xyz(bank.up))<.96);
    const auto pan=move(2,.33f,-.29f);
    assert(length(xyz(bank.eye)-xyz(pan.eye))>1.);
    auto walk=move(3,.65f);
    assert(dot(xyz(walk.eye)-xyz(pan.eye),xyz(pan.forward))>1.);
    assert(walk.screen[2]==foot.screen[2]);
    w.gesture(9);
    auto resumed=tick(.1);
    assert(relative(resumed.screen[2]-foot.screen[2],.1));
    w.gesture(8,float(std::log(2.)));
    assert(relative(tick(.1).screen[3],.2));
    auto high=go(-2);
    local(high,5);
    assert(high.cityMesh==mesh && relative(high.focus[3],city.focus[3]));
    assert(length(xyz(high.eye)-xyz(city.eye))<.001);
    auto orbit=move(1,.6f,.14f);
    assert(length(xyz(high.eye)-xyz(orbit.eye))>10.);
    assert(length(xyz(high.focus)-xyz(orbit.focus))<.001);
    auto closer=move(3,.6f);
    assert(closer.focus[3]<orbit.focus[3]);
    local(go(-3),5);
    auto free=move(1,-.4f,.2f);
    assert(length(xyz(closer.eye)-xyz(free.eye))<.002);
    local(go(-3),5);
    auto back=move(3,-.6f);
    assert(back.focus[3]>free.focus[3]);
    leave();
    select(-6,-23.556734,-46.626966);
    leave();
    select(100001,69.74428873,-163.00997394);
    local(go(-1),100001);
    // Avenue Rd has a survey mesh but no verified geographic coordinates.
    select(100003,0.,0.);
    local(go(-2),100003);
    leave();
    select(100007,52.47765936,13.45030599);
    local(go(-5),100007);
    leave();
    std::cout<<"Town index limits, nearest settlement, two terrain anchors, surveys, city cameras and clock OK\n";
}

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
        if(i==1)assert(w.anchor()==4006 && f.obj[0].info[0]==36);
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
    cosmicFlight(w);
    radiusScale(w);
    visit(0);
    static_assert(nebulaCatalog.size()==13);
    for(unsigned seed=1;seed<=9999;++seed){
        const auto cloud=cloudAt(seed);
        assert(cloud.type==42 && cloud.origin==Provenance::Procedural);
        assert(cloud.radius>=2. && cloud.radius<=66. && length(cloud.p)<22000.);
        assert(length(cloud.p-cloudAt(seed).p)==0.);
    }
    for(int id=1;id<=15;++id){
        if(id==14)continue; // M87* is tested with the other physical radii.
        w.gesture(28,float(id));
        const Frame near=frame();
        const float seed=near.obj[0].info[3];
        if(id==13)assert(seed>0 && seed<10000 && std::floor(seed)==seed);
        const BodyData d=id==13 ? cloudAt(uint32_t(seed)) : nebulaCatalog.at(id==15?12:id-1);
        assert(d.origin==(id==13 ? Provenance::Procedural : Provenance::Estimated));
        assert(w.mode()==2&&w.anchor()==3999+id&&near.nebula[0]==1&&near.nebula[1]==1);
        assert(near.obj[0].info[0]==d.type&&d.type==(id==15?43:29+id));
        double range=length(w.position()-d.p);
        assert(relative(near.obj[0].pos[3],d.radius));
        assert(relative(range,near.focus[3]));
        assert(range>d.radius*1.8 && range<4*d.radius);
        visit(id==3?0:id==4?4:3);
        if(id==13)assert(frame().obj[0].info[3]==seed);
        w.gesture(1,.62f,.28f);
        auto turn=w.step(.1,360,640);
        assert(std::abs(turn.forward[0]-near.forward[0])+std::abs(turn.forward[2]-near.forward[2])>.05);
        assert(std::abs(length(w.position()-d.p)-range)<1.e-6);
        w.gesture(3,2.f);
        for(int j=0;j<14;j++)w.step(.08,360,640);
        auto inside=frame();
        assert(inside.focus[3]<d.radius&&inside.nebula[0]==1);
        assert(relative(length(w.position()-d.p),inside.focus[3],2.e-6));
        w.gesture(9);
        assert(frame().screen[2]==w.step(.05,360,640).screen[2]);
        w.gesture(28,float(id));
        if(id==13){
            auto next=frame();
            assert(w.anchor()==4012 && next.obj[0].info[0]==42 && next.obj[0].info[3]!=seed);
            const auto generated=cloudAt(uint32_t(next.obj[0].info[3]));
            assert(length(generated.p-d.p)>1. && relative(next.obj[0].pos[3],generated.radius));
            assert(relative(length(w.position()-generated.p),next.focus[3]));
        }
        w.gesture(22);
        assert(w.anchor()==-1);
        w.gesture(5,.5f,.5f);
        assert(w.anchor()==3999+id);
    }
    std::cout<<"13 catalogue volumes, 9999 procedural addresses, M87*, orbit, entry, pause, release and picking OK\n";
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
    localSkies(w);
    cycles(w);
    cityDestinations(w);
    living(w);
}
