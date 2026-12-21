#include "catalog.hpp"
#include "rotation.hpp"
#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
constexpr double tau=2.*std::numbers::pi;
constexpr int earth=3,moon=9;

// Unit normal at the equator and zero longitude, in the DE440s Y-up frame.
Vec3 meridian(int key,double day){
    Vec3 n=normalized(rotation::pole(key));
    Vec3 reference=normalized(cross(n,{0.,0.,1.}));
    double a=rotation::angle(key,day);
    return reference*std::cos(a)+cross(n,reference)*std::sin(a);
}

void periods(){
    // Signed mean sidereal periods, rounded to the accuracy needed to
    // distinguish the catalogue rows. Halley's value is a precession proxy.
    constexpr double days[]{
        25.38,58.646,-243.018,.99727,1.02596,.41354,.44401,-.71833,.66526,
        27.32166,-6.38722,.37809,.22259,-3.7,.29478,.57504,.61299,-.33503,.42875
    };
    for(int key=0;key<int(std::size(days));++key){
        double period=rotation::period(key);
        assert(std::abs(period/days[key]-1.)<5.e-5);
        Vec3 north=rotation::pole(key);
        assert(std::abs(length(north)-1.)<1.e-6);
        for(double t:{-9497.,-1.5,0.,757.25,9100.}){
            Vec3 start=meridian(key,t);
            assert(std::abs(dot(start,north))<1.e-9);
            // Advance in positive time even for retrograde bodies. Comparing
            // vectors avoids false failures at the +/- pi angle discontinuity.
            Vec3 quarter=meridian(key,t+.25*std::abs(period));
            double sense=dot(cross(start,quarter),north);
            assert(std::abs(sense-std::copysign(1.,days[key]))<1.e-6);
            assert(length(start-meridian(key,t+std::abs(period)))<1.e-9);
        }
    }
    assert(std::abs(rotation::solarDay(1)-175.94)<.01); // Mercury, 3:2 resonance
    assert(std::abs(rotation::solarDay(2)+116.75)<.01);
    assert(std::abs(rotation::solarDay(earth)-1.)<1.e-6);
    assert(std::abs(rotation::solarDay(4)-1.02749)<.0001);
    assert(std::abs(rotation::solarDay(moon)-29.53059)<.0001);
    std::cout<<"19 signed sidereal periods and 5 mean solar days OK\n";
}

struct LunarView {
    double longitude, latitude; // degrees, east positive
    double bright;              // fraction of lunar disk illuminated from Earth
    double farCos;              // solar incidence cosine at 180 E, 0 N
};

LunarView observe(const Catalog& catalog,double day){
    auto bodies=catalog.solar(day);
    Vec3 earthward=normalized(bodies[earth].p-bodies[moon].p);
    Vec3 sunlight=normalized(bodies[0].p-bodies[moon].p);
    Vec3 north=normalized(rotation::pole(moon));
    Vec3 near=meridian(moon,day);
    double east=dot(earthward,cross(north,near));
    double lon=std::atan2(east,dot(earthward,near));
    double lat=std::asin(dot(earthward,north));
    return {lon*360./tau,lat*360./tau,.5*(1.+dot(earthward,sunlight)),dot(-near,sunlight)};
}

void lunation(const Catalog& catalog){
    // Approximate epochs of full, last quarter, new, first quarter and full
    // again in Jan-Feb 2026, days since 2026-01-01 TDB. Geometric phases
    // allow for out-of-plane orbits, without light-time or eclipse corrections.
    auto full=observe(catalog,2.42), last=observe(catalog,9.66);
    auto dark=observe(catalog,17.83), first=observe(catalog,25.20);
    auto next=observe(catalog,31.92);
    assert(full.bright>.995 && full.farCos<-.99);
    assert(last.bright>.49 && last.bright<.51);
    assert(dark.bright<.005 && dark.farCos>.99);
    assert(first.bright>.49 && first.bright<.51);
    assert(next.bright>.995 && next.farCos<-.99);

    // A Moon forced to look at Earth every frame would lose both librations.
    // A static lunar texture would instead sweep through all longitudes.
    double minLon=180,maxLon=-180,minLat=90,maxLat=-90;
    int dawns=0,dusks=0;
    auto previous=observe(catalog,0.);
    for(int hour=0;hour<=32*24;++hour){
        auto v=observe(catalog,hour/24.);
        minLon=std::min(minLon,v.longitude);
        maxLon=std::max(maxLon,v.longitude);
        minLat=std::min(minLat,v.latitude);
        maxLat=std::max(maxLat,v.latitude);
        assert(std::abs(v.longitude-previous.longitude)<.2);
        if(hour>3*24 && hour<17*24)assert(v.bright<previous.bright);
        if(hour>19*24 && hour<31*24)assert(v.bright>previous.bright);
        dawns+=v.farCos>0 && previous.farCos<=0;
        dusks+=v.farCos<=0 && previous.farCos>0;
        previous=v;
    }
    assert(dawns==1 && dusks==1);
    assert(minLon < -5 && minLon > -6 && maxLon > 6.5 && maxLon < 7.5);
    assert(minLat < -6 && minLat > -7 && maxLat > 6 && maxLat < 7);
    std::cout<<"Sub-Earth longitude "<<minLon<<" to "<<maxLon
             <<" deg, latitude "<<minLat<<" to "<<maxLat<<" deg\n"
             <<"Illuminated disk at full and new "<<full.bright<<" / "<<dark.bright
             <<", far-side solar cosine "<<full.farCos<<" / "<<dark.farCos<<"\n";

    // Catch accumulated drift across the entire packaged DE440s interval.
    for(int day=-9497;day<=9131;++day){
        auto v=observe(catalog,day);
        assert(std::abs(v.longitude)<9 && std::abs(v.latitude)<7.);
    }
}
} // namespace

int main(){
    periods();
    Catalog catalog;
    catalog.load([](const char* name){
        std::ifstream in(std::string("app/src/main/assets/")+name,std::ios::binary);
        if(!in)throw std::runtime_error(name);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(in),{});
    });
    lunation(catalog);
    std::cout<<"DE440s lunar phases, far-side day and libration OK\n";
}
