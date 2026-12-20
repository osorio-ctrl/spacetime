#pragma once
#include "math3.hpp"
#include <algorithm>
#include <array>
#include <cmath>

// A single ablating fragment cloud. Lengths in planetary radii, mass
// fractions of the initial projectile and time in visual seconds.
class Entry {
    struct Giant {
        double mu;         // scaled GM, in radii^3 per visual second^2
        double scale;      // exaggerated density scale height
        double density;    // effective density at the visible cloud tops
    };
    Giant gas{};
    int kind=6;
    double factor=1;
    double energyScale=1;
    static constexpr double initialRadius=.065;

    void record(double glow) {
        if (trailCount<2 || length(position-trail[1])>.034) {
            trailCount=std::min(16,trailCount+1);
            for (int i=trailCount-1;i>0;--i) {
                trail[i]=trail[i-1];
                heatTrail[i]=heatTrail[i-1];
            }
        }
        trail[0]=position;
        heatTrail[0]=glow;
    }

    void integrate(double dt) {
        const double decay=std::exp(-dt/3.2);
        for(int i=0;i<trailCount;++i) heatTrail[i]*=decay;
        power*=std::exp(-dt/.42);
        heat*=std::exp(-dt/1.8);
        if (remaining<=0) return;

        // No collision manifold at r=1. The planet's interior is softened
        // with a finite central density, while gas density keeps rising.
        const double r=length(position);
        const double rho=gas.density*std::exp(std::min(15.,(1-r)/gas.scale));
        const Vec3 acceleration=position*(-gas.mu/std::max(1.,r*r*r));
        gravityWork+=remaining*dt*dot(velocity+acceleration*(.5*dt),acceleration);
        velocity+=acceleration*dt;
        const double v=length(velocity);
        pressure=.5*rho*v*v;
        constexpr double strength=.008;
        const double overload=std::max(0.,std::log(std::max(1.,pressure/strength)));
        fragmentation+=(1-fragmentation)*(-std::expm1(-6*overload*dt));
        const double area=std::pow(remaining,2./3.)*(1+8*fragmentation);

        // A short analytic drag step prevents reversal in a dense layer.
        const double drag=.43*rho*area/remaining;
        const double u=drag*v*dt;
        velocity=velocity/(1+u);
        position+=velocity*dt;
        const double flux=rho*area*v*v*v;
        // Small debris also entrains into the flow once the cloud breaks up.
        const double mixing=.55*std::pow(remaining,2./3.)*fragmentation*std::sqrt(rho);
        double shed=(9.*flux+mixing)*dt;
        if (remaining-shed<1.e-5) shed=remaining;
        remaining-=shed;
        radius=initialRadius*std::cbrt(remaining);

        // Lost kinetic energy includes the material that mixes into the gas.
        // Evaluate 1 - (1+u)^-2 without subtracting near-equal energies.
        // A tiny last step in a frame must not cause a spurious flash.
        const double lost=.5*v*v*(shed+remaining*u*(2+u)/((1+u)*(1+u)));
        depositedEnergy+=lost;
        const double intensity=-std::expm1(-lost/(energyScale*dt));
        power=std::max(power,intensity);
        heat+=(1-heat)*(-std::expm1(-950*flux*dt));
        if (r<=1.2 && r>=.95) record(.7*std::sqrt(heat)+.3*power);
    }

public:
    double time=0, radius=initialRadius, heat=0, power=0, remaining=1;
    Vec3 position{}, velocity{};
    std::array<Vec3,16> trail{};
    std::array<double,16> heatTrail{};
    int trailCount=0;
    double pressure=0, fragmentation=0, depositedEnergy=0, gravityWork=0;

    Entry() { reset(); }

    void reset(int which=6, double speedFactor=1.) {
        constexpr Giant profiles[]={
            {.0148,.028,1.00}, {.0077,.031,.89},
            {.0143,.027,1.08}, {.0184,.026,1.14}
        };
        kind=std::clamp(which,6,9);
        factor=std::isfinite(speedFactor)?std::clamp(speedFactor,.8,1.3):1.;
        gas=profiles[kind-6];
        time=heat=power=pressure=fragmentation=depositedEnergy=gravityWork=0;
        radius=initialRadius;
        remaining=1;
        position={-.95,1.15,.95};
        velocity=Vec3{.217,-.249,-.012}*factor;
        energyScale=.5*dot(velocity,velocity);
        trail={};
        heatTrail={};
        trailCount=0;
    }

    void advance(double dt) {
        if (!(dt>0) || !std::isfinite(dt)) return;
        if (dt>=14) dt=std::fmod(dt,14.);
        while (dt>0) {
            const double h=std::min({dt,1./240,14.-time});
            integrate(h);
            time+=h;
            dt-=h;
            if (time>=14.-1.e-10) reset(kind,factor);
        }
    }
};
