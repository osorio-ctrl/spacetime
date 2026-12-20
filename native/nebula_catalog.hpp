#pragma once
#include "catalog.hpp"
#include <array>
#include <cmath>
#include <numbers>

// Approximate envelopes, not measured sharp boundaries. See docs/objetos-nebulosos.md.
inline const std::array<BodyData,5> nebulaCatalog = [] {
    auto object = [](const char* name, int type, double ra, double dec,
                     double pc, double radius, double mass=0.) {
        constexpr double rad=std::numbers::pi/180.;
        constexpr double tilt=23.439291111*rad;
        const double x=pc*std::cos(dec*rad)*std::cos(ra*rad);
        const double y=pc*std::cos(dec*rad)*std::sin(ra*rad);
        const double z=pc*std::sin(dec*rad);
        // Same ecliptic, Y-up basis as tools/catalog.py.
        BodyData body{};
        body.p={x,z*std::cos(tilt)-y*std::sin(tilt),-y*std::cos(tilt)-z*std::sin(tilt)};
        body.type=type;
        body.name=name;
        body.radius=radius;
        body.mass=mass;
        body.origin=Provenance::Estimated;
        return body;
    };
    return std::array<BodyData,5>{
        object("MyCn 18", 30, 204.89454167, -67.38083056, 2500., .11),
        object("NGC 3132",31, 151.75738650, -40.43642730, 754., .20),
        object("3C 273", 32, 187.27791540, 2.052388333, 677300683., .8, 2.6e8*1.98847e30),
        object("Pa 30", 33, 13.29666667, 67.50066667, 2300., 1.1),
        object("NGC 7293",34, 337.410586, -20.837122, 200., .6)
    };
}();
