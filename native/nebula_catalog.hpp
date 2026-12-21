#pragma once
#include "catalog.hpp"
#include <array>
#include <cmath>
#include <numbers>

// Approximate envelopes, not measured sharp boundaries. See docs/objetos-nebulosos.md and docs/nubes-gigantes.md.
inline const std::array<BodyData,13> nebulaCatalog = [] {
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
    return std::array<BodyData,13>{
        object("MyCn 18", 30, 204.89454167, -67.38083056, 2500., .11),
        object("NGC 3132",31, 151.75738650, -40.43642730, 754., .20),
        object("3C 273", 32, 187.27791540, 2.052388333, 677300683., .8, 2.6e8*1.98847e30),
        object("Pa 30", 33, 13.29666667, 67.50066667, 2300., 1.1),
        object("NGC 7293",34, 337.410586, -20.837122, 200., .6),
        object("Pilares de la Creación",35, 274.70070833, -13.80723056, 2000., 1.2),
        object("M42", 36, 83.8221, -5.3911, 414., 3.7),
        object("Barnard 86", 37, 270.74220833, -27.86809167, 1840., 1.35),
        object("Carina", 38, 161.2855308, -59.8667081, 2300., 15.),
        object("Laguna", 39, 270.9219388, -24.38016663, 1300., 8.5),
        object("Roseta", 40, 97.98149146, 4.942944483, 1500., 20.),
        object("Tarántula", 41, 84.67648916, -69.10090003, 49600., 52.),
        object("MSH 15-52",43,228.48133333,-59.13577778,4900.,14.3)
    };
}();
