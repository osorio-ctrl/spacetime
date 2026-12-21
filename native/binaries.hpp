#pragma once
#include "physics.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <vector>

// Local experiments. Masses in solar masses, positions in scenario units,
// velocities in those units per display second. See docs/binarias.md.
class Binaries {
public:
    double time = 0, eventTime = -1, energy = 0;
    std::vector<physics::Body> bodies;

    void reset(int mode) {
        if (mode < 14 || mode > 18) throw std::invalid_argument("binary mode");
        mode_ = mode;
        time = energy = envelope_ = progress_ = 0;
        eventTime = -1;
        bodies.clear();
        bodies.reserve(5);
        kelvin_.fill(0);
        switch (mode) {
        case 14:
            pair(2.05,.53,1,9100, .95,.91,1,4300, 2.8,5.4);
            orbit(3.5e-5,.11,2,0, 7.8,.87);
            orbit(1.0e-4,.16,2,0, 10.9,3.73);
            break;
        case 15:
            // Geometrized units. One drawing unit is 2.6 GM_total / c².
            bodies.push_back({{}, {},36,2*36./(56*2.6),0,0});
            bodies.push_back({{}, {},20,2*20./(56*2.6),0,1});
            inspiral(0);
            break;
        case 16:
            pair(1.48,.24,3,650000, .74,.72,1,4700, 3.9,8.);
            break;
        case 17:
            // Jacobi hierarchy: red/yellow pair, distant blue star, two
            // planets around the triple. Full mutual accelerations thereafter.
            gravity_ = tau*tau*std::pow(4.28,3)/(17.*17.*4.75);
            bodies.push_back({{}, {},.60,.16,1,0});
            kelvin_[0]=3650;
            orbit(1.05,.245,1,5850, .83,0);
            orbit(3.10,.54,1,11900, 4.28,2.65);
            orbit(3.0e-6,.09,2,0, 10.95,.42);
            orbit(4.0e-6,.115,2,0, 12.,4.8);
            break;
        case 18:
            pair(1.12,.23,4,24000, .62,.78,1,4100, 2.35,5.);
            break;
        }
    }

    void advance(double dt) {
        if (!(dt>0) || !std::isfinite(dt) || bodies.empty()) return;
        if (dt >= cycle-time-1.e-11) {
            dt=std::fmod(std::max(0.,dt-(cycle-time)),cycle);
            reset(mode_);
        }
        const double target = time + dt;
        if (mode_==15) {
            inspiral(target);
        } else {
            // More than 500 samples per initial orbit of the tightest pair.
            while (time<target) {
                const double h=std::min(target-time,1./240.);
                kick(h*.5);
                for (auto& b:bodies) b.p+=b.v*h;
                kick(h*.5);
                time+=h;
                if ((mode_==14 && bodies.size()==4) || mode_==18) transfer(h);
            }
        }
        time=target;
    }

    // Fraction of the original donor incorporated into the accretor
    // (including the part radiated during a black-hole merger).
    double absorption() const {return progress_;}

    // Effective surface temperatures in K. Zero denotes an unlit horizon.
    double temperature(int idx) const {
        if (idx<0 || static_cast<size_t>(idx)>=bodies.size()) return 0;
        const auto& b=bodies[idx];
        if (b.type==2) {
            // Fast-rotator equilibrium: sum diluted T^4 from every star.
            double t4=0;
            const double solarRadius=mode_==17?.00465047/.4:1./3.1;
            for (const auto& star:bodies) if (star.type==1) {
                double r=mode_==17 ? solarRadius*std::pow(star.mass,.8) : star.radius;
                Vec3 d=b.p-star.p;
                t4+=std::pow(kelvin_[star.id],4)*r*r/std::max(dot(d,d),1.e-10);
            }
            return std::sqrt(std::sqrt(.7*.25*t4));
        }
        double t=kelvin_[idx];
        if (mode_==18 && idx==0 && eventTime>=0)
            t+=85000*energy*std::exp(-(time-eventTime)/3.);
        return t;
    }

private:
    static constexpr double tau=2*std::numbers::pi, cycle=30.;
    static constexpr double solarMass=1.98847e30, solarRadiusM=6.957e8;
    static constexpr double G=6.67430e-11, c=299792458.;
    int mode_=0;
    double gravity_=1, envelope_=0, progress_=0;
    std::array<double,5> kelvin_{};

