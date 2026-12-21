#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace city {
// Unit-width paper suspended along its top edge. Each scored joint carries
// the weight and aerodynamic moment of the span below it. Using angles as
// coordinates makes each strip inextensible, even at the stops.
struct Cardstock {
    static constexpr int links=7;
    static constexpr double step=1./240.;
    enum Profile { Banner, Valance, Curtain, Flap };
    struct Stock {
        double length, gsm, rigidity, exposure, limit;
    };
    static constexpr Stock stock[]={
        {1.80,150,.17,1.,1.22}, {.30,250,.085,.81,1.05},
        {1.50,180,.24,.34,.61}, {.21,410,.096,.52,.93}
    };
    struct Strip {
        std::array<double,links> angle{},rate{};
        void advance(Stock s,double wind,double wet){
            const double ds=s.length/links;
            const double density=s.gsm*.001*(1.+wet*.63);
            const double flex=s.rigidity*(1.-.52*wet)/ds;
            double velocity=0;
            auto old=angle;
            for(int i=0;i<links;i++){
                double a=old[i],w=rate[i],r=(links-i)*ds;
                double inertia=density*r*r*r/3.;
                double normal=wind*s.exposure*std::cos(a)-velocity-w*r*.5;
                // 0.5 * air density * drag coefficient, normal to the sheet.
                double pressure=.72*normal*std::abs(normal);
                double force=pressure-density*9.81*std::sin(a);
                double bend=(i?old[i-1]:0.)-a;
                if(i+1<links)bend+=old[i+1]-a;
                double torque=force*r*r*.5+flex*bend;
                double damping=(2.8+wet*4.)*inertia+.5*std::sqrt(flex*inertia)
                               +.36*std::abs(normal)*r*r*r;
                rate[i]=(inertia*w+step*torque)/(inertia+step*damping+step*step*flex*2.);
                double next=a+step*rate[i];
                angle[i]=std::clamp(next,-s.limit,s.limit);
                if(angle[i]!=next)rate[i]=0;
                velocity+=w*ds;
            }
        }
    };
    std::array<Strip,4> strips{};
    double time=0,remaining=0;
    void update(double dt,double storm,double wet,float (&wake)[16][4]){
        remaining+=std::clamp(dt,0.,.25);
        while(remaining+1.e-12>=step){
            remaining-=step;
            time+=step;
            const double wind=(1.72+storm*6.4)*(.42+.71*std::sin(2.65*time)+.31*std::sin(6.1*time));
            for(int j=0;j<4;j++){
                const double flow=j==Flap?5.1+.5*wind:wind+.47*std::sin(time*4.4+j*2.);
                strips[j].advance(stock[j],flow,j==Curtain?.1*wet:wet);
            }
        }
        // Only in city frames. Two pairs of XY displacements per vec4.
        for(int j=0;j<4;j++){
            double x=0,y=0;
            for(int i=0;i<=links;i++){
                auto& row=wake[i+8*(j/2)];
                row[(j%2)*2]=float(x);row[(j%2)*2+1]=float(y);
                if(i==links)break;
                double angle=strips[j].angle[i];
                x+=std::sin(angle)*stock[j].length/links;
                y+=(1.-std::cos(angle))*stock[j].length/links;
            }
        }
    }
};
}
