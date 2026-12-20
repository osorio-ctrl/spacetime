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

void scenes() {
    for (int scene : {0,3,4,5,6,7}) {
        Sandbox s(scene);
        const Totals start(s.bodies);
        const auto count = s.bodies.size();
        const auto first = s.bodies[0];
        double maxP = 0, maxM = 0, maxL = 0, peak = 0;
        for (int i = 1; i < 1080; ++i) {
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
        if (scene == 4 || scene == 6) check(peak > .98 && s.bodies.size() > 2, "ejecta");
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
    scenes();
}
