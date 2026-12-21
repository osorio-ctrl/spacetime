#pragma once
#include "catalog.hpp"
#include <cmath>
#include <cstdint>

// Synthetic cold gas along four logarithmic arms of the Galactic disk.
// Each address determines both the physical envelope and the appearance.
inline BodyData cloudAt(uint32_t index) {
    uint32_t state=index;
    auto draw=[&](){
        state=state*747796405u+2891336453u;
        uint32_t x=((state>>((state>>28)+4))^state)*277803737u;
        return double((x>>22)^x)/4294967296.;
    };
    constexpr Vec3 axis{-.05465714,-.09771613,.99371231},pole{-.86766615,.49714719,.0003516};
    double r=3000.+10000.*draw();
    double theta=(index%4)*1.570796327+4.18*std::log(r/8000.)+.14*(draw()-.5);
    BodyData cloud{};
    cloud.p=axis*(8277.+r*std::cos(theta))+cross(pole,axis)*(r*std::sin(theta))+pole*(160.*(draw()-.5));
    cloud.type=42;
    cloud.radius=2.*std::pow(33.,draw());
    cloud.origin=Provenance::Procedural;
    return cloud;
}
