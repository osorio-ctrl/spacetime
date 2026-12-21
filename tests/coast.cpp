#include "world.hpp"
#include "coast.hpp"
#include "rotation.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace {
void check(bool condition,const char* why) {
    if(!condition)throw std::runtime_error(why);
}
std::vector<uint8_t> readAsset(const char* name) {
    std::ifstream stream(std::string("app/src/main/assets/")+name,std::ios::binary);
    if(!stream)throw std::runtime_error(name);
    return {std::istreambuf_iterator<char>(stream),{}};
}
Vec3 vectorOf(const float* v) {return {v[0],v[1],v[2]};}

void masks() {
    using geography::coast::nearShore;
    check(nearShore(readAsset,36.4,-121.9130859375),"Big Sur SRTM shoreline");
    check(!nearShore(readAsset,36.4,-121.99),"Big Sur offshore");
    check(!nearShore(readAsset,36.4,-121.84),"Big Sur mountains");
    check(nearShore(readAsset,37.85,-122.57),"Pacific coast");
    check(nearShore(readAsset,-34.93,-54.92),"Atlantic coast");
    check(!nearShore(readAsset,0.,0.),"open ocean");
    check(!nearShore(readAsset,23.,13.),"inland");
    check(!nearShore(readAsset,40.4,49.8),"Caspian basin");
    check(!nearShore(readAsset,NAN,-122.),"non-finite latitude");
    check(!nearShore({},36.,0.),"unavailable reader");
    std::vector<uint8_t> mask(1024*512);
    auto load=[&](const char*){return mask;};
    for(int j=0;j<512;++j)for(int i=0;i<512;++i)mask[j*1024+i]=255;
    check(nearShore(load,0.,180.)&&nearShore(load,0.,-180.),"longitude wrap");
    check(!nearShore(load,90.,90.)&&!nearShore(load,-90.,-90.),"pole clamp");
    mask.clear();
    check(!nearShore(load,0.,0.),"empty mask");
}

// Aim using public gestures and the returned camera frame, without test hooks.
Frame aim(World& w,double lat,double lon) {
    w.gesture(15,4);
    w.gesture(9);
    constexpr float spin=.145f;
    w.gesture(11,spin);
    auto f=w.step(0,640,360);
    Vec3 target=Rotation::axis({1,0,0},-.4091).apply(
        Rotation::axis({0,1,0},rotation::angle(3,w.epoch())+spin).apply(geography::point(lat,lon)));
    const auto yaw=std::atan2(dot(target,vectorOf(f.right)),-dot(target,vectorOf(f.forward)));
    const auto pitch=-std::asin(std::clamp(dot(target,vectorOf(f.up)),-1.,1.));
    w.gesture(1,float(-yaw),0);
    for(int i=0;i<15;++i)w.step(.1,640,360);
    w.gesture(1,0,float(-pitch));
    for(int i=0;i<15;++i)f=w.step(.1,640,360);
    check(length(vectorOf(f.forward)+target)<1.e-5,"aim");
    return f;
}

void navigation() {
    World w;
    w.load(readAsset);
    const auto before=aim(w,36.4,-121.9130859375);
    w.gesture(3,1.5f);
    auto beach=w.step(0,640,360);
    check(beach.water && !beach.cityMesh && beach.geo[0]==1,"enter shoreline");
    w.gesture(3,.2f);
    check(w.step(0,640,360).water,"zoom in at beach");
    w.gesture(3,-1.f);
    auto after=w.step(0,640,360);
    check(!after.water && !after.cityMesh && w.anchor()==3,"leave beach by zoom");
    check(length(vectorOf(after.forward)-vectorOf(before.forward))<1.e-6,"restore orientation");
    check(std::abs(after.obj[3].info[2]-before.obj[3].info[2])<1.e-5,"restore globe spin");
    w.gesture(27,1);w.gesture(3,-1.f);
    check(w.step(0,640,360).water,"manual beach retains local controls");

    aim(w,23.,13.);
    w.gesture(3,1.5f);
    auto inland=w.step(0,640,360);
    check(!inland.water && inland.cityMesh && inland.cityMesh->key==-6,"inland terrain");
    check(geography::coast::nearShore(readAsset,19.018936,72.855043),"Mumbai overlaps mask");
    aim(w,19.018936,72.855043);
    w.gesture(3,1.5f);
    auto city=w.step(0,640,360);
    check(city.cityMesh && city.cityMesh->key==4,"town has priority");
    w.gesture(30,-1);
    w.gesture(3,-6.f);
    for(int i=0;i<75;++i)city=w.step(.1,640,360);
    check(!city.cityMesh && !city.water && w.anchor()==3,"walk to orbit by zoom");
}
}

int main() {
    masks();
    navigation();
    std::cout<<"Coast mask, regional DEM, beach landing, Earth pose and city ascent OK\n";
}