    void pair(double m0,double r0,int t0,double k0, double m1,double r1,int t1,double k1,
              double a,double period) {
        gravity_=tau*tau*a*a*a/(period*period*(m0+m1));
        bodies.push_back({{}, {},m0,r0,t0,0});
        kelvin_[0]=k0;
        orbit(m1,r1,t1,k1,a,0);
    }

    // Insert a circular orbit relative to the previous group's barycentre.
    // Translate and boost the group together to preserve all internal orbits.
    void orbit(double mass,double radius,int type,double kelvin,double a,double phase) {
        double total=mass;
        for (const auto& b:bodies) total+=b.mass;
        const double f=mass/total;
        const Vec3 u{std::cos(phase),0,-std::sin(phase)};
        const Vec3 r=u*a, v=Vec3{u.z,0,-u.x}*std::sqrt(gravity_*total/a);
        for(auto& b:bodies) { b.p-=r*f; b.v-=v*f; }
        int id=static_cast<int>(bodies.size());
        bodies.push_back({r*(1-f),v*(1-f),mass,radius,type,id});
        kelvin_[id]=kelvin;
    }

    void kick(double h) {
        for(size_t i=0;i<bodies.size();++i) for(size_t j=i+1;j<bodies.size();++j) {
            auto& a=bodies[i];
            auto& b=bodies[j];
            const Vec3 d=b.p-a.p;
            const double r2=std::max(1.e-18,dot(d,d));
            const Vec3 dv=d*((h*gravity_)/(r2*std::sqrt(r2)));
            a.v+=dv*b.mass;
            b.v-=dv*a.mass;
        }
    }

    void transfer(double h) {
        auto& a=bodies[0];
        auto& b=bodies[1];
        const Vec3 dr=b.p-a.p, dv=b.v-a.v;
        const double q=std::cbrt(b.mass/a.mass);
        const double lobe=length(dr)*.49*q*q/(.6*q*q+std::log1p(q));
        // Eggleton lobe with a finite atmospheric scale height. Evolution
        // of the donor envelope is accelerated relative to the orbital clock.
        const double excess=(b.radius/lobe-1.)/.018;
        if(mode_==14){
            // Unstable Roche overflow with angular momentum stored in the
            // accretor and its unresolved envelope. The response shrinks the
            // orbit rather than forcing its orbital angular momentum constant.
            const double fraction=b.mass/.95;
            const double overflow=1./(1.+std::exp(-std::clamp(excess,-48.,48.)));
            const double dm=std::min(b.mass,.104*h*std::sqrt(fraction)*overflow);
            if(dm<1.e-16)return;
            const double total=a.mass+b.mass;
            const Vec3 center=a.p+dr*(b.mass/total), velocity=a.v+dv*(b.mass/total);
            const Vec3 orbital=cross(dr,dv)*(a.mass*b.mass/total);
            a.mass+=dm;
            b.mass-=dm;
            const double left=b.mass/.95;
            progress_=1.-left;
            a.radius=.53*std::pow(a.mass/2.05,.8);
            b.radius*=std::pow(left/fraction,.47);
            kelvin_[0]=9100*std::pow(a.mass/2.05,.55);
            kelvin_[1]=3200+1100*std::pow(left,.4);
            // The stellar core has finite extent, so do not collapse a
            // point-mass Kepler orbit to zero inside the common envelope.
            const double scale=(.08+.92*std::pow(left,.55))/(.08+.92*std::pow(fraction,.55));
            if(left<1.e-6){
                // The whole elongated core lies below the receiving photosphere.
                a.mass=total;a.p=center;a.v=velocity;a.spin+=orbital+b.spin;
                a.radius=.53*std::pow(total/2.05,.8);
                kelvin_[0]=9100*std::pow(total/2.05,.55);
                eventTime=time;
                progress_=1.;
                bodies.erase(bodies.begin()+1); // planet IDs remain 2 and 3
                return;
            }
            const Vec3 r=dr*scale,v=dv/std::sqrt(scale);
            a.spin+=orbital-cross(r,v)*(a.mass*b.mass/total);
            a.p=center-r*(b.mass/total); b.p=center+r*(a.mass/total);
            a.v=velocity-v*(b.mass/total); b.v=velocity+v*(a.mass/total);
            return;
        }
        const double dm=std::min(h*1.54e-6*std::exp(std::clamp(excess,-48.,3.)),b.mass*.001);
        const double total=a.mass+b.mass, product=a.mass*b.mass;
        const Vec3 com=a.p+dr*(b.mass/total), speed=a.v+dv*(b.mass/total);
        a.mass+=dm;
        b.mass-=dm;
        envelope_+=dm;
        // Quasi-circular conservative transfer: a ∝ (m1 m2)^−2 at fixed
        // total mass and orbital angular momentum. Preserve linear momentum too.
        const double scale=product/(a.mass*b.mass);
        const Vec3 r=dr*(scale*scale), v=dv/scale;
        a.p=com-r*(b.mass/total);
        b.p=com+r*(a.mass/total);
        a.v=speed-v*(b.mass/total);
        b.v=speed+v*(a.mass/total);
        if (eventTime<0) {
            // Nauenberg radius, SI. The large displayed WD is not used here.
            const double u=std::pow(a.mass/1.44,2./3.);
            const double radius=.0112*solarRadiusM*std::sqrt(1/u-u);
            const double shell=envelope_*solarMass, mu=G*a.mass*solarMass;
            const double pressure=mu*shell/(2*tau*std::pow(radius,4));
            if (pressure>=1.4e18) {
                // Thin-shell ignition: 8% of the hydrogen burns, 72% of
                // the envelope escapes isotropically in the WD rest frame.
                const double escaped=.72*shell;
                energy=std::max(0.,.08*.7*.007*shell*c*c-mu*escaped/radius)/6.e38;
                a.mass-=escaped/solarMass;
                envelope_=0;
                eventTime=time;
            }
        }
    }

