#include "aggregate.hpp"
#include <cstdlib>
#include <iostream>

namespace {
struct Totals {
    double mass=0, volume=0;
    Vec3 position{}, momentum{}, angular{};
    explicit Totals(const Aggregate& a) {
        for (const auto& b:a.bodies) {
            mass+=b.mass;
            position+=b.p*b.mass;
            momentum+=b.v*b.mass;
            angular+=cross(b.p,b.v)*b.mass+b.spin;
            volume+=b.radius*b.radius*b.radius;
        }
    }
};
void check(bool ok,const char* name) {
    if (!ok) { std::cerr<<"FAIL "<<name<<'\n'; std::exit(EXIT_FAILURE); }
}
}

int main() {
    for (int hz:{30,60,90,120}) {
        Aggregate a;
        a.reset();
        const Totals initial(a);
        check(a.bodies.size()==28 && length(initial.position)<1e-12, "swarms");
        double cloud=0, finalMerge=0, maxL=0;
        for(const auto& b:a.bodies) {
            cloud=std::max(cloud,length(b.p));
            check(b.radius>=.27 && b.radius<=.36 && a.irregularity(b)==1, "initial rocks");
        }
        check(cloud>4 && cloud<6, "cloud scale");
        for(int i=1;i<23*hz;++i) {
            const double shape=a.irregularity(a.bodies[0]);
            a.advance(1./hz);
            const auto& b=a.bodies.front();
            const Totals now(a);
            maxL=std::max(maxL,length(now.angular-initial.angular));
            check(b.id==0 && b.type==2 && a.irregularity(b)>=0 &&
                  a.irregularity(b)<=1, "persistent primary");
            check(std::abs(now.mass-initial.mass)<1e-12 &&
                  std::abs(now.volume-initial.volume)<1e-12 &&
                  length(now.position)<1e-10 && length(now.momentum)<1e-10 &&
                  maxL<1e-10, "accretion invariants");
            if (i==6*hz) check(a.bodies.size()==4, "four cores");
            if (a.bodies.size()==1) {
                if (finalMerge==0) finalMerge=a.time;
                else check(a.irregularity(b)<shape, "post-merger rounding");
            }
            if (i==18*hz) check(a.bodies.size()==1 && b.radius>.95 &&
                              a.irregularity(b)<.01, "round final object");
        }
        std::cout<<"aggregate dt=1/"<<hz<<" cloud="<<cloud<<" final t="<<finalMerge
                 <<" radius="<<a.bodies[0].radius<<" max |dL|="<<maxL<<'\n';
        a.advance(1./hz);
        check(a.time<1e-9 && a.bodies.size()==28, "cycle");
    }
}
