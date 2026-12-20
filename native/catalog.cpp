#include "catalog.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <zlib.h>

namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error("Invalid catalog.bin");
}
struct Cursor {
    const uint8_t *p, *end;

    void copy(void* dst, size_t bytes) {
        check(bytes <= size_t(end-p));
        if (bytes) std::memcpy(dst, p, bytes);
        p += bytes;
    }
    template<class T> T get() {
        static_assert(std::is_trivially_copyable_v<T>);
        T v;
        copy(&v, sizeof v);
        return v;
    }
    template<class T> void read(std::vector<T>& v, size_t n) {
        static_assert(std::is_trivially_copyable_v<T>);
        check(n <= size_t(end-p)/sizeof(T));
        v.resize(n);
        copy(v.data(), n*sizeof(T));
    }
    std::string text() {
        std::string value(get<uint8_t>(), '\0');
        copy(value.data(), value.size());
        return value;
    }
};
Vec3 point(const Star& s) { return {s.x,s.y,s.z}; }
}

void Catalog::load(Reader readAsset) {
    static_assert(sizeof(Vec3)==24 && sizeof(Star)==32 && sizeof(Photometry)==24);
    std::vector<uint8_t> raw;
    {
        auto src = readAsset("catalog.bin");
        check(src.size()>8 && std::memcmp(src.data(),"SPC1",4)==0);
        uint32_t expected;
        std::memcpy(&expected, src.data()+4, 4);
        check(expected > 0 && expected <= (64u<<20));
        uLongf size = expected;
        raw.resize(size);
        check(uncompress(raw.data(), &size, src.data()+8, src.size()-8)==Z_OK);
        check(size==expected);
    }
    Cursor c{raw.data(), raw.data()+raw.size()};
    segments.resize(15);
    for (auto& seg : segments) {
        seg.start = c.get<double>();
        seg.step = c.get<double>();
        seg.count = c.get<uint32_t>();
        seg.coeffs = c.get<uint32_t>();
        check(seg.count>1 && seg.count<100000 && seg.step>0 && seg.coeffs<64);
        c.read(seg.data, size_t(seg.count)*3*(seg.coeffs ? seg.coeffs : 2));
    }
    system.resize(14);
    for (size_t i=0; i<system.size(); ++i) {
        auto& body = system[i];
        body.name = c.text();
        body.radius = c.get<double>();
        body.mass = c.get<double>();
        body.type = std::min(11,int(i)+1);
        body.origin = Provenance::Ephemeris;
    }
    system[0].kelvin = 5772;
    auto n = c.get<uint32_t>();
    check(n<=65536);
    atlas.resize(n);
    for (auto& body : atlas) {
        body.name = c.text();
        body.type = int(c.get<uint32_t>());
        body.p = c.get<Vec3>();
        body.radius = c.get<double>();
        body.mass = c.get<double>();
        body.kelvin = c.get<double>();
        if (body.type==1 && !body.radius) {
            // Only a visual estimate for missing radii; never change known values.
            body.origin = Provenance::Estimated;
            body.radius = 2.25461e-8*std::pow(body.mass ? body.mass/1.98847e30 : 1., .8);
        }
    }
    n = c.get<uint32_t>();
    check(n<=65536);
    orbits.resize(n);
    for (auto& orbit : orbits) {
        auto& body = orbit.body;
        body.name = c.text();
        orbit.host = c.get<uint32_t>();
        check(orbit.host<atlas.size());
        body.hostIndex = orbit.host;
        body.host = atlas[orbit.host].name;
        body.radius = c.get<double>();
        body.mass = c.get<double>();
        orbit.axis = c.get<double>();
        orbit.period = c.get<double>();
        body.type = 12;
        body.origin = Provenance::Estimated;
    }
    gaiaCount = c.get<uint32_t>();
    n = c.get<uint32_t>();
    check(n<=200000 && gaiaCount<=n);
    c.read(ids, n);
    c.read(stars, n);
    c.read(gaia, gaiaCount);
    check(c.p==c.end);
    raw.clear();
    raw.shrink_to_fit();

    // The older, circular-only package does not contain this optional file.
    std::vector<uint8_t> extra;
    try { extra = readAsset("orbits.bin"); } catch (const std::runtime_error&) {}
    Cursor elements{extra.data(), extra.data()};
    if (!extra.empty()) {
        elements.end+=extra.size();
        check(elements.get<uint32_t>()==0x3142524f && elements.get<uint32_t>()==orbits.size());
    }
    for (auto& orbit : orbits) {
        auto& host=atlas[orbit.host];
        auto& body=orbit.body;
        double& a=orbit.axis;
        double& period=orbit.period;
        constexpr double au=4.84813681109536e-6, tau=6.283185307179586, epoch=2461041.5;
        double m=host.mass/1.98847e30;
        if (!a && period && m) a=au*std::cbrt(m*period*period/(365.25*365.25));
        if (!period && a && m) period=365.25*std::sqrt(std::pow(a/au,3)/m);
        if (!body.radius && body.mass>0)
            body.radius=2.06475e-10*std::min(11.2,std::pow(body.mass/5.9722e24,.35));
        orbit.rate=period>0 ? tau/period : 0.;
        orbit.e=orbit.phase=0;
        orbit.pericenter={1,0,0};
        orbit.transverse={0,0,-1};
        if (extra.empty()) continue;
        check(elements.text()==body.name);
        auto field=[&](double fallback){
            double value=elements.get<double>();
            return std::isfinite(value)?value:fallback;
        };
        double e=orbit.e=field(0);
        check(e>=0 && e<1);
        double w=field(0)*tau/360;
        double tp=field(0), inc=field(90)*tau/360, transit=field(0);
        if (tp) orbit.phase=orbit.rate*(epoch-tp);
        else if (transit) {
            // Inferior conjunction approximation for a near edge-on orbit.
            double f=tau/4-w;
            double E=std::atan2(std::sqrt(1-e*e)*std::sin(f),e+std::cos(f));
            orbit.phase=E-e*std::sin(E)+orbit.rate*(epoch-transit);
        }
        // Adopt the same sky-plane node per system when it is unmeasured.
        Vec3 los=-normalized(host.p), node=normalized(cross(los,Vec3{0,1,0}));
        Vec3 other=std::cos(inc)*cross(los,node)+std::sin(inc)*los;
        orbit.pericenter=std::cos(w)*node+std::sin(w)*other;
        orbit.transverse=std::sqrt(1-e*e)*(std::cos(w)*other-std::sin(w)*node);
    }

    indices.resize(n);
    std::iota(indices.begin(),indices.end(),0);
    tree.clear();
    subdivide(0, int(gaiaCount), 0);
    cosmicNode = int(tree.size());
    subdivide(int(gaiaCount), int(n), 0);
}

