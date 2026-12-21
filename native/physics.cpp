#include "physics.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <limits>

namespace physics {
namespace {
constexpr double goldenAngle = 2.399963229728653;
// Specific strength in energy/mass, relative heat capacity, cooling time.
struct Material { double strength, capacity, cooling; };
Material rock(int mode) {
    return mode==12 ? Material{.40,1.8,16.} : Material{.08,1.,11.};
}

void balance(std::vector<Body>& bodies) {
    Vec3 momentum{};
    double mass=0;
    for (const auto& b:bodies) {
        momentum+=b.v*b.mass;
        mass+=b.mass;
    }
    int id=0;
    for (auto& b:bodies) {
        b.v-=momentum/mass;
        b.id=id++;
    }
}

int octant(Vec3 p, Vec3 c) {
    return (p.x >= c.x) + 2 * (p.y >= c.y) + 4 * (p.z >= c.z);
}
double maxAbs(Vec3 p) {
    return std::max({std::abs(p.x), std::abs(p.y), std::abs(p.z)});
}

// Both force variation (crossing time) and free fall constrain the step.
// Return the common vector factor to apply pairwise, preserving momentum.
Vec3 kernel(Vec3 displacement, Vec3 relativeV, double masses,
            double eps, double& fastest) {
    const double inv2 = 1.0 / (dot(displacement, displacement) + eps * eps);
    const double inv3 = inv2 * std::sqrt(inv2);
    fastest = std::max({fastest, masses * inv3, dot(relativeV, relativeV) * inv2});
    return displacement * inv3;
}

Vec3 around(double angle) { return Vec3{std::cos(angle), 0, -std::sin(angle)}; }
Vec3 tangent(Vec3 p) { return Vec3{p.z, 0, -p.x}; }
Vec3 sphere(int i, int n) {
    const double y = 1 - (2 * i + 1.) / n;
    return around(goldenAngle * i) * std::sqrt(1 - y*y) + Vec3{0, y, 0};
}
} // namespace

int Solver::build(const std::vector<Body>& b, size_t first, size_t end,
                  Vec3 center, double half, int depth) {
    const int index = static_cast<int>(tree.size());
    tree.emplace_back();
    Node n{};
    n.first = first;
    n.end = end;
    n.center = center;
    n.half = half;
    std::array<size_t, 8> counts{};
    for (size_t k = first; k < end; ++k) {
        const Body& body = b[order[k]];
        n.mass += body.mass;
        n.com += body.p * body.mass;
        n.velocity += body.v * body.mass;
        ++counts[octant(body.p, center)];
    }
    n.com = n.com / n.mass;
    n.velocity = n.velocity / n.mass;

    // Bound recursion even when many particles coincide.
    if (end - first > 4 && depth < 32 && half > softening * 0.125) {
        n.leaf = false;
        std::array<size_t, 8> offset{};
        offset[0] = first;
        for (int k = 1; k < 8; ++k) offset[k] = offset[k-1] + counts[k-1];
        for (size_t k = first; k < end; ++k) {
            const auto id = order[k];
            scratch[offset[octant(b[id].p, center)]++] = id;
        }
        std::copy(scratch.begin() + first, scratch.begin() + end, order.begin() + first);
        for (int k = 0; k < 8; ++k) {
            if (counts[k] == 0) continue;
            const Vec3 delta{k & 1 ? 1. : -1., k & 2 ? 1. : -1., k & 4 ? 1. : -1.};
            n.children[k] = build(b, offset[k] - counts[k], offset[k],
                                  center + delta * (half * .5), half * .5, depth+1);
        }
    }
    tree[index] = n;
    return index;
}

void Solver::walk(int node, size_t i, const std::vector<Body>& b, Vec3& a,
                  double& fastest) const {
    const auto& n = tree[node];
    const Body& t = b[i];
    const Vec3 d = n.com - t.p;
    // Never accept a cell containing the target as a multipole.
    if (maxAbs(t.p - n.center) > n.half && 4*n.half*n.half < theta*theta*dot(d,d)) {
        a += kernel(d, n.velocity - t.v, n.mass+t.mass, softening, fastest) * n.mass;
    } else if (n.leaf) {
        for (size_t k = n.first; k < n.end; ++k) {
            if (order[k] == i) continue;
            const Body& s = b[order[k]];
            a += kernel(s.p - t.p, s.v - t.v, s.mass+t.mass, softening, fastest) * s.mass;
        }
    } else {
        for (int child : n.children) if (child) walk(child, i, b, a, fastest);
    }
}

double Solver::field(const std::vector<Body>& b, std::vector<Vec3>& a) {
    a.assign(b.size(), Vec3{});
    double fastest = 0;
    if (b.size() <= directLimit || theta <= 0 || b.size() < 2) {
        for (size_t i = 0; i < b.size(); ++i) {
            for (size_t j = i + 1; j < b.size(); ++j) {
                const Vec3 g = kernel(b[j].p - b[i].p, b[j].v - b[i].v,
                                      b[i].mass+b[j].mass, softening, fastest);
                a[i] += g * b[j].mass;
                a[j] -= g * b[i].mass;
            }
        }
    } else {
        Vec3 lo = b.front().p, hi = lo;
        for (const auto& body : b) {
            const Vec3 p = body.p;
            lo = {std::min(lo.x,p.x), std::min(lo.y,p.y), std::min(lo.z,p.z)};
            hi = {std::max(hi.x,p.x), std::max(hi.y,p.y), std::max(hi.z,p.z)};
        }
        order.resize(b.size());
        scratch.resize(b.size());
        std::iota(order.begin(), order.end(), size_t(0));
        tree.clear();
        build(b, 0, b.size(), (lo+hi)*.5, .500001*maxAbs(hi-lo), 0);
        Vec3 residual{};
        for (size_t i = 0; i < b.size(); ++i) {
            walk(0, i, b, a[i], fastest);
            residual += a[i] * b[i].mass;
        }
        // The monopole approximation is asymmetric. Remove common acceleration.
        for (auto& ai : a) ai -= residual / tree[0].mass;
    }
    return fastest > 0 ? std::min(maxStep, eta / std::sqrt(fastest)) : maxStep;
}

double Solver::step(std::vector<Body>& b, double requested) {
    if (!(requested > 0)) return 0;
    const double h = std::min(requested, field(b, acceleration));
    for (size_t i = 0; i < b.size(); ++i) {
        b[i].v += acceleration[i] * (h*.5);
        b[i].p += b[i].v * h;
    }
    field(b, acceleration);
    for (size_t i = 0; i < b.size(); ++i) b[i].v += acceleration[i] * (h*.5);
    return h;
}

double Solver::energy(const std::vector<Body>& b) const {
    double e = 0;
    for (size_t i = 0; i < b.size(); ++i) {
        e += .5 * b[i].mass * dot(b[i].v, b[i].v);
        for (size_t j = i+1; j < b.size(); ++j) {
            const Vec3 d = b[i].p - b[j].p;
            e -= b[i].mass * b[j].mass / std::sqrt(dot(d,d) + softening*softening);
        }
    }
    return e;
}

void Sandbox::reset(int scene) {
    mode = scene;
    time = disruption = 0;
    speedFactor = 1;
    eventTime = -1;
    eventEnergy = eventCost = 0;
    eventNormal = {};
    impactOffset=impactVelocity=targetOffset={};
    impactorRadius=impactorMass=targetRadius=0;
    fallback={};
    localHeat=globalHeat=craterSize=heatReservoir=0;
    history={};
    historyCount=0;
    bodies.clear();
    bodies.reserve(32);
    if (mode == 0) {
        // Parabolic encounter. Conserve specific angular momentum and match
        // the softened potential at the desired turning point.
        const Vec3 start{6,0,-6};
        const double r = length(start), peri = 1.9, mu = 32.18;
        const double vt = peri / r * std::sqrt(2 * mu / std::hypot(peri, gravity.softening));
        const double vr = std::sqrt(2 * mu / std::hypot(r, gravity.softening) - vt*vt);
        bodies.push_back({{}, {}, 32, 1, 0});
        bodies.push_back({start, tangent(start)*(vt/r) - start*(vr/r), .18, .85, 1, 1});
        return;
    }
    if (mode == 3) {
        // Put the eight dominant cores first. Keep their indices stable
        // when the lower-mass material on adjacent orbits is swept up.
        bodies.push_back({{}, {}, 16, .60, 1});
        struct Belt { double orbit, radius, mass; };
        constexpr Belt belts[] = {
            {1.72,.145,.00034}, {2.41,.182,.00067},
            {3.13,.198,.00085}, {3.92,.159,.00043},
            {4.86,.342,.00225}, {5.94,.410,.00386},
            {6.89,.361,.00260}, {7.72,.294,.00146}
        };
        auto omega = [&](double r) {
            return std::sqrt(16/std::pow(std::hypot(r, gravity.softening),3));
        };
        for (int j=0; j<4; ++j) {
            for (int i=0; i<8; ++i) {
                if (i>=6 && j==3) continue;
                const auto& belt = belts[i];
                const double fraction = j==0 ? .64 : (i>=6 ? .18 : .12);
                const double offset = belt.radius * (j==0 ? 0. : j==1 ? -.74 : j==2 ? .68 : -1.01);
                const double r = belt.orbit + offset;
                // A slight difference in mean motion drives conjunctions.
                // Only the initial phases are specified here.
                const double shear = std::abs(omega(r)-omega(belt.orbit));
                const double lead = j==1 ? 2.6+.57*i : j==2 ? 8.+1.05*i : 13.5+1.4*i;
                const double arc = j==0 ? 0. : (j==3 ? .92 : 1.22)*belt.radius/r + shear*lead;
                const double angle = i*goldenAngle + std::copysign(arc,offset);
                const Vec3 radial = around(angle);
                const double y = .013 * std::sin(i*1.8+j) * r;
                bodies.push_back({radial*r+Vec3{0,y,0}, tangent(radial)*(omega(r)*r),
                                  belt.mass*fraction, belt.radius*std::cbrt(fraction), 2});
            }
        }
    } else if (mode == 4) {
        for (double sign : {-1., 1.}) {
            bodies.push_back({Vec3{5,0,.38}*sign, Vec3{-1.12,0,.072}*sign, 7, 1.15, 1});
        }
    } else if (mode==6 || mode==8 || mode==11 || mode==12) {
        const Vec3 light{-20,0,16};
        const double mass = mode==12 ? 1.65 : 1.;
        const Vec3 orbit = normalized(tangent(-light))*std::sqrt((36+mass)/length(light));
        bodies.push_back({light, {}, 36, 1.8, 1});
        bodies.push_back({{}, orbit, mass, mode==12 ? 1.07 : 1., 2});
        if (mode==11) {
            seedMeteors();
        } else if (mode==6) {
            bodies.push_back({{-6,.22,.90}, orbit+Vec3{1.55,-.025,.060}, .23, .61, 2});
        } else {
            bodies.push_back({{-7,.18,.62}, orbit+Vec3{2.2,-.017,.040}, .012, .23, 2});
        }
    } else if (mode == 9) {
        bodies.push_back({{}, {}, 14, 1.75, 1});
    } else if (mode == 10) {
        // Turnaround radii in the same softened potential as the solver.
        constexpr double apo=13, peri=2, star=18.45, planet=.03;
        const auto potential = [&](double r) {
            return -(star+planet)/std::hypot(r,gravity.softening);
        };
        const double speed=std::sqrt(2*(potential(apo)-potential(peri)) /
                                     ((apo*apo)/(peri*peri)-1));
        const Vec3 radial=around(std::acos(-1.)-.2);
        bodies.push_back({{}, {}, star, .8, 1});
        bodies.push_back({radial*apo, tangent(radial)*speed, planet, .65, 2});
    } else if (mode == 5) {
        // A cold cloud resolves into accreting clumps. Gas shading is separate.
        bodies.push_back({{}, {}, 2.4, .55, 1});
        for (int i = 0; i < 31; ++i) {
            const double r = 2. + 5.*((i*13)%31)/30.;
            const Vec3 p = sphere(i,31)*r;
            bodies.push_back({p, tangent(p)*.067 - p*.054, .18, .24, 2});
        }
    } else if (mode == 7) {
        // Two softened cores with counter-rotating stellar populations.
        for (double sign : {-1., 1.}) {
            bodies.push_back({Vec3{5,0,0}*sign, Vec3{-.6,0,.32}*sign, 6, .45, 0});
        }
        for (int j = 0; j < 2; ++j) {
            const Body core = bodies[j];
            for (int i = 0; i < 15; ++i) {
                const double r = 1 + i*.14;
                const Vec3 radial = around(i * goldenAngle + j*1.1);
                const Vec3 v = tangent(radial) * ((j ? 1 : -1)*std::sqrt(6/r));
                bodies.push_back({core.p + radial*r + Vec3{0, .18*std::sin(i), 0},
                                  core.v + v, .016, .105, 1});
            }
        }
    }
    balance(bodies);
}

void Sandbox::seedMeteors() {
    // Shoot backwards from nominal contact in the star-planet potential.
    // This only sets initial conditions. The forward N-body solution chooses
    // whether, where and when each projectile actually makes contact.
    struct Shot { Vec3 radial; double arrival, radius, speed; };
    constexpr Shot shots[] = {
        {{-.36,.43,.83}, 1.00,.047,2.35}, {{.40,.12,.91}, 2.25,.060,2.56},
        {{-.57,-.28,.77},3.85,.041,2.83}, {{.03,.53,.85}, 5.05,.052,2.52},
        {{.14,-.27,.96}, 6.61,.043,2.45}, {{-.45,.02,.89},8.25,.063,2.32},
        {{.54,.52,.66},  9.77,.048,2.68}, {{.66,-.21,.72},11.5,.057,2.57},
        {{-.03,.11,.99},13.55,.050,2.72}
    };
    bodies.resize(2);
    Solver aiming;
    for (const auto& shot:shots) {
        std::vector<Body> path{bodies[0],bodies[1]};
        const double flight=shot.arrival/std::sqrt(speedFactor);
        auto integrate=[&]() {
            double dt=flight;
            while (dt>0) dt-=aiming.step(path,dt);
        };
        integrate();
        const Vec3 n=normalized(shot.radial);
        const Vec3 approach=normalized(-n*.72 + Vec3{n.x<0 ? .72 : -.72,-.55,0});
        path.push_back({path[1].p+n*(path[1].radius+shot.radius),
                        path[1].v+approach*(shot.speed*speedFactor), 0, shot.radius, 2});
        for (auto& b:path) b.v=-b.v;
        integrate();
        Body stone=path.back();
        stone.v=-stone.v;
        stone.mass=shot.radius*shot.radius*shot.radius;
        bodies.push_back(stone);
    }
}

void Sandbox::setImpactSpeed(double factor) {
    if (time!=0 || !std::isfinite(factor)) return;
    factor=std::clamp(factor,.8,1.35);
    if (mode==11) {
        if (speedFactor!=factor) {
            speedFactor=factor;
            seedMeteors();
            balance(bodies);
        }
        return;
    }
    if ((mode!=6 && mode!=8 && mode!=12) || bodies.size()!=3) return;
    const Vec3 impulse=(bodies[2].v-bodies[1].v)*(factor/speedFactor-1.);
    const double total=bodies[0].mass+bodies[1].mass+bodies[2].mass;
    bodies[2].v+=impulse;
    for (auto& b:bodies) b.v-=impulse*(bodies[2].mass/total);
    speedFactor=factor;
}

bool Sandbox::candidateMoon(size_t index) const {
    if ((mode!=6 && mode!=8 && mode!=12) || eventTime<0 || index<2 || index>=bodies.size()) return false;
    const auto& star=bodies[0];
    const auto& planet=bodies[1];
    const auto& fragment=bodies[index];
    const double r=length(fragment.p-planet.p);
    const double hill=length(planet.p-star.p)*std::cbrt(planet.mass/(3*star.mass));
    const Vec3 v=fragment.v-planet.v;
    const double potential=-(planet.mass+fragment.mass)/std::hypot(r,gravity.softening);
    return r<hill && .5*dot(v,v)+potential<0;
}

void Sandbox::stellarEjecta(const Body& parent) {
    eventTime = time;
    disruption = 1;
    const double shellMass = parent.mass / 7;
    Body remnant = parent;
    remnant.mass -= shellMass;
    remnant.type = 3;
    remnant.radius = .44;
    bodies.clear();
    bodies.push_back(remnant);
    const double launch = 1.9;
    const double escape = std::sqrt(2*parent.mass / launch);
    int id = 2;
    for (int i = 0; i < 15; ++i) {
        // Paired ejecta keep the center of mass and total momentum exactly.
        // Phenomenological energy injection, not a nuclear burn model.
        const double velocity = escape * (1.04 + .16 * std::sin(2.*i));
        if (mode==9) eventEnergy+=.5*(shellMass/15.)*velocity*velocity;
        const Vec3 direction = sphere(i,30);
        for (double sign : {-1., 1.}) {
            bodies.push_back({parent.p + direction*(sign*launch),
                              parent.v + direction*(sign*velocity),
                              shellMass/30., .095, 2, id++});
        }
    }
}

void Sandbox::planetaryEjecta(const Body& parent) {
    // A gravity-scaled mass yield. The angular and speed distribution models
    // the unresolved shock. After launch, every clump evolves under gravity.
    eventTime=time;
    disruption=1;
    constexpr int n=18;
    const double yield=.135*rock(8).strength/rock(mode).strength;
    const double mass=std::min(.08*parent.mass, yield*eventEnergy*parent.radius/parent.mass);
    const double dm=mass/n;
    const Vec3 normal=eventNormal;
    const Vec3 pole=normalized(parent.spin);
    const Vec3 tangentAtSite=normalized(cross(pole,normal));
    Body remnant=parent;
    remnant.mass-=mass;
    remnant.radius*=std::cbrt(remnant.mass/parent.mass);
    bodies.resize(2);
    Vec3 weightedP{}, weightedV{};
    for (int i=0; i<n; ++i) {
        const double c=1-(i+.5)/n, azimuth=goldenAngle*i;
        const Vec3 ray=normal*c+(tangentAtSite*std::cos(azimuth)+pole*std::sin(azimuth))
                              *std::sqrt(1-c*c);
        const double r=remnant.radius*(i%3==0 ? 1.48 : 1.24);
        const double circular=std::sqrt(remnant.mass/r);
        const Vec3 along=normalized(cross(pole,ray));
        Vec3 dv;
        if (i%3==0) dv=(along*1.04+ray*.08)*circular;
        if (i%3==1) dv=(along*.25+ray*.53)*circular;
        if (i%3==2) dv=(along*.48+ray*(1.47+.018*i))*circular;
        const Vec3 dp=ray*r;
        weightedP+=dp*dm;
        weightedV+=dv*dm;
        remnant.spin-=cross(dp,dv)*dm;
        // External launch work plus translational kinetic energy in COM frame.
        eventCost+=dm*(.5*dot(dv,dv)+remnant.mass*(1/remnant.radius-1/r));
        bodies.push_back({parent.p+dp, parent.v+dv, dm,
                          parent.radius*std::cbrt(dm/parent.mass), 2, i+3});
    }
    // Recoil exactly cancels linear and angular momentum of asymmetric ejecta.
    remnant.p-=weightedP/remnant.mass;
    remnant.v-=weightedV/remnant.mass;
    remnant.spin-=cross(weightedP,weightedV)/remnant.mass;
    eventCost+=.5*dot(weightedV,weightedV)/remnant.mass;
    eventCost+=dot(remnant.spin,remnant.spin)/(.8*remnant.mass*remnant.radius*remnant.radius);
    bodies[1]=remnant;
}

void Sandbox::cool(double dt) {
    if (heatReservoir<=0) return;
    heatReservoir*=std::exp(-dt/rock(mode).cooling);
    // Below the emission threshold the planet only shows local flashes.
    globalHeat=-std::expm1(-12.*std::max(0.,heatReservoir-.095));
}

void Sandbox::registerImpact(const Body& target, const Body& projectile, const Body& merged) {
    if (eventTime>=0) {
        historyCount=std::min(historyCount+1,int(history.size()));
        for (int k=historyCount-1; k>0; --k) history[k]=history[k-1];
        history[0]={eventNormal,eventTime,eventEnergy,localHeat,craterSize};
    }
    eventNormal=normalized(projectile.p-target.p);
    const Vec3 dv=projectile.v-target.v;
    eventEnergy=.5*(target.mass*projectile.mass/merged.mass)*dot(dv,dv);
    eventCost=0;
    eventTime=time;
    if (mode==11) {
        // These small impacts stick. Account for the additional spin energy.
        auto rotation=[](const Body& b) {
            return dot(b.spin,b.spin)/(.8*b.mass*b.radius*b.radius);
        };
        eventCost=std::max(0.,rotation(merged)-rotation(target));
    } else {
        planetaryEjecta(merged);
    }
    const Body& remnant=mode==11?merged:bodies[1];
    impactOffset=projectile.p-remnant.p;
    targetOffset=target.p-remnant.p;
    impactVelocity=projectile.v-remnant.v;
    impactorRadius=projectile.radius;
    impactorMass=projectile.mass;
    targetRadius=target.radius;
    const Material material=rock(mode);
    const double binding=.6*target.mass*target.mass/target.radius;
    const double resistance=binding+material.strength*target.mass;
    const double incidence=dot(eventNormal,normalized(dv));
    const double deposited=std::max(0.,eventEnergy-eventCost)*(.45+.55*incidence*incidence);
    const double severity=deposited/resistance;
    const double dose=severity/material.capacity;
    localHeat=-std::expm1(-2.2*std::pow(dose,.23));
    craterSize=std::min(.70,.58*std::pow(dose,.27));
    heatReservoir+=dose;
    cool(0);
    if (mode==11) disruption=localHeat;
}

void Sandbox::resolveContacts() {
    // Only the local CPU set (<=32) can merge; render tracers carry no mass.
    for (size_t i = 0; i < bodies.size(); ++i) {
        for (size_t j = i+1; j < bodies.size();) {
            const Body a = bodies[i], b = bodies[j];
            const Vec3 d = a.p - b.p;
            const double reach = a.radius + b.radius;
            if (dot(d,d) > reach * reach) {
                ++j;
                continue;
            }
            Body merged = a.mass >= b.mass ? a : b;
            merged.mass = a.mass + b.mass;
            merged.p = (a.p*a.mass + b.p*b.mass) / merged.mass;
            merged.v = (a.v*a.mass + b.v*b.mass) / merged.mass;
            merged.spin = a.spin + b.spin + cross(d, a.v-b.v)*(a.mass*b.mass/merged.mass);
            if (merged.type == 0) {
                merged.radius *= merged.mass / std::max(a.mass,b.mass);
            } else {
                merged.radius = std::cbrt(a.radius*a.radius*a.radius + b.radius*b.radius*b.radius);
            }
            if (eventTime<0 && mode==4) {
                eventNormal=normalized(b.p-a.p);
                eventEnergy=.5*(a.mass*b.mass/merged.mass)*dot(a.v-b.v,a.v-b.v);
                stellarEjecta(merged);
                return;
            }
            if (a.id==1 && (mode==11 || (eventTime<0 && (mode==6 || mode==8 || mode==12)))) {
                registerImpact(a,b,merged);
                if (mode!=11) return;
            }
            if(a.id==1 && b.id>=3 && eventTime>=0 && (mode==6||mode==8||mode==12)){
                // Compression of the inelastic collision can relight a plume.
                // These samples do not add mass, energy or an extra impulse.
                double kinetic=.5*(a.mass*b.mass/merged.mass)*dot(a.v-b.v,a.v-b.v);
                std::move_backward(fallback.begin(),fallback.end()-1,fallback.end());
                fallback[0]={normalized(b.p-a.p),time,kinetic,
                             -std::expm1(-kinetic*500),b.radius};
            }
            bodies[i] = merged;
            bodies.erase(bodies.begin()+j);
            j = i+1;
        }
    }
}

void Sandbox::advance(double dt) {
    if (!(dt > 0) || !std::isfinite(dt) || bodies.empty()) return;
    const double cycle = continueAfterImpact&&(mode==6||mode==8||mode==11||mode==12) ?
                         std::numeric_limits<double>::infinity() : mode==3 ? 32. : mode==10 ? 30. : 18.;
    if (dt >= cycle && mode!=10) dt = std::fmod(dt, cycle);
    while (dt > 0) {
        const double boundary = mode==9 && eventTime<0 ? 3. : cycle;
        const double h = gravity.step(bodies, std::min(dt, boundary-time));
        time += h;
        dt -= h;
        if (mode == 0) {
            // Radial eigenvalue of the Jacobian of softened point gravity.
            // Only strain beyond the stellar self-gravity scale strips mass.
            const auto& hole = bodies[0];
            const auto& star = bodies[1];
            const Vec3 d = star.p - hole.p;
            const double rr = dot(d,d), ee = gravity.softening*gravity.softening;
            const double tide = hole.mass * (2*rr-ee) / std::pow(rr+ee, 2.5);
            const double binding = star.mass / std::pow(star.radius, 3);
            const double rate = std::sqrt(std::max(0., tide - binding));
            disruption += (1-disruption) * -std::expm1(-h*rate);
        } else {
            disruption *= std::exp(-.5*h);
            cool(h);
            if (mode==9 && eventTime<0 && time>=3.-1e-10) {
                const Body star=bodies.front();
                eventNormal={0,0,1};
                stellarEjecta(star);
            } else resolveContacts();
        }
        if (time >= cycle - 1e-10) {
            // Keep apsidal precession continuous across the eccentric orbit.
            if (mode==10) {
                time=0;
                continue;
            }
            const double factor=speedFactor;
            reset(mode);
            setImpactSpeed(factor);
        }
    }
}
} // namespace physics
