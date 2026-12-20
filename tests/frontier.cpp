#include "frontier.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace {
void check(bool result,const char* msg) {
    if (!result) { std::fprintf(stderr,"FAIL %s\n",msg); std::exit(EXIT_FAILURE); }
}
struct Stats {
    int count=0, moons=0, types[15]{}, multiplicity[4]{};
    size_t maxBodies=0;
    double hillMin=1.e9, RocheMin=1.e9, hillMoon=0, minKelvin=1.e9,maxKelvin=0;
    double baryError=0, speedError=0;
};

void sample(const Frontier& frontier,Stats& stats,double days) {
    const auto b=frontier.system(days);
    const int n=int(b.size()), stars=frontier.firstPlanet();
    check(stars>=1 && stars<=3 && n>stars && n<=32, "body capacity");
    check(length(frontier.origin())>=30 && length(frontier.origin())<=450, "origin");
    check(b[stars].type==12 && b[stars].hostIndex==0, "first candidate");
    stats.maxBodies=std::max(stats.maxBodies,b.size());
    std::array<int,32> parent{};
    Vec3 center{},velocity{};
    double mass=0;
    int moons=0;
    for(int i=0;i<n;++i) {
        const auto& body=b[i];
        check(body.origin==Provenance::Procedural && body.mass>0 &&
              body.radius>0 && body.kelvin>0 && std::isfinite(length(body.p)+length(body.velocity)),
              "finite procedural state");
        check(body.type>=1 && body.type<=14 && (body.type==1)==(i<stars), "star order");
        ++stats.types[body.type];
        mass+=body.mass;
        center+=(body.p-frontier.origin())*body.mass;
        velocity+=body.velocity*body.mass;
        const int host=int(body.hostIndex);
        check(host>=0 && host<stars, "valid illuminator");
        if (i<stars) {
            check(body.kelvin>2000 && body.kelvin<8500, "stellar color");
            continue;
        }
        int p=0;
        while(p<i && b[p].name!=body.host) ++p;
        check(p<i && (body.type==13 ? p>=stars && b[p].hostIndex==body.hostIndex : p==host),
              "hierarchy");
        parent[i]=p;
        const double r=length(body.p-b[p].p);
        check(r>body.radius+b[p].radius, "no body intersection");
        if(body.type==12) {
            stats.minKelvin=std::min(stats.minKelvin,body.kelvin);
            stats.maxKelvin=std::max(stats.maxKelvin,body.kelvin);
            check(body.kelvin>275 && body.kelvin<300, "temperate equilibrium");
        }
        if (body.type==13) {
            ++moons;
            const double roche=2.44*body.radius*std::cbrt(b[p].mass/body.mass);
            const double hill=length(b[p].p-b[host].p)*std::cbrt(b[p].mass/(3*b[host].mass));
            stats.RocheMin=std::min(stats.RocheMin,r/roche);
            stats.hillMoon=std::max(stats.hillMoon,r/hill);
            check(r>roche && r<.30*hill,"lunar bounds");
        }
        for(int j=stars;j<i;++j) {
            if (parent[j]!=p) continue;
            const double rj=length(b[j].p-b[p].p);
            const double hill=.5*(r+rj)*std::cbrt((body.mass+b[j].mass)/(3*b[p].mass));
            const double margin=std::abs(r-rj)/hill;
            stats.hillMin=std::min(stats.hillMin,margin);
            check(margin>9, "mutual Hill spacing");
        }
    }
    check(moons>=1, "moon required");
    stats.moons+=moons;
    stats.baryError=std::max(stats.baryError,length(center)/mass);
    stats.speedError=std::max(stats.speedError,length(velocity)/mass);
    check(length(center)/mass<1.e-12 && length(velocity)/mass<1.e-20,"barycentric state");
}

void deterministic(Frontier& f,int64_t seed) {
    f.select(seed);
    const auto saved=f.system(-1901.125);
    const auto loc=f.origin();
    f.select(~seed);
    check(length(loc-f.origin())>.001, "different address");
    f.select(seed);
    const auto again=f.system(-1901.125);
    check(again.size()==saved.size() && length(f.origin()-loc)==0, "repeat count");
    for(size_t i=0;i<saved.size();++i) {
        check(length(again[i].p-saved[i].p)==0 && length(again[i].velocity-saved[i].velocity)==0 &&
              again[i].mass==saved[i].mass && again[i].kelvin==saved[i].kelvin,
              "repeat state");
    }
}

void velocities(const Frontier& f) {
    constexpr double h=.002;
    const auto before=f.system(-h), now=f.system(0), after=f.system(h);
    for(size_t i=0;i<now.size();++i) {
        const Vec3 finite=(after[i].p-before[i].p)/(2*h);
        check(length(finite-now[i].velocity)<1.e-10+length(now[i].velocity)*.0005,
              "finite difference velocity");
    }
}
}

int main() {
    Frontier f;
    Stats s;
    for(int64_t seed:{INT64_MIN,INT64_MAX,int64_t(-1),int64_t(0),int64_t(1)}) {
        deterministic(f,seed);
        sample(f,s,1.e10);
    }
    for(int64_t seed=-2048;seed<2048;++seed) {
        f.select(seed);
        ++s.multiplicity[f.firstPlanet()];
        ++s.count;
        for(double days:{-365250.,0.,78432.5}) sample(f,s,days);
        if (seed%16==0) velocities(f);
    }
    for (int type : {1,6,7,8,9,12,13,14}) check(s.types[type]>0,"material coverage");
    for (int i=1; i<=3; ++i) check(s.multiplicity[i]>0,"multiplicity coverage");
    std::printf("%d seeds, star counts %d/%d/%d, max bodies %zu, temperate %.2f..%.2f K\n",
                s.count,s.multiplicity[1],s.multiplicity[2],s.multiplicity[3],s.maxBodies,
                s.minKelvin,s.maxKelvin);
    std::printf("min mutual Hill %.6f, moon min Roche %.6f max Hill %.6f, barycentric errors %.3g pc %.3g pc/d\n",
                s.hillMin,s.RocheMin,s.hillMoon,s.baryError,s.speedError);
}