    void inspiral(double target) {
        if(bodies.size()==1)return;
        auto& a=bodies[0];
        auto& b=bodies[1];
        // Peters is a weak-field approximation. At x=6 switch to a
        // finite-rate plunge with matched separation and phase derivatives.
        constexpr double total=56., eta=36.*20./(total*total), initial=11., join=6.;
        constexpr double clock=120., k=64.*eta/5., duration=4.6;
        constexpr double start=(14641.-1296.)/(4*k*clock);
        double x,phase,dx,omega;
        auto angle=[](double r){return .4*(std::pow(initial,2.5)-std::pow(r,2.5))/k;};
        if(target<start){
            x=std::sqrt(std::sqrt(14641.-4*k*clock*target));
            dx=-k*clock/(x*x*x);
            phase=angle(x);
            omega=clock/std::pow(x,1.5);
        }else{
            eventTime=start;
            double u=std::clamp((target-start)/duration,0.,1.);
            progress_=u*u*(3.-2.*u);
            constexpr double loss=.048*(4*eta)*(4*eta);
            energy=total*loss*progress_/2.2;
            b.mass=20.*(1.-u)*(1.-u)*(1.+2.*u);
            a.mass=total-2.2*energy-b.mass;
            a.radius=2.*a.mass/(total*2.6);
            b.radius=2.*b.mass/(total*2.6);
            if(u>=1.){
                a.p=a.v={};
                bodies.resize(1);
                return;
            }
            constexpr double q=2.-duration*k*clock/1296.;
            x=join*(1.-u)*(1.-u)*(1.+q*u);
            dx=join*(1.-u)*(q-2.-3.*q*u)/duration;
            double w0=clock/std::pow(join,1.5);
            omega=w0*(1.-u)*(1.+2.4*u);
            phase=angle(join)+w0*duration*u*(1.+u*(.7-.8*u));
        }
        Vec3 radial{std::cos(phase),0,-std::sin(phase)};
        Vec3 tangent{radial.z,0,-radial.x};
        Vec3 r=radial*(x/2.6), v=(radial*dx+tangent*(x*omega))/2.6;
        double fraction=b.mass/(a.mass+b.mass);
        a.p=-r*fraction;
        b.p=r*(1.-fraction);
        a.v=-v*fraction;
        b.v=v*(1.-fraction);
    }
};
