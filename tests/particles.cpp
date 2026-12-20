// Linux Vulkan integration test. Exercise the application's actual compute pipelines.
#include "frame.hpp"
#include "renderer.hpp"
#include "physics.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
void check(bool result,const char* message) {
    if (!result) throw std::runtime_error(message);
}
struct Stats {
    size_t alive=0, captured=0;
    double rms=0., temperature=0.;
    explicit Stats(const std::vector<float>& buffer) {
        Vec3 centre{};
        double sum2=0.;
        for (size_t i=0; i<buffer.size(); i+=8) {
            for (int k=0; k<8; ++k)
                check(std::isfinite(buffer.at(i+k)),"Non-finite state");
            if (i%16) continue; // odd index: equilibrium disk
            if (buffer[i+7]<0.) { ++captured; continue; }
            check(buffer[i+7]>0.,"Uninitialized sample");
            Vec3 p{buffer[i],buffer[i+1],buffer[i+2]};
            check(dot(p,p)>=1.,"Escaped absorbing boundary");
            centre+=p;
            sum2+=dot(p,p);
            temperature+=buffer[i+3];
            ++alive;
        }
        check(alive>0,"No donor samples left");
        centre=centre/double(alive);
        rms=std::sqrt(std::max(0.,sum2/double(alive)-dot(centre,centre)));
        temperature/=double(alive);
    }
};
void put(float* dst,Vec3 v) { dst[0]=v.x;dst[1]=v.y;dst[2]=v.z; }
}

int main(int argc,char** argv) try {
    check(argc>=2,"usage: particles-test shader_directory [sample_count]");
    const uint32_t n=argc>2?std::stoul(argv[2]):10000u;
    check(n>=10000 && n<=1048576,"Unsupported test size");
    auto reader=[&](const char* file){
        std::string path=std::string(file).ends_with(".spv")?argv[1]:"app/src/main/assets";
        std::ifstream data(path+"/"+file,std::ios::binary);
        check(bool(data),"Missing shader or texture");
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(data),{});
    };
    Renderer r(nullptr,reader,96,96);
    std::cout<<r.deviceName()<<" n="<<n<<'\n';
    physics::Sandbox sandbox;
    Frame f{};
    f.eye[2]=24; f.eye[3]=.58f;
    f.forward[2]=-1; f.right[0]=1; f.up[1]=1;
    f.counts[0]=n; f.counts[3]=2;
    f.focus[3]=24; f.params[1]=1; f.params[2]=1;
    auto run=[&](double dt,bool reset){
        sandbox.advance(dt);
        f.state[1]=reset;
        f.screen[2]=sandbox.time; f.screen[3]=dt;
        f.params[0]=sandbox.disruption;
        for (int j=0; j<2; ++j) {
            const auto& b=sandbox.bodies.at(j);
            auto& o=f.obj[j];
            put(o.pos,b.p-Vec3{0,0,24}); put(o.vel,b.v);
            o.pos[3]=b.radius;
            o.info[0]=b.type; o.info[1]=b.mass;
        }
        check(r.draw(f),"Draw failed");
    };
    run(0.,true);
    const auto initial=r.readParticles(n);
    const Stats base(initial);
    check(base.rms>.4 && base.rms<.8,"Invalid donor radius");
    size_t absorbed=0;
    double maxHeat=0.;
    for (int i=1;i<=240;++i) {
        run(1./30,false);
        if (i%30) continue;
        auto buffer=r.readParticles(n);
        Stats s(buffer);
        check(s.captured>=absorbed,"Captured material reappeared");
        absorbed=s.captured;
        maxHeat=std::max(maxHeat,s.temperature);
        std::cout<<i/30<<"s rms="<<s.rms<<" T="<<s.temperature<<" captured="<<absorbed<<'\n';
        if (i==120) {
            run(0.,false);
            check(buffer==r.readParticles(n),"Pause changed GPU state");
        }
        if (i==240) check(s.rms>4*base.rms,"No tidal spreading");
    }
    check(maxHeat>base.temperature,"No heating");
    check(absorbed>0,"No inward mass flux");
    sandbox.reset(0);
    run(0.,true);
    check(initial==r.readParticles(n),"Reset is not deterministic");
    std::cout<<"PASS\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"FAIL "<<e.what()<<'\n';
    return 1;
}
