// g++ -std=c++20 -O2 -Inative tests/airfields.cpp -o build/airfields
#include "airfields.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>

namespace {
void check(bool ok, const char* message) {
    if(!ok) throw std::runtime_error(message);
}
Catalog::Reader fixture(std::string rows) {
    return [rows](const char*){
        return std::vector<uint8_t>(rows.begin(),rows.end());
    };
}
}

int main(int argc,char** argv) {
    const std::string root=argc>1 ? argv[1] : "app/src/main/assets";
    city::Airfields fields;
    check(fields.nearest(0,0)==-1,"empty catalog");
    fields.load([&](const char* name){
        std::ifstream stream(root+"/"+name,std::ios::binary);
        check(bool(stream),"open runway catalog");
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(stream),{});
    });
    std::set<std::string> airports,countries;
    size_t madrid=0, missing=0;
    for(const auto& a:fields.sites){
        airports.insert(a.code);
        countries.insert(a.country);
        if(a.code=="LEMD")++madrid;
        if(std::isnan(a.elevation))++missing;
        check(std::abs(length(a.direction())-1)<1.e-12,"unit direction");
        check(a.length>=45 && a.length<=6000 && a.width>=2 && a.width<=200,"physical dimensions");
        check(a.heading>=0 && a.heading<360,"true bearing");
    }
    check(fields.sites.size()==16355 && airports.size()==12793 && countries.size()==233,"coverage");
    check(madrid==4 && missing==68,"parallel runways or absent elevation");
    auto at=[&](double lat,double lon)->const city::Airfield& {
        return fields.sites.at(fields.nearest(lat,lon));
    };
    const auto& heathrow=at(51.47759,-.46133);
    check(heathrow.code=="EGLL" && heathrow.iata=="LHR" && heathrow.runway=="09L/27R","Heathrow north");
    check(std::abs(heathrow.heading-89.688)<.001 && std::abs(heathrow.length-3901.14)<.01
          && std::abs(heathrow.width-49.99)<.01 && heathrow.lighted,"Heathrow geometry");
    check(at(33.1452008,-90.5152513).code=="K1M2","duplicate endpoint pair");
    check(at(51.46487,-.46043).runway=="09R/27L","Heathrow south");
    const auto& lukla=at(27.68685,86.72947);
    check(lukla.code=="VNLK" && std::abs(lukla.elevation-2859.)<.1 && !lukla.lighted,"Lukla elevation");
    check(at(-54.8433,-68.2957).code=="SAWH","Ushuaia signed coordinates");
    check(at(40.51220,-3.57474).name.find("Suárez")!=std::string::npos,"UTF-8");
    check(fields.nearest(91,10)==-1 && fields.nearest(0,NAN)==-1,"invalid input");

    // Synthetic rows for geometry, line-ending and decoding edge cases only.
    fields.load(fixture("West\tW\t0\t-179.99\t0\t1234\t34\t01/19\tXX\t\t\t0\t\r\n"
                        "East\tE\t0\t170\t12.3\t1234\t34\t01/19\tXX\t\t\t1\t-12.0"));
    check(fields.sites.size()==2 && std::isnan(fields.sites[0].elevation),"reload and blank field");
    check(fields.nearest(0,179.98)==0 && fields.nearest(0,540.01)==0,"antimeridian");
    check(fields.nearest(89.99,170)==1 && fields.sites[1].elevation==-12.,"near pole");
    for(const auto* bad:{"truncated\n","Bad\tX\t0\t0\t360\t1200\t23\t01/19\tXX\t\t\t0\t",
                         "Bad\tX\t0\t0\t90\tNaN\t23\t01/19\tXX\t\t\t1\t7"}){
        bool rejected=false;
        try{fields.load(fixture(bad));}catch(const std::runtime_error&){rejected=true;}
        check(rejected && fields.sites.size()==2,"transactional rejection");
    }
    std::cout<<"airfields: 16355 runways, 12793 airports, 233 country/territory codes OK\n";
}
