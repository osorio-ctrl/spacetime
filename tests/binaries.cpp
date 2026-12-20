#include "binaries.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
void check(bool value,const char* what) {
    if(!value) throw std::runtime_error(what);
}
struct Totals {
    double mass=0;
    Vec3 center{}, momentum{}, angular{};
};
Totals totals(const Binaries& world) {
    Totals s;
    for(const auto& b:world.bodies) {
        s.mass+=b.mass;
        s.center+=b.mass*b.p;
        s.momentum+=b.mass*b.v;
        s.angular+=b.mass*cross(b.p,b.v);
    }
    return s;
}
double orbitalEnergy(const Binaries& w,double gravity) {
    double e=0;
    for(const auto& b:w.bodies) {
        e+=.5*b.mass*dot(b.v,b.v);
        for(const auto& other:w.bodies)
            if(b.id<other.id) e-=gravity*b.mass*other.mass/length(b.p-other.p);
    }
    return e;
}
void verifyMode(int mode) {
    Binaries w;
    w.reset(mode);
    const std::array<int,5> counts{4,2,2,5,2};
    check(int(w.bodies.size())==counts[mode-14],"body count");
    check(w.eventTime==-1 && w.time==0 && w.energy==0,"initial clock");
    const auto initial=totals(w);
    check(length(initial.center)<1.e-12 && length(initial.momentum)<1.e-12,"barycenter");
    check(initial.angular.y>0,"orientation");
    const double donor=w.bodies[1].mass;
    double previous=length(w.bodies[1].p-w.bodies[0].p);
    const double tau=2*std::numbers::pi;
    const double g=mode==16 ? tau*tau*std::pow(3.9,3)/(64*2.22)
                            : tau*tau*std::pow(4.28,3)/(17*17*4.75);
    const double e0=orbitalEnergy(w,g);
    double maxError=0, maxRadius=0;
    for (int step=0;step<2999;step++) {
        w.advance(.01);
        auto s=totals(w);
        for (size_t i=0;i<w.bodies.size();++i) {
            auto& b=w.bodies[i];
            check(b.id==int(i) && b.mass>0 && b.radius>0,"body identity");
            check(std::isfinite(length(b.p)) && std::isfinite(length(b.v)),"finite coordinates");
            check(b.type==0 ? w.temperature(i)==0 : w.temperature(i)>0,"temperature");
            maxRadius=std::max(maxRadius,length(b.p));
            if (b.type==2) check(length(b.p)>6. && length(b.p)<14.,"circumbinary orbit");
            for(const auto& other:w.bodies) if (b.id!=other.id)
                check(length(b.p-other.p)>b.radius+other.radius,"stars outside each other");
        }
        if (mode==15 && w.eventTime<0) {
            double r=length(w.bodies[1].p-w.bodies[0].p);
            check(r<previous,"monotonic Peters separation");
            double x=2.6*r;
            double k=12.8*36*20/(56*56);
            check(std::abs(std::pow(x,4)+4*k*120*w.time-14641)<1.e-9,"Peters invariant");
            previous=r;
        }
        if(w.eventTime<0) {
            check(std::abs(s.mass-initial.mass)<1.e-10,"mass conservation");
            check(length(s.momentum)<1.e-9,"linear momentum");
            check(length(s.center)<1.e-9,"center drift");
            if(mode!=15) check(length(s.angular-initial.angular)<1.e-9,"angular momentum");
        }
        if(mode==16||mode==17) {
            maxError=std::max(maxError,std::abs(orbitalEnergy(w,g)/e0-1));
            check(maxError<2.e-5,"Verlet energy drift");
        }
        if(mode==16 && step==799)
            check(length(w.bodies[1].p-w.bodies[0].p-Vec3{3.9,0,0})<.001,"binary period");
    }
    if(mode==15 || mode==18) {
        check(w.eventTime>5 && w.eventTime<15 && w.energy>0,"event detected");
        check(totals(w).mass<initial.mass,"energy or matter escapes");
    } else check(w.eventTime<0 && w.energy==0,"unexpected event");
    if(mode==14 || mode==18) check(w.bodies[1].mass<donor,"donor mass loss");
    if(mode==15) {
        check(w.bodies.size()==1 && w.bodies[0].id==0,"merger remnant");
        check(std::abs((initial.mass-w.bodies[0].mass)-2.2*w.energy)<1.e-11,"mass deficit");
    }
    if(mode==17) check(w.temperature(0)<w.temperature(1) &&
                      w.temperature(1)<w.temperature(2),"stellar colors");
    std::cout<<"mode "<<mode<<" event_s="<<w.eventTime<<" energy="<<w.energy
        <<" max_r="<<maxRadius;
    if (mode==16 || mode==17) std::cout<<" max_rel_dE="<<maxError;
    if (mode==14 || mode==18) std::cout<<" donor_loss_Msun="<<donor-w.bodies[1].mass;
    std::cout<<" mass_at_end="<<totals(w).mass<<std::endl;
    w.advance(.04);
    check(std::abs(w.time-.03)<1.e-9 && w.eventTime==-1 && int(w.bodies.size())==counts[mode-14],
        "cycle preserves overshoot");
    Binaries reference;
    reference.reset(mode);
    reference.advance(.03);
    check(length(w.bodies[0].p-reference.bodies[0].p)<1.e-8,"cycle repeatability");
    w.advance(0);
    w.advance(-1);
    check(std::abs(w.time-.03)<1.e-9,"pause");
}
}
int main() {
    for(int mode=14;mode<=18;mode++) verifyMode(mode);
    Binaries narrow,wide;
    narrow.reset(18);
    wide.reset(18);
    wide.bodies[1].radius*=.75;
    narrow.advance(12);
    wide.advance(12);
    check(narrow.eventTime>0 && wide.eventTime<0,"detached donor cannot trigger nova");
    Binaries accelerated;
    accelerated.reset(18);
    accelerated.bodies[1].radius*=1.01;
    accelerated.advance(12);
    check(accelerated.eventTime>0 && accelerated.eventTime<narrow.eventTime,
          "larger donor triggers earlier ignition");
    std::cout<<"detached_event_s="<<wide.eventTime
        <<" expanded_event_s="<<accelerated.eventTime<<std::endl;
}