// DE440s stores Chebyshev coefficients for each coordinate on equal time
// intervals. Use the derivative of the same series for a consistent velocity.
std::pair<Vec3,Vec3> Catalog::Segment::sample(double days) const {
    double f = (days-start)/step;
    uint32_t j = std::min(uint32_t(std::max(0.,f)), count-(coeffs ? 1 : 2));
    const double* a = data.data() + j*3*(coeffs ? coeffs : 2);
    auto coeff = [a](int i){ return Vec3{a[i*3], a[i*3+1], a[i*3+2]}; };
    double u=f-j;
    if (coeffs) {
        double x = 2*u-1;
        Vec3 p = coeff(0), v{};
        double prev=1, t=x, dp=0, dt=1;
        for (uint32_t k=1; k<coeffs; ++k) {
            p += coeff(k)*t;
            v += coeff(k)*dt;
            double next = 2*x*t-prev, dn = 2*(t+x*dt)-dp;
            prev=t; t=next; dp=dt; dt=dn;
        }
        return {p,v*(2/step)};
    }
    // Ceres, Vesta and Halley use cubic Hermite interpolation of Horizons vectors.
    Vec3 p0=coeff(0), m0=coeff(1)*step, p1=coeff(2), m1=coeff(3)*step;
    Vec3 delta=p1-p0, b=3*delta-2*m0-m1, c=m0+m1-2*delta;
    return {p0+u*(m0+u*(b+u*c)), (m0+u*(2*b+3*u*c))/step};
}

