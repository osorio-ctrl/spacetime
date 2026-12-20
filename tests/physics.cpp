// g++ -std=c++20 -O2 -Inative native/physics.cpp tests/physics.cpp -o physics-test
#include "physics.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <numbers>

using namespace physics;
namespace {
void check(bool ok, const char* label) {
    if (!ok) {
        std::cerr << "FAIL " << label << '\n';
        std::exit(EXIT_FAILURE);
    }
}

struct Totals {
    double mass = 0;
    Vec3 p{}, l{};
    explicit Totals(const std::vector<Body>& b) {
        for (const auto& body : b) {
            mass += body.mass;
            p += body.v * body.mass;
            l += cross(body.p, body.v) * body.mass + body.spin;
        }
    }
};

void orbit() {
    Solver gravity;
    gravity.softening = .014;
    gravity.maxStep = .2; // Let the adaptive limiter control this run.
    gravity.eta = .012;
    constexpr double m = .03, r = 1;
    const double w = std::sqrt((1+m)/std::pow(r*r + gravity.softening*gravity.softening,1.5));
    const double period = 2*std::numbers::pi/w;
    const Vec3 r0{-m/(1+m)*r,0,0}, r1{1/(1+m)*r,0,0};
    std::vector<Body> b{{r0,{0,r0.x*w,0},1}, {r1,{0,r1.x*w,0},m}};
    const double e0 = gravity.energy(b);
    const Totals initial(b);
    double elapsed = 0, maxE = 0, maxR = 0;
    int steps = 0;
    while (elapsed < 100*period) {
        const double h = gravity.step(b, 100*period-elapsed);
        check(h > 0 && h < .02, "adaptive step");
        elapsed += h;
        maxE = std::max(maxE, std::abs(gravity.energy(b)/e0-1));
        maxR = std::max(maxR, std::abs(length(b[1].p-b[0].p)/r-1));
        ++steps;
    }
    const Totals final(b);
    const double driftP = length(final.p-initial.p), driftL = length(final.l-initial.l);
    std::cout << "100 orbits steps=" << steps << " max |dE/E|=" << maxE
              << " max |dr/r|=" << maxR << " |dP|=" << driftP << " |dL|=" << driftL << '\n';
    check(maxE < 1e-7 && maxR < 1e-4, "orbital stability");
    check(driftP < 1e-12 && driftL < 1e-12, "orbital invariants");
}

void tree() {
    Solver solver;
    std::vector<Body> b;
    for (int i = 0; i < 1024; ++i) {
        b.push_back({{4*std::sin(.371*i), 5*std::sin(.31125*i), 3*std::cos(.4142*i)},
                     {}, .02 + .001*(i%11)});
    }
    std::vector<Vec3> exact, approx;
    solver.field(b,approx);
    solver.theta = 0;
    solver.field(b,exact);
    double err2 = 0, a2 = 0;
    Vec3 residual{};
    for (size_t i = 0; i < b.size(); ++i) {
        const auto d = exact[i] - approx[i];
        err2 += dot(d,d);
        a2 += dot(exact[i],exact[i]);
        residual += approx[i]*b[i].mass;
    }
    const double relative = std::sqrt(err2/a2);
    std::cout << "Barnes-Hut n=1024 relative L2=" << relative
              << " force residual=" << length(residual) << '\n';
    check(relative < .03 && length(residual) < 1e-10, "tree vs direct");
    // Empty, one-body and coincident leaves must remain well-defined.
    solver.theta = .45;
    for (size_t n : {0,1,128}) {
        b.assign(n,Body{});
        const double h = solver.step(b,.01);
        check(h > 0 && h <= .01, "edge case step");
        for (auto& s : b) check(length(s.p)==0 && length(s.v)==0, "coincident masses");
    }
}

void encounter() {
    Sandbox s;
    double peri = 1e9, closestTime = 0, last = 0;
    for (int i = 0; i < 600; ++i) {
        s.advance(1./120);
        const double distance = length(s.bodies[0].p - s.bodies[1].p);
        if (distance < peri) {
            peri = distance;
            closestTime = s.time;
        }
        check(s.disruption >= last && s.disruption < 1, "monotonic tidal loss");
        if (s.time < .9) check(s.disruption == 0, "initial stellar binding");
        last = s.disruption;
    }
    std::cout << "TDE peri=" << peri << " at t=" << closestTime << " D(t=5)=" << last << '\n';
    check(std::abs(peri-1.9) < .001 && last > .97, "predicted periapsis");
    // Same scene clock, radically different orbits by changing initial momentum.
    Sandbox escape;
    escape.bodies[1].v = -escape.bodies[1].v;
    escape.advance(5);
    check(escape.disruption==0, "no timed disruption on escape");
}

void disk() {
    for (int hz : {30,60,90,120}) {
        Sandbox sim(3);
        const auto initial = sim.bodies;
        check(initial.size()==31 && initial[0].type==1 &&
              initial[0].radius==.60 && initial[0].mass==16, "disk initial state");
        size_t n = initial.size();
        double firstContact = 0, lastContact = 0;
        for (int k=1; k<32*hz; ++k) {
            sim.advance(1./hz);
            const auto& b = sim.bodies;
            check(b.size()<=n && b.size()>=9, "disk body count");
            if (n!=b.size()) {
                if (firstContact==0) firstContact=sim.time;
                lastContact=sim.time;
                n=b.size();
            }
            for (int i=1; i<=8; ++i) {
                const Vec3 p=b[i].p-b[0].p, v=b[i].v-b[0].v;
                const double r=length(p), speed=length(v);
                check(b[i].type==2 && b[i].id==i, "persistent planetary core");
                check(cross(p,v).y>0 && speed*speed*r<32, "prograde bound orbit");
                check(i<=4 ? r>=1.6 && r<=4. : r>=4.5 && r<=7.8, "disk radial zones");
            }
        }
        std::cout << "disk dt=1/" << hz << " n=" << n << " contacts t="
                  << firstContact << ".." << lastContact << '\n';
        check(n==9 && firstContact>1 && lastContact>15 && lastContact<28, "disk swept up");
        for (int i=1; i<=8; ++i) {
            const auto& planet=sim.bodies[i];
            const double radius=planet.radius;
            check(planet.mass>initial[i].mass && planet.radius>initial[i].radius, "core growth");
            check(i<=4 ? radius>=.14 && radius<=.20 : radius>=.29 && radius<=.42,
                  "final planet sizes");
        }
        sim.advance(1./hz);
        check(sim.time<1e-8 && sim.bodies.size()==initial.size(), "disk cycle");
    }
}

// Instantaneous two-body elements, with the other bodies treated as perturbations.
double semimajorAxis(const std::vector<Body>& b) {
    const Vec3 p=b[1].p-b[0].p, v=b[1].v-b[0].v;
    return 1./(2./length(p)-dot(v,v)/(b[0].mass+b[1].mass));
}

void impacts() {
    Solver solver;
    for (int mode : {6,8,12}) {
        double priorEnergy=0;
        for (double k : {.8,1.,1.35}) {
            Sandbox s(mode);
            s.setImpactSpeed(k);
            const auto& b=s.bodies;
            const double speed=length(b[2].v-b[1].v), a0=semimajorAxis(b);
            const Totals start(b);
            double event=-1, energy=0, massAfter=0, axisAfter=0, delta=0;
            Vec3 normal{};
            std::array<int,32> boundFrames{};
            int escaped=0;
            for (int i=1; i<2160; ++i) {
                const double before=solver.energy(b);
                s.advance(1./120);
                const Totals now(b);
                check(std::abs(now.mass-start.mass)<1.e-10 &&
                      length(now.p-start.p)<1.e-10 && length(now.l-start.l)<1.e-9,
                      "collision conserves mass, P and L including spin");
                if (s.eventTime<0) continue;
                if (event<0) {
                    event=s.eventTime;
                    energy=s.eventEnergy;
                    normal=s.eventNormal;
                    massAfter=b[1].mass;
                    axisAfter=semimajorAxis(b);
                    delta=solver.energy(b)-before+
                          dot(b[1].spin,b[1].spin)/(.8*b[1].mass*b[1].radius*b[1].radius);
                    check(delta<0 && s.eventCost>0 && s.eventCost<energy, "launch energy budget");
                    check(energy>priorEnergy && event>1 && event<5, "impact speed control");
                    check(std::abs(length(normal)-1)<1.e-10 && normal.z>.5, "impact geometry");
                    check(axisAfter>0 && axisAfter<a0-.2, "orbital change");
                    check(b.size()==20 && b[0].type==1 && b[1].type==2, "impact topology");
                    priorEnergy=energy;
                }
                check(s.eventTime==event && s.eventEnergy==energy &&
                      length(s.eventNormal-normal)==0, "event recorded only once");
                const double hill=length(b[1].p-b[0].p)*std::cbrt(b[1].mass/(3*b[0].mass));
                escaped=0;
                for (size_t j=2; j<b.size(); ++j) {
                    const double r=length(b[j].p-b[1].p);
                    const Vec3 v=b[j].v-b[1].v;
                    const double e=.5*dot(v,v)-(b[1].mass+b[j].mass)/std::hypot(r,solver.softening);
                    check(s.candidateMoon(j)==(r<hill && e<0),"Hill classification");
                    if (s.candidateMoon(j)) ++boundFrames.at(b[j].id);
                    else boundFrames.at(b[j].id)=0;
                    if (r>hill && e>0) ++escaped;
                }
            }
            int candidates=0;
            for (int n:boundFrames) if (n>=5*120) ++candidates;
            std::cout<<"impact "<<mode<<" speed="<<k<<" t="<<event<<" K="<<energy
                     <<" launch cost="<<s.eventCost<<" dE="<<delta<<" a="<<a0<<"->"
                     <<axisAfter<<"->"<<semimajorAxis(b)<<" candidates="<<candidates
                     <<" unbound="<<escaped<<'\n';
            check(candidates>0 && escaped>0 && b[1].mass>massAfter, "debris fates");
            s.advance(1./120);
            check(s.eventTime<0 && b.size()==3 && std::abs(length(b[2].v-b[1].v)-speed)<1.e-8,
                  "impact speed retained across restart");
        }
    }
}

void impactSweep() {
    for (int mode : {6,8,12}) {
        double maxRatio=0;
        for (int factor=80; factor<=135; ++factor) {
            Sandbox s(mode);
            s.setImpactSpeed(factor*.01);
            check(!s.candidateMoon(2), "incoming projectile");
            for (int k=0; s.time<17.8; ++k) s.advance(.01+.001*((31*k)%40));
            check(s.eventTime>0 && s.eventTime<5 && s.eventEnergy>s.eventCost,
                  "impact at varying frame intervals");
            int bound=0;
            for (size_t j=2; j<s.bodies.size(); ++j) bound+=s.candidateMoon(j);
            check(bound>=1, "capture under varying frame intervals");
            maxRatio=std::max(maxRatio,s.eventCost/s.eventEnergy);
        }
        std::cout<<"impact sweep "<<mode<<" maximum cost/K="<<maxRatio<<'\n';
    }
}

void thermalResponse() {
    for (double k : {.8,1.,1.35}) {
        double previous=1;
        for (int mode : {6,8,12}) {
            Sandbox s(mode);
            s.continueAfterImpact=true;
            s.setImpactSpeed(k);
            for (int i=0; i<600 && s.eventTime<0; ++i) s.advance(1./120);
            check(s.eventTime>0 && s.localHeat>0 && s.localHeat<previous &&
                  s.craterSize>0 && s.craterSize<1, "thermal response to target strength");
            previous=s.localHeat;
            const double peak=s.globalHeat;
            check(mode==6 ? peak>.4 && peak<1 : peak==0, "global heat threshold");
            std::cout<<"heat "<<mode<<" k="<<k<<" local="<<s.localHeat
                     <<" global="<<peak<<" crater="<<s.craterSize<<'\n';
            s.advance(3);
            check(mode==6 ? s.globalHeat<peak : s.globalHeat==0, "cooling");
            s.advance(16);
            check(s.globalHeat==0 && s.localHeat==previous && s.time>18,
                  "continuous impact evolution");
        }
    }
}

void meteorShower() {
    for (double k : {.8,1.,1.35}) {
        Sandbox s(11);
        s.setImpactSpeed(k);
        s.continueAfterImpact=true;
        const Totals start(s.bodies);
        std::array<Impact,9> hits{};
        double last=-1;
        int n=0;
        for (int i=0; i<2400; ++i) {
            s.advance(1./120);
            const Totals now(s.bodies);
            check(std::abs(now.mass-start.mass)<1.e-10 &&
                  length(now.p-start.p)<1.e-10 && length(now.l-start.l)<1.e-9, "meteor invariants");
            check(s.globalHeat==0 && s.bodies[0].id==0 && s.bodies[1].id==1, "local heating only");
            if (s.eventTime!=last) {
                check(n<9 && s.historyCount==n && s.eventTime-last>.5, "staggered events");
                check(s.localHeat>.2 && s.localHeat<.45 && s.craterSize<.11 &&
                      s.eventEnergy<.002 && s.eventEnergy>s.eventCost, "meteor energy");
                check(s.eventNormal.z>.5 && std::abs(length(s.eventNormal)-1)<1.e-9, "site");
                hits[n++]={s.eventNormal,s.eventTime,s.eventEnergy,s.localHeat,s.craterSize};
                last=s.eventTime;
                for(int j=0;j<s.historyCount;++j) {
                    const auto& a=s.history[j];
                    const auto& b=hits[n-2-j];
                    check(a.time==b.time && a.energy==b.energy && a.localHeat==b.localHeat &&
                          a.craterSize==b.craterSize && length(a.normal-b.normal)==0, "history");
                }
            }
            check(s.bodies.size()==size_t(11-n), "projectile captured exactly once");
            for(size_t j=2;j<s.bodies.size();++j) check(s.bodies[j].id==int(j)+n, "stone id");
        }
        check(n==9 && s.time>18 && s.bodies.size()==2, "meteor shower completion");
        std::cout<<"meteors k="<<k<<" n="<<n<<" first="<<hits.front().time
                 <<" last="<<hits.back().time<<'\n';
        s.reset(11);
        check(s.historyCount==0 && s.eventTime<0 && s.localHeat==0 && s.craterSize==0, "fresh history");
        for (size_t i=2; i<s.bodies.size(); ++i) s.bodies[i].v+=Vec3{0,20,0};
        s.advance(4);
        check(s.eventTime<0, "deflected stones miss the planet");
    }
}

void stellarExperiments() {
    Sandbox star(9);
    star.advance(2.99);
    check(star.eventTime<0 && star.bodies.size()==1 && star.bodies[0].type==1,"isolated star");
    star.advance(.02);
    check(std::abs(star.eventTime-3)<1.e-9 && star.bodies.size()==31 &&
          star.bodies[0].type==3 && star.eventEnergy>0, "supernova");
    std::cout<<"supernova t="<<star.eventTime<<" ejecta K="<<star.eventEnergy<<'\n';

    Sandbox s(10);
    double closest=13, time=0;
    for(int i=1;i<=3600;++i) {
        const Vec3 last=s.bodies[1].p;
        s.advance(1./120);
        const auto& b=s.bodies;
        check(b.size()==2 && length(b[1].p-last)<.04, "continuous orbit");
        const double d=length(b[1].p-b[0].p);
        if (d<closest) { closest=d; time=s.time; }
        check(d>b[0].radius+b[1].radius, "no stellar contact");
    }
    const double far=length(s.bodies[1].p-s.bodies[0].p);
    std::cout<<"eccentric orbit peri="<<closest<<" at t="<<time<<" apo="<<far<<'\n';
    check(std::abs(closest-2)<.001 && std::abs(time-15)<.02 &&
          std::abs(far-13)<.001 && s.time<1.e-8, "eccentric orbit extrema");
}

void scenes() {
    for (int scene : {0,3,4,5,6,7,8,9,11,12}) {
        Sandbox s(scene);
        const Totals start(s.bodies);
        const auto count = s.bodies.size();
        const auto first = s.bodies[0];
        double maxP = 0, maxM = 0, maxL = 0, peak = 0;
        for (int i = 1; i < (scene==3 ? 32 : 18)*60; ++i) {
            s.advance(1./60);
            check(!s.bodies.empty() && s.bodies.size() <= 32, "uniform capacity");
            std::array<bool,32> seen{};
            for (const auto& b : s.bodies) {
                check(b.id >= 0 && b.id < 32 && !seen[b.id], "stable unique identifiers");
                seen[b.id] = true;
                check(std::isfinite(length(b.p)+length(b.v)+b.radius+b.mass) &&
                      b.radius > 0 && b.mass > 0, "finite trajectories");
            }
            const Totals now(s.bodies);
            maxM = std::max(maxM,std::abs(now.mass-start.mass));
            maxP = std::max(maxP,length(now.p-start.p));
            maxL = std::max(maxL,length(now.l-start.l));
            peak = std::max(peak,s.disruption);
        }
        std::cout << "scene " << scene << " n=" << count << "->" << s.bodies.size()
                  << " max |dM|=" << maxM << " |dP|=" << maxP << " |dL|=" << maxL << '\n';
        check(maxM < 1e-11 && maxP < 1e-10, "mass and momentum");
        if (scene == 3 || scene == 5) check(s.bodies.size() < count, "accretion");
        if (scene == 4 || scene == 6 || scene == 8 || scene == 9)
            check(peak>.98 && s.bodies.size()>2 && s.eventTime>0 && s.eventEnergy>0, "ejecta");
        s.advance(1./60);
        check(s.time < 1e-8 && s.bodies.size() == count &&
              length(first.p - s.bodies[0].p) < 1e-8, "scenario restart");
    }
}
}

int main() {
    std::cout << std::setprecision(7);
    orbit();
    tree();
    encounter();
    disk();
    impacts();
    impactSweep();
    thermalResponse();
    meteorShower();
    stellarExperiments();
    scenes();
}
