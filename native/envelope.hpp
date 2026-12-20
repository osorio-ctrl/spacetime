#pragma once
#include <algorithm>
#include <cmath>

// Two independent initial-condition studies, never a planet-to-star ladder.
// Mass in Earth masses, clock in display seconds. The remaining reservoir
// includes gas which has not yet reached the capture radius.
struct Envelope {
    static constexpr double solar=332946., hydrogenLimit=.075*solar;
    double time=0, core=0, gas=0, supply=0, initial=0, lost=0, ignition=0;
    bool stellar=false;
    void reset(bool cloud){
        *this=Envelope{};
        stellar=cloud;
        core=cloud?0.:9.;
        gas=cloud?.026*solar:.7;
        supply=cloud?.115*solar:530.;
        initial=supply;
    }
    double mass() const {return core+gas;}
    double radius() const {
        // Equilibrium gas giants plateau in radius close to Jupiter.
        return stellar?1.46-.45*ignition:.39+1.19*(-std::expm1(-gas/39.));
    }
    double kelvin() const {return 1250.+1000.*std::min(1.,gas/hydrogenLimit)+850.*ignition;}
    void advance(double dt){
        while(dt>0){
            double h=std::min({dt,1./120.,24.-time});
            // A cooling-limited envelope, capped by the disk supply rate.
            double cooling=mass()/3.8*std::pow(mass()/10.,2.);
            double inflow=stellar?supply/10.:std::min(cooling,supply/7.5);
            double gain=std::min(supply,h*inflow);
            gas+=gain; supply-=gain;
            double escaped=std::min(supply,h*supply*(stellar?.012:.067));
            lost+=escaped;supply-=escaped;
            // Approximate relaxation towards the main sequence AFTER contraction.
            if(stellar&&gas>hydrogenLimit)
                ignition+=(1.-ignition)*(-std::expm1(-h/2.8));
            time+=h;dt-=h;
            if(time>=24.-1.e-10)reset(stellar);
        }
    }
};
