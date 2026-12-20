#pragma once
#include "math3.hpp"
#include <algorithm>
#include <cmath>

namespace radiation {
// Irradiance / solar constant. Reference distances are in local scene units.
// A one-zone fast-rotator equilibrium balances absorbed flux over a disk
// against emission over the entire sphere, with unit infrared emissivity.
inline double flux(double luminosity, Vec3 toSource) {
    return luminosity/std::max(dot(toSource,toSource),1e-40);
}
inline double equilibrium(double flux, double albedo) {
    constexpr double sigma=5.670374419e-8;
    return std::sqrt(std::sqrt(1361.*std::max(flux,0.)*(1.-std::clamp(albedo,0.,1.))/(4.*sigma)));
}
// Geometric albedo times solid-angle dilution and Lambert phase function.
// This is an approximation for unresolved, diffusely reflecting neighbors.
inline double reflected(double flux,double albedo,Vec3 light,Vec3 viewer,double radius){
    double rr=dot(viewer,viewer);
    if(rr<=radius*radius||radius<=0)return 0;
    double phase=std::acos(std::clamp(dot(normalized(light),normalized(viewer)),-1.,1.));
    constexpr double pi=3.141592653589793;
    return flux*albedo*radius*radius/rr*
           std::max(0.,(std::sin(phase)+(pi-phase)*std::cos(phase))/pi);
}
inline double geometricAlbedo(int type){
    switch(type){
    case 3:return .67;
    case 4:return .43;
    case 6:case 7:case 8:case 9:return .5;
    case 10:return .12;
    default:return .16;
    }
}
}
