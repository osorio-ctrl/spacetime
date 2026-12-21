#pragma once
#include "catalog.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

// A procedural namespace independent of the observational catalog. Generate
// only the selected address. The analytic orbit tree uses AU and days until
// its final conversion to a translated, barycentric frame in parsecs.
struct Frontier {
private:
    static constexpr double tau=6.283185307179586;
    static constexpr double pcPerAU=1./206264.80624709636;
    static constexpr double auKm=149597870.7;
    static constexpr double solarKg=1.98847e30, earthKg=5.9722e24;
    static constexpr double earthAU=6371.0084/auKm, solarAU=695700./auKm;

    // SplitMix64, using all address bits, including the sign bit. The double
    // conversion is explicit to avoid implementation-specific distributions.
    struct Random {
        uint64_t state;
        double unit() {
            uint64_t v=(state+=0x9e3779b97f4a7c15ULL);
            v=(v^(v>>30))*0xbf58476d1ce4e5b9ULL;
            v=(v^(v>>27))*0x94d049bb133111ebULL;
            v^=v>>31;
            return double(v>>11)*0x1.0p-53;
        }
        double range(double a,double b) { return a+(b-a)*unit(); }
    };

    struct State {
        Vec3 p{},v{};
        State operator+(State b) const {return {p+b.p,v+b.v};}
        State operator*(double k) const {return {p*k,v*k};}
    };
    struct Orbit {
        double a=0,e=0,phase=0;
        Vec3 x{},y{};
        State solve(double days,double totalKg) const {
            const double n=.01720209895*std::sqrt((totalKg/solarKg)/(a*a*a));
            const double mean=std::remainder(phase+n*std::remainder(days,tau/n),tau);
            double E=mean;
            for (int k=0;k<6;++k) {
                const double step=(E-e*std::sin(E)-mean)/(1-e*std::cos(E));
                E-=step;
                if (std::abs(step)<1.e-14) break;
            }
            const double c=std::cos(E),s=std::sin(E),b=std::sqrt(1-e*e);
            return {(x*(c-e)+y*(b*s))*a,(y*(b*c)-x*s)*(a*n/(1-e*c))};
        }
    };
    struct Node {
        int parent=0;
        double groupKg=0;
        Orbit orbit;
    };

    Vec3 center{};
    int stars=0;
    std::vector<BodyData> base;
    std::array<Node,32> nodes{};
    std::array<Orbit,2> binary{};

    static Orbit elements(Random& rng,double a,double e,double tilt,double node) {
        // World Y is up, prograde from +X towards -Z.
        const Vec3 u{std::cos(node),0,-std::sin(node)};
        const Vec3 v{-std::sin(node)*std::cos(tilt),std::sin(tilt),
                     -std::cos(node)*std::cos(tilt)};
        const double w=tau*rng.unit();
        return {a,e,tau*rng.unit(),u*std::cos(w)+v*std::sin(w),
               v*std::cos(w)-u*std::sin(w)};
    }

    int add(int type,double mass,double radiusAU,int parent,int star,Orbit orbit) {
        const int i=int(base.size());
        BodyData body{};
        body.name=type==1 ? std::string(1,char('A'+i)) : base[parent].name+"-"+std::to_string(i);
        body.type=type;
        body.mass=mass;
        body.radius=radiusAU*pcPerAU;
        body.origin=Provenance::Procedural;
        body.hostIndex=uint32_t(star);
        if (type!=1) body.host=base[parent].name;
        base.push_back(body);
        nodes[i]={parent,mass,orbit};
        return i;
    }

    // Separation is imposed between periapsis and the preceding apoapsis,
    // not just between the two nominal semimajor axes.
    static double outside(double previous,double eccentricity,double innerMass,
                          double e,double outerMass,double hostMass) {
        const double h=4.5*std::cbrt((innerMass+outerMass)/(3*hostMass));
        return previous*(1+eccentricity+h)/(1-e-h);
    }

public:
    Frontier() { select(0); }
    int firstPlanet() const { return stars; }
    Vec3 origin() const { return center; }
    void rebase(Vec3 origin) {center=origin;}

