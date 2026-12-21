#pragma once
#include "city_catalog.hpp"
#include "airfields.hpp"
#include "weather_damage.hpp"
#include "civic.hpp"
#include "walking.hpp"
#include "paper.hpp"
#include <unordered_map>
namespace city {
struct Community {
    Civic residents;
    Damage weather;
    double lastVisit=0.,trafficClock=0,solarPhase=0;
    explicit Community(uint32_t key):residents(key*2654435761u){}
};
struct View {
    std::unique_ptr<Mesh> mesh;
    Place location;
    Walls walls;
    paper::Street party;
    Cardstock paperMotion;
    std::array<unsigned,8> visit{};
    unsigned nextShop=0;
    bool walking=false,atInterior=false;
    Vec3 focus{},offset{};
    double distance=0,desired=0,bearing=0,tilt=0,roll=0,turn=0,pitch=0,bank=0,time=0,solarPhase=0,speed=1;
    bool orbit=true,paused=false,landing=false;
    double altitude=0,requested=0,lateral=0,zoomRate=2.1;
    Vec3 sun=normalized({-.53,.73,.43});
    Community* community=nullptr;
};
}
