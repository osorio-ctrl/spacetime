#include "catalog.hpp"
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>

using Clock = std::chrono::steady_clock;
std::vector<uint8_t> asset(const char* name) {
    std::ifstream in(std::string("app/src/main/assets/")+name, std::ios::binary);
    return {std::istreambuf_iterator<char>(in),{}};
}

int main() {
    auto start=Clock::now();
    Catalog catalog;
    catalog.load(asset);
    auto stop=Clock::now();
    std::cout << "Load, decompress and index " << catalog.stars.size() << " points in "
              << std::chrono::duration<double,std::milli>(stop-start).count() << " ms\n";
    assert(catalog.atlas.at(0).name=="Sgr A*");
    assert(catalog.atlas.at(12).name=="Proxima Cen");
    assert(catalog.atlas.at(13).name=="TRAPPIST-1");
    auto exo=catalog.exoplanets(0.);
    std::cout << "Exoplanets " << exo.size() << '\n';
    assert(exo.size()>=300);
    auto exoMoved=catalog.exoplanets(1.);
    assert(exo.size()==exoMoved.size());
    bool proxima=false;
    for (size_t i=0; i<exo.size(); ++i) {
        const auto& planet=exo[i];
        const auto& host=catalog.atlas.at(planet.hostIndex);
        assert(host.name==planet.host);
        if (planet.name=="Proxima Cen b") {
            constexpr double auPerPc=206264.80624709636;
            Vec3 a=planet.p-host.p, b=exoMoved[i].p-host.p;
            assert(std::abs(length(a)*auPerPc-.04848)<1e-8);
            assert(std::abs(dot(normalized(a),normalized(b))-std::cos(6.283185307/11.18465))<1e-7);
            proxima=true;
        }
        assert(length(planet.p)<20.01 && planet.radius>0 && planet.mass>0);
        assert(!planet.host.empty() && std::isfinite(length(planet.velocity)));
        assert(planet.origin==Provenance::Estimated);
    }

    assert(proxima);

    // Independent DE440s/jplephem evaluations, km, ecliptic Y up.
    struct Example { double day; Vec3 earth, moon; };
    Example examples[]={
        {-9497,{-25210928.558988858,-616.4162908541217,-144927919.58379394},
               {-317650.24168312334,36555.82307634146,241883.17568710784}},
        {0,{-26072138.448189445,-8892.861624818297,-144774673.82103124},
               {144325.72975203273,31752.976329346242,-329395.8299490834}},
        {1.125,{-28962243.22335178,-8835.52923093313,-144221847.30284846},
               {42144.1545036585,31000.71113397476,-356570.7025119491}},
        {9131,{-25004383.642636493,-16266.888472431154,-144961764.1329143},
               {-322114.45706041256,-34100.07850450521,-233327.62304327622}}
    };
    constexpr double au=149597870.7;
    double error=0;
    for (const Example& ex : examples) {
        auto solar=catalog.solar(ex.day);
        assert(solar.size()==14);
        for (const auto& p : solar) assert(p.mass>0 && p.radius>0 && length(p.p)<50);
        error=std::max(error,length(solar[3].p*au-ex.earth));
        error=std::max(error,length((solar[9].p-solar[3].p)*au-ex.moon));
    }
    std::cout << "Maximum DE440s position difference " << error << " km\n";
    assert(error < 1.e-5);
    auto a=catalog.solar(-.0001), b=catalog.solar(.0001), c=catalog.solar(0);
    for (size_t i=0;i<c.size();++i)
        assert(length((b[i].p-a[i].p)/.0002-c[i].velocity)<1e-8);
    // Independent JPL Horizons vectors on an off-knot date, 2025-01-01.
    Vec3 ceres{2.176976419651001,-.4635983995150979,1.976334607788391};
    double interpolation=length(catalog.solar(-365)[11].p-ceres)*au;
    std::cout << "Ceres interpolation difference " << interpolation << " km\n";
    assert(interpolation<1);

    assert(catalog.gaiaCount>40000 && catalog.gaia.size()==catalog.gaiaCount);
    for (size_t i=1; i<catalog.gaia.size(); ++i)
        assert(catalog.gaia[i-1].g<=catalog.gaia[i].g);
    assert(catalog.stars.size()>120000 && catalog.ids.size()==catalog.stars.size());
    for (size_t i=0;i<catalog.stars.size();i+=1031) {
        const auto& star=catalog.stars[i];
        bool cosmic=i>=catalog.gaiaCount;
        assert((star.size>=.9)==cosmic && star.lum>0 && star.size>0);
        Vec3 target{star.x,star.y,star.z};
        Vec3 eye = cosmic?Vec3{9.e6, 4.e6, 1.e6}:Vec3{3,4,1};
        int picked=catalog.pickStar(eye,target-eye,1e-6,cosmic);
        assert(picked==int(i));
    }
    bool rejected=false;
    try {
        auto data=asset("catalog.bin");
        data.resize(data.size()-500);
        catalog.load([&](auto){return data;});
    } catch (const std::runtime_error&) { rejected=true; }
    assert(rejected);
    rejected=false;
    try { catalog.load([](auto){return std::vector<uint8_t>{1,2};}); }
    catch (const std::runtime_error&) { rejected=true; }
    assert(rejected);
    std::cout << "Catalog tests passed\n";
}
