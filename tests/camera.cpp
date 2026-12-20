// Run from repository root after building with native/{world,physics,catalog}.cpp and -lz.
#include "world.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <string>

namespace {
constexpr int width=1080, height=2340;
constexpr double dt=1./60, auPerPc=206264.80624709636;
void check(bool ok, const char* message) {
    if (!ok) {
        std::cerr << "FAIL " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

Vec3 read(const float* p) {return {p[0],p[1],p[2]};}
Frame tick(World& w, int n=1) {
    Frame f{};
    do {
        f=w.step(dt,width,height);
        check(f.counts[3]<=32 && std::isfinite(length(w.position())) &&
              std::isfinite(f.focus[3]) && f.focus[3]>0, "finite frame");
    } while (--n>0);
    return f;
}

void rotate(World& w) {
    w.scene(0);
    w.gesture(9); // freeze the encounter
    const auto initial=tick(w);
    w.gesture(6);
    check(tick(w).counts[2]!=initial.counts[2], "grid gesture");
    w.gesture(6);
    w.gesture(5,.02f,.02f); // empty sky
    check(w.anchor()==-1, "empty-space release");
    const Vec3 origin=w.position();
    double error=0;
    Frame f{};
    for(int i=0;i<10000;++i) {
        w.gesture(1,.061f,-.007f);
        w.gesture(4,.009f);
        f=tick(w);
        Vec3 x=read(f.right),y=read(f.up),z=read(f.forward);
        error=std::max({error,std::abs(length(x)-1),std::abs(length(y)-1),
                        std::abs(length(z)-1),length(cross(x,y)+z),
                        std::abs(dot(x,y)),std::abs(dot(y,z)),std::abs(dot(z,x))});
    }
    std::cout<<"rotation 10,000 frames max basis error="<<error<<'\n';
    check(error<3e-7 && length(origin-w.position())<1e-10, "free yaw/pitch/roll");
    check(length(read(f.forward)-read(initial.forward))>.1, "rotation changes view");
    w.gesture(2,.1f,.2f);
    tick(w,75);
    check(length(origin-w.position())>1, "free translation");
}

void formation(World& w) {
    w.scene(1);
    double epoch=w.epoch();
    w.gesture(12,1);
    Frame initial=tick(w);
    check(w.mode()==3 && w.anchor()==0 && initial.counts[3]==1,"formation shortcut");
    Frame final=tick(w,1650);
    check(final.counts[3]==9 && w.epoch()==epoch,"eight embryos and isolated ephemeris");
    w.gesture(9);
    auto paused=tick(w,90);
    check(paused.screen[2]==final.screen[2],"paused disk");
    w.gesture(10);
    check(tick(w).counts[3]==1 && w.mode()==3,"restart disk");
    w.gesture(12,-1);
    check(tick(w).state[0]==0 && w.anchor()==0,"tidal shortcut");
    std::cout<<"disk navigation: 8 visible cores, pause, reset, shortcuts, unchanged epoch\n";
}

void planet(World& w) {
    w.scene(1);
    const Frame f=tick(w);
    // Project the ephemeris position through the displayed view and tap the ray.
    constexpr int earth=3, moon=9;
    auto states=w.catalog.solar(w.epoch());
    check(states.size()>moon && states[earth].type==4 && states[moon].type==10, "catalog order");
    const Vec3 d=states[earth].p-w.position();
    const double depth=dot(d,read(f.forward));
    const float x=.5+.5*dot(d,read(f.right))*height/(depth*f.eye[3]*width);
    const float y=.5-.5*dot(d,read(f.up))/(depth*f.eye[3]);
    check(x>0 && y>0 && x<1 && y<1 && depth>0,"Earth visible");
    w.gesture(5,x,y);
    check(w.anchor()==earth, "ray picking Earth");
    tick(w,160);
    const double radius=states[earth].radius;
    const Vec3 initial=w.position()-w.catalog.solar(w.epoch())[earth].p;
    check(std::abs(length(initial)/radius-6)<1e-7, "dolly to Earth");
    const double start=w.epoch();
    w.gesture(8,3); // accelerate the ephemeris
    double drift=0;
    for(int i=0;i<2000;++i) {
        const Frame frame=tick(w);
        const Vec3 local=w.position()-w.catalog.solar(w.epoch())[earth].p;
        drift=std::max(drift,length(initial-local));
        check(length(read(frame.obj[earth].pos)+local)<radius*1.e-6,"camera-relative upload");
    }
    std::cout<<"Earth tracked for "<<w.epoch()-start<<" days, max |dr|="<<drift<<" AU\n";
    check(w.epoch()-start>365 && drift/radius<1e-7, "Earth locked through orbit");
    w.gesture(9);
    const double frozen=w.epoch();
    w.gesture(1,1.2f,.6f);
    w.gesture(4,.125f);
    auto pose=tick(w,120);
    const Vec3 offset=w.position()-w.catalog.solar(frozen)[earth].p;
    check(frozen==w.epoch() && length(offset-initial)>radius &&
          std::abs(length(offset)/radius-6)<1e-6, "paused orbit retains distance");
    w.gesture(11,.375f);
    check(std::abs(tick(w).obj[earth].info[2]-pose.obj[earth].info[2]-.375)<1e-5,
          "local body rotation");
    w.gesture(3,12);
    tick(w,120);
    double r=length(w.position()-w.catalog.solar(w.epoch())[earth].p)/radius;
    std::cout<<"surface approach r/R="<<r<<'\n';
    check(r>=1 && r<=1.001, "surface stop");
    w.gesture(10); // Earth
    w.gesture(10); // Moon
    tick(w,150);
    check(w.anchor()==moon, "lunar anchor");
    w.gesture(9);
    tick(w,60);
    const auto lunar=w.catalog.solar(w.epoch())[moon];
    check(std::abs(length(w.position()-lunar.p)/lunar.radius-6)<1e-6, "lunar tracking");
    const Vec3 eye=w.position();
    w.gesture(2,.01f,0);
    w.step(0,width,height);
    check(w.anchor()==-1 && length(eye-w.position())<1e-14, "no jump on release");
}

void scales(World& w) {
    w.scene(1);
    w.gesture(9);
    int transitions=0;
    double previous=length(w.position()), peak=0, maxRatio=0;
    // Zoom from solar distances into cosmological space and back, retaining
    // a single physical distance across AU/pc representation changes.
    for(float zoom : {-16.f, -16.f, 46.f}) {
        w.gesture(3,zoom);
        for(int i=0;i<300;++i) {
            int old=w.mode();
            Frame f=tick(w);
            double d=length(w.position())*(w.mode()==1?1:auPerPc);
            peak=std::max(peak,d);
            maxRatio=std::max({maxRatio,d/previous,previous/d});
            check(zoom<0?d>=previous*(1.-1e-10):d<=previous*(1.+1e-10), "monotone zoom");
            if(old!=w.mode()) {
                ++transitions;
                check(f.state[1] && w.anchor()==0, "mode change keeps solar target");
            }
            previous=d;
        }
    }
    std::cout<<"scale transitions="<<transitions<<" max distance="<<peak/auPerPc
             <<" pc, max adjacent ratio="<<maxRatio<<'\n';
    check(peak/auPerPc>1.e9 && transitions==2 && w.mode()==1 && maxRatio<1.23, "continuous scale");
    const auto sun=w.catalog.solar(w.epoch())[0];
    check(previous>=sun.radius && previous<sun.radius*1.001, "solar surface on return");
    w.scene(2);
    w.gesture(10);
    auto f=tick(w,240);
    auto& core=w.catalog.atlas.at(0);
    const Vec3 delta=core.p-w.position();
    std::cout<<"atlas target "<<core.name<<" d/R="<<length(delta)/core.radius<<'\n';
    check(w.anchor()==1000 && std::abs(length(delta)/core.radius-24)<1e-4 &&
          length(read(f.obj[0].pos)-delta)<core.radius*1e-4,"galactic-center precision");
}
}

int main(int argc, char** argv) {
    std::cout << std::setprecision(9);
    const std::string assets=argc>1?argv[1]:"app/src/main/assets";
    World world;
    world.load([&](const char* name) {
        std::ifstream data(assets+"/"+name,std::ios::binary);
        check(bool(data),"missing catalog asset");
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(data),{});
    });
    rotate(world);
    formation(world);
    planet(world);
    scales(world);
}