    void select(int64_t index) {
        Random rng{static_cast<uint64_t>(index)};
        const double longitude=tau*rng.unit();
        const double y=rng.range(-1,1),r=std::sqrt(1-y*y);
        center=Vec3{r*std::cos(longitude),y,r*std::sin(longitude)}*rng.range(30,450);
        const double multiplicity=rng.unit();
        stars=multiplicity<.56 ? 1 : multiplicity<.85 ? 2 : 3;
        base.clear();
        base.reserve(32);
        const double primary=rng.range(.64,1.45);
        std::array<double,3> luminosities{};
        for(int i=0;i<stars;++i) {
            const double m=i==0 ? primary : rng.range(.26,primary);
            const double radius=std::pow(m,.8);
            const double light=m<.43 ? .23*std::pow(m,2.3) : std::pow(m,4);
            luminosities[i]=light;
            add(1,m*solarKg,radius*solarAU,i,i,Orbit{});
            base[i].kelvin=5772*std::sqrt(std::sqrt(light)/radius);
        }

        double outermost=0;
        const double plane=rng.range(-.48,.48), longitude0=rng.unit()*tau;
        for (int star=0;star<stars;++star) {
            const double central=base[star].mass;
            const double hz=std::sqrt(luminosities[star])*rng.range(.965,1.035);
            const double tilt=plane+rng.range(-.08,.08);
            const double node=longitude0+rng.range(-.12,.12);
            auto disk=[&](double a,double e) {
                return elements(rng,a,e,tilt+rng.range(-.025,.025),node);
            };
            // A temperate candidate is deliberately the first planet of each star.
            const double rockyMass=rng.range(.65,2.35);
            const int temperate=add(12,rockyMass*earthKg,earthAU*std::pow(rockyMass,.27),
                                    star,star,disk(hz,.012));
            const double hot=rng.range(.18,3.7);
            const double hotAxis=hz*rng.range(.35,.50);
            add(14,hot*earthKg,earthAU*std::pow(hot,.27),star,star,disk(hotAxis,.045));
            int previous=temperate;
            const int outerCount=star==0 ? 2+int(3*rng.unit()) : 1+int(2*rng.unit());
            for (int j=0;j<outerCount;++j) {
                const bool giant=j>0 || outerCount==1;
                const double earthMass=giant ?
                    std::min(central*.00072/earthKg, std::exp(rng.range(2.2,5.82))) :
                    rng.range(.22,4.3);
                const int type=!giant ? 14 : earthMass>110 ? 6 : earthMass>44 ? 7 :
                               rng.unit()<.5 ? 8 : 9;
                const double radius=giant ? std::min(12.,1.31*std::pow(earthMass,.468)) :
                                            std::pow(earthMass,.27);
                const double e=rng.range(.005,.056);
                const Orbit& prev=nodes[previous].orbit;
                // Allow for small satellites and the reflex motion of the planet.
                const double minAxis=outside(prev.a,prev.e,base[previous].mass*1.02,
                                             e,earthMass*earthKg*1.02,central);
                const double a=std::max(minAxis*1.04,prev.a*rng.range(1.77,2.2));
                previous=add(type,earthMass*earthKg,radius*earthAU,star,star,disk(a,e));
                outermost=std::max(outermost,a*(1+e));
            }

            const int end=int(base.size());
            for(int p=temperate;p<end;++p) {
                const BodyData planet=base[p];
                const bool giant=planet.type>=6 && planet.type<=9;
                if (!giant && (p!=temperate || star!=0)) continue;
                const Orbit& orbit=nodes[p].orbit;
                const double hill=orbit.a*(1-orbit.e)*std::cbrt(planet.mass/(3*central));
                const int satellites=giant && rng.unit()<.58 ? 2 : 1;
                int lastMoon=-1;
                for(int j=0;j<satellites;++j) {
                    const double mass=planet.mass*(giant ? rng.range(.0001,.00042) :
                                                          rng.range(.003,.011));
                    const double radius=earthAU*std::pow(mass/earthKg,.29);
                    const double roche=2.44*radius*std::cbrt(planet.mass/mass);
                    double a=std::max({1.2*roche,3*planet.radius/pcPerAU,
                                       hill*(satellites==1 ? .175 : j ? .24 : .075)});
                    if (lastMoon>=0) {
                        const Orbit& inner=nodes[lastMoon].orbit;
                        a=std::max(a,1.04*outside(inner.a,inner.e,base[lastMoon].mass,
                                                .018,mass,planet.mass));
                    }
                    if(a>.28*hill) continue;
                    lastMoon=add(13,mass,radius,p,star,disk(a,.018));
                }
            }
        }
        // Fold moon masses into planets, then whole planetary groups into stars.
        for (int i=int(base.size())-1;i>=stars;--i)
            nodes[nodes[i].parent].groupKg+=nodes[i].groupKg;
        if (stars>1) {
            const double a=std::max(240.,outermost*24)*rng.range(1,2.4);
            binary[0]=elements(rng,a,.17,plane,longitude0);
            if (stars>2) binary[1]=elements(rng,a*rng.range(22.,35.),.21,plane+.12,longitude0);
        }
    }

    std::vector<BodyData> system(double days) const {
        if (!std::isfinite(days)) days=0;
        auto result=base;
        std::array<State,32> local{},reflex{};
        if(stars>1) {
            const double pair=nodes[0].groupKg+nodes[1].groupKg;
            const State orbit=binary[0].solve(days,pair);
            local[0]=orbit*(-nodes[1].groupKg/pair);
            local[1]=orbit*(nodes[0].groupKg/pair);
            if(stars>2) {
                const double total=pair+nodes[2].groupKg;
                const State wide=binary[1].solve(days,total);
                const State drift=wide*(-nodes[2].groupKg/total);
                local[0]=local[0]+drift;
                local[1]=local[1]+drift;
                local[2]=wide*(pair/total);
            }
        }
        for(int i=stars;i<int(base.size());++i) {
            const int parent=nodes[i].parent;
            local[i]=nodes[i].orbit.solve(days,base[parent].mass+nodes[i].groupKg);
            reflex[parent]=reflex[parent]+local[i]*(-nodes[i].groupKg/nodes[parent].groupKg);
        }
        for(int i=0;i<int(base.size());++i) {
            local[i]=local[i]+reflex[i];
            if (i>=stars) {
                local[i]=local[i]+local[nodes[i].parent];
                const auto host=base[i].hostIndex;
                const auto& light=base[host];
                const double au=length(local[i].p-local[host].p);
                const double radius=light.radius/(solarAU*pcPerAU);
                const double absorbed=base[i].type==12 ? .70 : base[i].type==14 ? .80 : .63;
                result[i].kelvin=light.kelvin*std::sqrt(solarAU*radius/(2*au))*
                                 std::pow(absorbed,.25)+(base[i].type==12 ? 33 : 0);
            }
            result[i].p=center+local[i].p*pcPerAU;
            result[i].velocity=local[i].v*pcPerAU;
        }
        return result;
    }
};
