#pragma once
#include "city_catalog.hpp"
namespace city {
struct View {
    std::unique_ptr<Mesh> mesh;
    Place location;
    Vec3 focus{},offset{};
    double distance=0,desired=0,bearing=0,tilt=0,roll=0,turn=0,pitch=0,bank=0,time=0,solarPhase=0,speed=1;
    bool orbit=true,paused=false;
};
}
