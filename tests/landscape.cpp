// g++ -std=c++20 -O3 -Inative tests/landscape.cpp -o build/landscape
#include "landscape.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace {
constexpr int n=Landscape::N;
using Grid=float[n*n][4];
Grid mainGrid,extra,reference;
void check(bool ok,const char* message) {
    if (!ok) {
        std::fprintf(stderr,"FAIL %s\n",message);
        std::exit(1);
    }
}
constexpr int cell(int x,int z) {return ((z+95)/2)*n+(x+95)/2;}
void balanceAndWind() {
    Landscape a;
    a.wind(0,0);
    a.reset(3);
    a.advance(.5);
    a.pack(mainGrid);
    float residual=0;
    for (auto& v:mainGrid) residual=std::max(residual,std::hypot(v[2],v[3]));
    std::printf("lake at rest max speed %.7g m/s\n",residual);
    check(residual<.00001f,"well-balanced lake");
    for(float sign:{-1.f,1.f}) {
        a.reset(4);
        a.wind(50*sign,50*sign);
        a.advance(.8);
        a.pack(mainGrid);
        const auto& c=mainGrid[cell(31,-3)];
        check(c[2]*sign>.0004 && c[3]*sign<-.0004,"east and north wind components");
    }
}
void deterministic() {
    Landscape a;
    a.reset(3);
    a.advance(4.);
    a.pack(reference);
    a.reset(3);
    for (int i=0;i<480;++i) a.advance(1./120);
    a.pack(mainGrid);
    check(std::memcmp(reference,mainGrid,sizeof(reference))==0,"fixed steps across frame rates");
}

void scenario(int scene) {
    Landscape a;
    a.reset(scene);
    const double water=a.waterVolume(), solids=a.solidVolume();
    a.pack(reference);
    double waterError=0,solidError=0,crest=0;
    float maxFoam=0,maxTurbidity=0,erosion=0,deposition=0;
    float dropFoam=0,crestHeight=0,rockDepth=0,rockCurrent=0;
    int shore=-95,wetAfterFlood=0;
    std::vector<double> cost;
    cost.reserve(1800);
    using Clock=std::chrono::steady_clock;
    for(int step=1;step<=1800;++step) {
        const auto t=Clock::now();
        a.advance(.02);
        a.pack(mainGrid);
        a.packExtra(extra);
        cost.push_back(std::chrono::duration<double,std::micro>(Clock::now()-t).count());
        if(step%10!=0) continue;
        waterError=std::max(waterError,std::abs(a.waterVolume()-water-a.waterInput()));
        solidError=std::max(solidError,std::abs(a.solidVolume()-solids-a.solidsInput()));
        if (scene==2 && step==400) crest=a.flowSouth(38);
        for(int k=0;k<n*n;++k) {
            const auto& p=mainGrid[k];
            const auto& e=extra[k];
            const int x=2*(k%n)-95,z=2*(k/n)-95;
            for (int c=0;c<4;++c) check(std::isfinite(p[c]+e[c]),"finite data");
            check(p[1]>=0 && std::hypot(p[2],p[3])<16.01,"nonnegative depth and bounded speeds");
            for(int c=0;c<3;++c) check(e[c]>=0 && e[c]<=1,"visual tracers");
            maxFoam=std::max(maxFoam,e[0]);
            maxTurbidity=std::max(maxTurbidity,e[2]);
            erosion=std::min(erosion,e[3]);
            deposition=std::max(deposition,e[3]);
            if (scene==1) {
                if(k==cell(-19,-11)) rockDepth=std::max(rockDepth,p[1]);
                if(std::abs(x+19)<=9 && std::abs(z+11)<=7)
                    rockCurrent=std::max(rockCurrent,std::abs(p[2]));
            } else if (scene==2 && std::abs(x)<8 && z==-17)
                dropFoam=std::max(dropFoam,e[0]);
            else if (scene==3 && std::abs(x)<20) {
                if(z>=15 && p[1]>.05 && reference[k][1]==0) shore=std::max(shore,z);
                if(z>=15 && p[1]<.001 && e[1]>.1 && reference[k][1]==0) ++wetAfterFlood;
            } else if (scene==4 && step<=50) check(std::abs(e[3])<.001,"slope before failure");
            if(p[1]>.05) crestHeight=std::max(crestHeight,p[0]+p[1]);
        }
    }
    std::sort(cost.begin(),cost.end());
    std::printf("scene %d errors water=%.6g solids=%.6g m3, bed %.3f..%.3f m, foam %.3f, "
                "turbidity %.3f, p50/p95 %.1f/%.1f us\n",scene,waterError,solidError,
                erosion,deposition,maxFoam,maxTurbidity,cost[900],cost[1710]);
    check(waterError/water<5.e-7 && solidError/solids<5.e-7,"control-volume accounting");
    check(maxFoam>.3 && maxTurbidity>.1 && erosion<-.001 && deposition>.001,"tracer and bed activity");
    if (scene==1) {
        std::printf("rock depth %.4f m, surrounding max lateral speed %.3f m/s\n",rockDepth,rockCurrent);
        check(rockDepth<.001 && rockCurrent>.15,"coastal rock exclusion and deflection");
    }
    if (scene==2) {
        std::printf("waterfall t8 south flux %.3f m3/s, peak receiving foam %.3f\n",crest,dropFoam);
        check(crest>10 && crest<120 && dropFoam>.60 && crestHeight>11,"waterfall discharge");
    }
    if (scene==3) {
        std::printf("tsunami front z=%d m, peak surface %.3f m\n",shore,crestHeight);
        check(shore>=31 && wetAfterFlood>0 && deposition>5,"uplift, inundation and recession");
    }
    if (scene==4) {
        check(erosion<-7 && deposition>4 && crestHeight>1,"debris release into lake");
        check(a.waterInput()==0 && a.solidsInput()==0,"closed basin");
    }
}

void strongWind() {
    for (int s=1;s<=4;++s) {
        Landscape a;
        a.wind(85,-85);
        a.reset(s);
        double v=a.waterVolume(), b=a.solidVolume();
        for (int i=0;i<160;++i) {
            a.advance(1);
            check(std::abs(a.waterVolume()-a.waterInput()-v)<v*1e-6,"long-run water");
            check(std::abs(a.solidVolume()-a.solidsInput()-b)<b*1e-6,"long-run sediment");
        }
    }
    std::puts("160 simulated seconds at strong wind per scenario passed");
}
}
int main(int argc,char** argv) {
    balanceAndWind();
    deterministic();
    for(int scene=1;scene<=4;++scene) scenario(scene);
    if(argc>1 && std::strcmp(argv[1],"--stress")==0) strongWind();
}
