#pragma once
#include "physics.hpp"
#include <algorithm>
#include <array>
#include <cmath>

// Cohesive clumps in four initially cold swarms. Rigid asteroids only
// relax towards a sphere once their central pressure exceeds the yield stress.
class Aggregate {
    physics::Solver gravity;
    std::array<double,28> shape{};

    void collide() {
        for (size_t i=0;i<bodies.size();++i) {
            for (size_t j=i+1;j<bodies.size();) {
                auto& a=bodies[i];
                const auto& b=bodies[j];
                const Vec3 delta=a.p-b.p;
                if (length(delta)>a.radius+b.radius) {
                    ++j;
                    continue;
                }
                const double m=a.mass+b.mass;
                shape[a.id]=(shape[a.id]*a.mass+shape[b.id]*b.mass)/m;
                a.spin+=b.spin+cross(delta,a.v-b.v)*(a.mass*b.mass/m);
                a.p=(a.p*a.mass+b.p*b.mass)/m;
                a.v=(a.v*a.mass+b.v*b.mass)/m;
                a.radius=std::cbrt(a.radius*a.radius*a.radius+b.radius*b.radius*b.radius);
                a.mass=m;
                bodies.erase(bodies.begin()+j);
                j=i+1;
            }
        }
    }
public:
    double time=0;
    std::vector<physics::Body> bodies;

    double irregularity(const physics::Body& b) const { return shape.at(b.id); }

    void reset() {
        time=0;
        shape.fill(1.);
        gravity.directLimit=32;
        bodies.clear();
        bodies.reserve(28);
        constexpr Vec3 centers[]={{-2.5,.9,2.7},{2.85,-1.15,2.5},{2.6,1.,-2.85},{-2.9,-.8,-2.5}};
        constexpr Vec3 offsets[]={{},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
        Vec3 com{}, momentum{};
        double mass=0;
        const Vec3 axis{0,1,0};
        for(int k=0;k<4;++k) {
            const Vec3 c=centers[k];
            for(int j=0;j<7;++j) {
                const int id=k*7+j;
                const double radius=id==0 ? .36 : .27+.09*((id*11)%29)/28.;
                const double m=.72*radius*radius*radius;
                const Vec3 d=offsets[j]*(1.05+.23*std::sin(2.4*id));
                const Vec3 p=c+d;
                const Vec3 v=c*(-.045)+cross(axis,c)*.021+cross(axis,d)*.105;
                bodies.push_back({p,v,m,radius,2,id});
                com+=p*m;
                momentum+=v*m;
                mass+=m;
            }
        }
        for(auto& b:bodies) {
            b.p-=com/mass;
            b.v-=momentum/mass;
        }
    }

    void advance(double dt) {
        if (!(dt>0) || !std::isfinite(dt)) return;
        if (bodies.empty()) reset();
        if (dt>=23) dt=std::fmod(dt,23.);
        while(dt>0) {
            const double h=gravity.step(bodies,std::min(dt,23.-time));
            time+=h;
            dt-=h;
            collide();
            for(const auto& body:bodies) {
                // Uniform-density sphere, P_c=3GM²/(8πR⁴), G=1.
                const double q=body.mass/(body.radius*body.radius);
                const double pressure=.1193662073189215*q*q;
                const double excess=std::max(0.,pressure/.021-1.);
                shape[body.id]*=std::exp(-h*excess/2.);
            }
            if(time>=23.-1.e-10) reset();
        }
    }
};