std::vector<BodyData> Catalog::solar(double days) const {
    if (segments.empty()) return {};
    days=std::isfinite(days) ? std::clamp(days,-9497.,9131.) : 0.;
    auto bodies=system;
    auto [sun,sv] = segments[9].sample(days);
    for (int i=1; i<=9; ++i) {
        auto [p,v]=segments[i-1].sample(days);
        auto& body = bodies[i==9 ? 10 : i];
        body.p=p-sun;
        body.velocity=v-sv;
    }
    auto [moon,mv] = segments[10].sample(days);
    auto [earth,ev] = segments[11].sample(days);
    bodies[9].p=bodies[3].p+moon;
    bodies[9].velocity=bodies[3].velocity+mv;
    bodies[3].p+=earth;
    bodies[3].velocity+=ev;
    for (int i=11; i<=13; ++i) {
        auto [p,v]=segments[i+1].sample(days);
        bodies[i].p=p;
        bodies[i].velocity=v;
    }
    return bodies;
}

std::vector<BodyData> Catalog::exoplanets(double days) const {
    std::vector<BodyData> result;
    result.reserve(orbits.size());
    for (const auto& orbit : orbits) {
        if (orbit.axis<=0 || orbit.period<=0 || orbit.body.radius<=0) continue;
        BodyData body=orbit.body;
        constexpr double tau=6.283185307179586;
        const double e=orbit.e, M=std::remainder(orbit.phase+days*orbit.rate,tau);
        double E=e<.8?M:std::copysign(tau*.5,M);
        for (int i=0; i<14; ++i) {
            double change=(E-e*std::sin(E)-M)/(1-e*std::cos(E));
            E-=change;
            if (std::abs(change)<1.e-12) break;
        }
        const double x=std::cos(E), y=std::sin(E);
        body.p=atlas[orbit.host].p+orbit.axis*((x-e)*orbit.pericenter+y*orbit.transverse);
        body.velocity=(orbit.axis*orbit.rate/(1-e*x))*(x*orbit.transverse-y*orbit.pericenter);
        result.push_back(std::move(body));
    }
    return result;
}

void Catalog::subdivide(int begin,int end,int depth) {
    if (begin>=end) return;
    Vec3 lo=point(stars[indices[begin]]), hi=lo;
    for (int i=begin+1; i<end; ++i) {
        auto p=point(stars[indices[i]]);
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    Vec3 mid=(lo+hi)*.5;
    int root=int(tree.size());
    tree.push_back({mid,length(hi-lo)*.5,begin,end,root+1});
    if (end-begin<=32 || depth>=16 || !tree.back().radius) return;
    // In-place partitioning keeps the GPU buffer and star identifiers stable.
    auto split=[&](int i,int j, auto predicate) {
        return int(std::partition(indices.begin()+i,indices.begin()+j,
                   [&](int k){ return predicate(stars[k]); })-indices.begin());
    };
    int x=split(begin,end,[&](const Star& s){return s.x<mid.x;});
    for (int i=0;i<2;++i) {
        int a=i?x:begin,b=i?end:x;
        int y=split(a,b,[&](const Star& s){return s.y<mid.y;});
        for (int j=0;j<2;++j) {
            int c=j?y:a,d=j?b:y;
            int z=split(c,d,[&](const Star& s){return s.z<mid.z;});
            subdivide(c,z,depth+1);
            subdivide(z,d,depth+1);
        }
    }
    tree[root].next=int(tree.size());
}

int Catalog::pickStar(Vec3 eyePc,Vec3 direction,double angle,bool cosmic) const {
    Vec3 dir=normalized(direction);
    if (!length(dir) || angle<=0.) return -1;
    double best=std::min(angle,1.57);
    int id=-1;
    int end=cosmic?int(tree.size()):cosmicNode;
    for (int node=cosmic?cosmicNode:0;node<end;) {
        auto& cell=tree[node];
        Vec3 delta=cell.center-eyePc;
        double along=dot(delta,dir);
        double perp=length(cross(delta,dir));
        if (along < -cell.radius || perp*std::cos(best)-along*std::sin(best)>cell.radius) {
            node=cell.next;
            continue;
        }
        if (++node!=cell.next) continue;
        for (int i=cell.begin;i<cell.end;++i) {
            Vec3 offset=point(stars[indices[i]])-eyePc;
            double t=dot(offset,dir);
            if (t<=0) continue;
            double separation=std::atan2(length(cross(offset,dir)),t);
            if (separation<best) { id=indices[i]; best=separation; }
        }
    }
    return id;
}
