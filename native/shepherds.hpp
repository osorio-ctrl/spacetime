#pragma once
#include "catalog.hpp"
#include <cmath>
#include <vector>

// Independent circular approximations in the same plane as shaders/rings.glsl.
// JPL mean elements and Horizons phase projections at JD 2461041.5 TDB.
// Physical quantities, error limits and the Cordelia assumption: docs/pastoras.md.
inline std::vector<BodyData> shepherds(const BodyData& planet,double days) {
    constexpr double auKm=149597870.7, tau=6.2831853071795864769;
    constexpr double gKm=6.67430e-20; // km^3 kg^-1 s^-2
    constexpr double cordeliaMass=(2*tau/3)*13000.*13000.*13000.*1000.;
    struct Orbit {
        int parent,type;
        const char* name;
        double axisKm, periodDays, phase, radiusKm, massKg;
    };
    constexpr Orbit orbits[]={
        {6,15,"Metis",   128000,.294778904342313, .8634622157073293,21.5,.00250/gKm},
        {7,16,"Pan",     133600,.575050724820401,-.2589099030593024,14.0,.00028/gKm},
        {7,17,"Prometeo",139400,.612985357818695,-1.682920951091319,43.1,.01071/gKm},
        {8,18,"Cordelia", 49755,.335036132671963, 2.226889064245290,13.0,cordeliaMass},
        {9,19,"Galatea",  62000,.428744253890675,-.770710505282716,79.0,.18990/gKm}
    };
    Vec3 pole;
    switch (planet.type) {
        case 6: pole={-.01460214,.99925182,.03581310}; break;
        case 7: pole={.08547883,.88251972,-.46244168}; break;
        case 8: pole={.21199958,-.13436320,-.96798900}; break;
        case 9: pole={.35588326,.88273130,.30681030}; break;
        default: return {};
    }
    pole=normalized(pole);
    const Vec3 e=normalized(cross(pole,Vec3{0,0,1})), b=cross(pole,e);
    std::vector<BodyData> result;
    result.reserve(planet.type==7?2:1);
    for (const auto& orbit:orbits) {
        if (orbit.parent!=planet.type) continue;
        const double speed=tau/orbit.periodDays;
        const double angle=orbit.phase+speed*std::remainder(days,orbit.periodDays);
        const double x=std::cos(angle), y=std::sin(angle), a=orbit.axisKm/auKm;
        BodyData moon{};
        moon.type=orbit.type;
        moon.name=orbit.name;
        moon.host=planet.name;
        moon.hostIndex=static_cast<uint32_t>(planet.type-1);
        moon.radius=orbit.radiusKm/auKm;
        moon.mass=orbit.massKg;
        moon.p=planet.p+a*(x*e+y*b);
        moon.velocity=planet.velocity+(a*speed)*(x*b-y*e);
        moon.origin=Provenance::Estimated;
        result.push_back(moon);
    }
    return result;
}
