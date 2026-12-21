#pragma once
#include "catalog.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string_view>

namespace city {
struct Airfield {
    // One row per physical runway. Coordinates and true heading in degrees.
    double lat=0, lon=0, heading=0, length=0, width=0;
    double elevation=std::numeric_limits<double>::quiet_NaN(); // airport MSL, metres
    std::string name, code, runway, country, iata, surface;
    bool lighted=false;

    Vec3 direction() const {
        constexpr double rad=std::numbers::pi/180.;
        const double phi=lat*rad, lambda=lon*rad, c=std::cos(phi);
        return {c*std::cos(lambda),std::sin(phi),-c*std::sin(lambda)};
    }
};

struct Airfields {
    std::vector<Airfield> sites;

    void load(const Catalog::Reader& read) {
        const auto data=read("airfields.tsv");
        if(data.empty()){sites.clear(); return;}
        std::string_view rest(reinterpret_cast<const char*>(data.data()),data.size());
        std::vector<Airfield> next;
        next.reserve(std::count(rest.begin(),rest.end(),'\n')+1);
        while(!rest.empty()){
            const auto end=rest.find('\n');
            auto line=rest.substr(0,end);
            rest.remove_prefix(end==rest.npos ? rest.size() : end+1);
            if(!line.empty() && line.back()=='\r')line.remove_suffix(1);
            // Fail on a malformed row rather than shifting the Android menu indices.
            std::array<std::string_view,13> f;
            for(size_t i=0;i+1<f.size();++i){
                const auto tab=line.find('\t');
                if(tab==line.npos)throw std::runtime_error("Missing runway column");
                f[i]=line.substr(0,tab);
                line.remove_prefix(tab+1);
            }
            f.back()=line;
            Airfield a;
            a.name=f[0]; a.code=f[1]; a.lat=decimal(f[2]); a.lon=decimal(f[3]);
            a.heading=decimal(f[4]); a.length=decimal(f[5]); a.width=decimal(f[6]);
            a.runway=f[7]; a.country=f[8]; a.iata=f[9]; a.surface=f[10];
            a.lighted=f[11]=="1";
            if(!f[12].empty())a.elevation=decimal(f[12]);
            if(a.name.empty() || a.code.empty() || a.runway.empty() || a.country.empty()
               || std::abs(a.lat)>90 || std::abs(a.lon)>180 || a.heading<0 || a.heading>=360
               || a.length<=0 || a.width<=0 || a.width>a.length || (f[11]!="0" && f[11]!="1"))
                throw std::runtime_error("Invalid runway record");
            next.push_back(std::move(a));
        }
        sites.swap(next);
    }

    // Zero-based row. Chord distance is monotonic in great-circle separation,
    // including near the poles and across the international date line.
    int nearest(double lat,double lon) const {
        if(!std::isfinite(lat)||!std::isfinite(lon)||std::abs(lat)>90)return -1;
        Airfield target;
        target.lat=lat;
        target.lon=std::remainder(lon,360.);
        const Vec3 query=target.direction();
        double best=std::numeric_limits<double>::infinity();
        int index=-1;
        for(size_t i=0;i<sites.size();++i){
            const auto delta=sites[i].direction()-query;
            const double d2=dot(delta,delta);
            if(d2<best){best=d2;index=int(i);}
        }
        return index;
    }

private:
    // Input is fixed-point ASCII. This also works under locales with a decimal comma.
    static double decimal(std::string_view s) {
        const bool neg=!s.empty() && s.front()=='-';
        if(neg)s.remove_prefix(1);
        if(s.empty() || s.size()>16 || s.front()=='.' || s.back()=='.')
            throw std::runtime_error("Invalid runway number");
        double value=0, scale=1;
        bool fraction=false;
        for(char c:s){
            if(c=='.' && !fraction){fraction=true;continue;}
            if(c<'0' || c>'9')throw std::runtime_error("Invalid runway number");
            value=value*10+(c-'0');
            if(fraction)scale*=10;
        }
        return (neg?-value:value)/scale;
    }
};
} // namespace city
