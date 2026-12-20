#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// Cell-centred shallow water in SI units. X east, Z south, elevation Y up.
// Face fluxes are shared exactly by both neighbours. No per-step allocation.
struct Landscape {
    static constexpr int N=96;
    static constexpr float dx=2.f;
    using Grid=float (*)[4];

private:
    static constexpr float g=9.81f;
    static constexpr double step=.02;
    static constexpr float dt=float(step), ratio=dt/dx;

    struct Cell {
        float bed=0, h=0, u=0, v=0;  // m, m, m/s, m/s
        float c=0, foam=0, wet=0;     // suspended volume fraction and optical tracers
        float base=0, soil=0, start=0;
        float quake=0, rough=.006f;
        float waterRounding=0,soilRounding=0;
    };
    struct Flux {
        float water=0,mx=0,mz=0,sediment=0,foam=0,land=0,breaking=0;
    };

    std::vector<Cell> cells;
    std::vector<Flux> change;
    int scenario=1;
    double elapsed=0,pending=0,waterExchange=0,sedimentExchange=0;
    float east=2.f,south=4.f;
    float uplift=0,friction=2.f;
    static float sq(float x) { return x*x; }
    static float sat(float t) {return std::clamp(t,0.f,1.f);}
    static float smooth(float t) { t=sat(t); return t*t*(3.f-2.f*t); }
    static float coord(int i) {return (float(i)-47.5f)*dx;}
    static float bump(float x,float z,float a,float b) {
        return std::exp(-sq(x/a)-sq(z/b));
    }

    // Bathymetry, structural rock and erodible sediment are separate.
    void terrain(Cell& c,float x,float z) const {
        float surface=0;
        float bed=0,rock=0;
        if (scenario==1 || scenario==3) {
            const float onshore=z+3.f*std::sin(.083f*x)+1.5f*std::sin(.19f*x+.8f);
            const float cliff=smooth((-(scenario==1?29.f:53.f)-x)/14.f)*
                              smooth((z+21.f+5.f*std::sin(.13f*x))/14.f);
            bed=onshore<0 ? .125f*onshore : onshore*(scenario==3?.035f:.092f);
            bed+=cliff*(11.f+2.8f*std::cos(.19f*x)+1.8f*std::sin(.2f*z));
            bed+=.25f*std::sin(.32f*x+.11f*z)*std::cos(.49f*z);
            rock=4.8f*bump(x+19,z+11,5,4)+2.9f*bump(x-11,z+7,3,3)
                +3.f*bump(x-18,z+31,5,6)+5.f*bump(x+38,z+27,7,5)
                +1.4f*bump(x-32,z+3,3,3);
            c.soil=(.55f+.12f*std::sin(.2f*x))*(1-cliff);
            if (scenario==3) {
                // The bottom moves under the water, conserving local column depth.
                c.quake=6.4f*bump(x-4,z+55,58,14)-2.1f*bump(x-4,z+78,54,10);
            } else {
                const float wave=.75f*std::sin(.093f*z+.013f*x)+.18f*std::sin(.21f*z-.08f*x);
                surface=wave*sat(-bed/1.6f);
                c.v=surface*std::sqrt(g/std::max(1.f,-bed));
            }
        } else if (scenario==2) {
            if(z<-18) {
                const float mid=6.f*std::sin(.087f*(z+33))*smooth((-z-32.f)/25.f);
                const float x0=x-mid;
                const float channel=10.8f+.006f*(-z-18.f);
                const float bank=smooth((std::abs(x0)-6.f)/5.f);
                bed=channel+.001f*std::min(120.f,x0*x0)
                    +bank*(5.5f+1.3f*std::cos(.13f*z)+.8f*std::sin(.25f*x));
                rock=1.3f*bump(x-2,z+39,2,2)+1.7f*bump(x+6,z+66,3,3);
                surface=channel+1.24f;
                c.v=2.35f;
                c.soil=.055f;
            } else {
                const float outlet=smooth((z-48)/24.f);
                const float edge=std::sqrt(sq(x/52.f)+sq((z-31)/62.f));
                const float lake=-4.2f+4.2f*edge*edge;
                const float rim=14.f*smooth((std::abs(x)-8.f)/16.f)*smooth((-z+7.f)/24.f);
                bed=lake+rim;
                bed-=outlet*std::max(0.f,bed+1.6f)*smooth((19.f-std::abs(x))/9.f);
                bed-=2.2f*bump(x,z+12,10,8);
                rock=4.9f*bump(x+11,z+6,4,5)+5.2f*bump(x-16,z+7,6,4)
                    +4.5f*bump(x-25,z-24,6,6)+2.1f*bump(x+7,z-13,4,5);
                c.soil=.18f;
            }
        } else {
            const float shore=-(x+25.f)+1.3f*std::sin(.13f*z);
            c.soil=11.f*bump(x+47,z,15,23);
            bed=std::max(-5.f,shore*(shore>0 ? .53f : .23f))+c.soil;
            bed+=9.f*smooth((x-49)/28.f)+7.f*smooth((std::abs(z)-44)/31.f);
            rock=5.9f*bump(x-10,z-20,5,6)+4.3f*bump(x+10,z+24,4,5);
        }
        if(rock>.3f) {
            c.soil*=1.f-sat(rock);
            c.rough=.04f;
        }
        bed+=rock;
        c.base=bed-c.soil;
        c.start=c.bed=c.base+c.soil;
        c.h=std::max(0.f,surface-c.bed);
        if(c.h<.02f) c.u=c.v=0;
        c.wet=sat(20.f*c.h);
    }

    // Hydrostatic reconstruction across each step in the bed. Subtract the
    // isotropic cell pressure analytically so a level lake stays at rest.
    template<bool Z>
    void face(const Cell& a,const Cell& b,Flux& l,Flux& r) const {
        const float dz=b.bed-a.bed;
        if(scenario==4 && friction<1.9f) {
            const float excess=std::abs(dz)-dx*friction;
            if (excess>0) {
                const float donor=dz<0 ? a.soil : b.soil;
                // Coulomb threshold, then a slope-limited debris volume flux.
                const float transfer=std::copysign(std::min(10.f*donor,14.f*excess),-dz);
                l.land-=transfer;
                r.land+=transfer;
            }
        }
        if (a.h<=0 && b.h<=0) return;
        const float hL=std::max(0.f,a.h-std::max(dz,0.f));
        const float hR=std::max(0.f,b.h+std::min(dz,0.f));
        if(hL+hR<=0) return;
        const float uL=Z?a.v:a.u, uR=Z?b.v:b.u;
        const float lambda=std::max(std::abs(uL)+std::sqrt(g*hL),
                                    std::abs(uR)+std::sqrt(g*hR));
        const float qL=hL*uL,qR=hR*uR;
        // Local Lax-Friedrichs flux, with upwind transverse and tracer transport.
        const float q=.5f*(qL+qR-lambda*(hR-hL));
        const float momentum=.5f*(qL*uL+qR*uR-lambda*(qR-qL));
        const float pressure=.25f*g*(hR*hR-hL*hL);
        const Cell& up=q>=0 ? a:b;
        const float crossFlow=q*(Z?up.u:up.v);
        l.water-=q; r.water+=q;
        l.mx-=Z ? crossFlow : momentum+pressure;
        r.mx+=Z ? crossFlow : momentum-pressure;
        l.mz-=Z ? momentum+pressure : crossFlow;
        r.mz+=Z ? momentum-pressure : crossFlow;
        const float solid=q*up.c, froth=q*up.foam;
        l.sediment-=solid; r.sediment+=solid;
        l.foam-=froth; r.foam+=froth;
        const float jump=std::abs(a.h-b.h-dz);
        const float compression=std::max(0.f,uL-uR-.15f);
        const float dissipated=std::max(0.f,jump-.13f)+.18f*compression;
        (q>0?r:l).breaking+=std::abs(q)*dissipated;
    }

    // Solid outer walls have zero normal discharge. Their ghost state is a
    // mirror reflection. Open edges use the same numerical flux as the interior.
    static float wall(float h,float u,float sign) {
        return h*u*(sign*u-(std::abs(u)+std::sqrt(g*h)));
    }
    void boundary() {
        for(int i=0;i<N;++i) {
            const int a=i*N,b=a+N-1;
            change[a].mx+=wall(cells[a].h,cells[a].u,1);
            change[b].mx+=wall(cells[b].h,cells[b].u,-1);
            const int north=i,southIndex=N*(N-1)+i;
            const Cell& top=cells[north];
            const Cell& bottom=cells[southIndex];
            if(scenario==1 || scenario==3) {
                Cell sea=top;
                const float phase=float(std::fmod(elapsed,40.));
                const float eta=scenario==1 ?
                    .97f*std::sin(.013f*coord(i)-.78539816f*phase-9.f)
                    +.28f*std::sin(-.042f*coord(i)-1.2566371f*phase) : 0.f;
                sea.h=std::max(0.f,eta-sea.bed);
                sea.v=eta*std::sqrt(g/std::max(1.f,sea.h));
                sea.c=sea.foam=0;
                Flux outside{};
                face<true>(sea,top,outside,change[north]);
                waterExchange-=dt*dx*outside.water;
                sedimentExchange-=dt*dx*outside.sediment;
            } else if(scenario==2 && top.bed<12.5f) {
                // Upstream supply in m²/s, low sediment concentration.
                const float q=2.8f*(1.f+.11f*std::sin(float(elapsed)*1.2f));
                change[north].water+=q;
                change[north].mz+=q*2.35f;
                change[north].sediment+=q*.00035f;
                waterExchange+=dt*dx*q;
                sedimentExchange+=dt*dx*q*.00035;
            } else change[north].mz+=wall(top.h,top.v,1);
            if(scenario==2 && bottom.bed<0) {
                Cell lake=bottom;
                lake.h=-lake.bed;
                lake.v=0;
                lake.c=lake.foam=0;
                Flux outside{};
                face<true>(bottom,lake,change[southIndex],outside);
                waterExchange-=dt*dx*outside.water;
                sedimentExchange-=dt*dx*outside.sediment;
            } else change[southIndex].mz+=wall(bottom.h,bottom.v,-1);
        }
    }

    // Compensated accumulation keeps small erosion and surface changes
    // from being discarded each time they fall below one float ulp.
    static void increment(float& amount,float& rounding,float delta) {
        const float y=delta-rounding;
        const float next=amount+y;
        rounding=next<0 ? 0 : (next-amount)-y;
        amount=std::max(0.f,next);
    }

    void apply(Cell& c,const Flux& f,float windX,float windZ) const {
        const float old=c.h;
        increment(c.h,c.waterRounding,ratio*f.water);
        float s=std::max(0.f,c.c*old+ratio*f.sediment);
        if (f.land!=0) increment(c.soil,c.soilRounding,ratio*f.land);
        if(c.h>.001f) {
            const float inv=1.f/c.h;
            const float coupled=std::min(1.f,c.h*10.f);
            float x=(old*c.u+ratio*f.mx+windX*coupled)*inv;
            float z=(old*c.v+ratio*f.mz+windZ*coupled)*inv;
            const float speed=std::sqrt(x*x+z*z);
            // Semi-implicit Chezy drag and a velocity guard for near-dry cells.
            const float denom=std::max(1.f+dt*c.rough*speed*inv,speed/16.f);
            c.u=x/denom; c.v=z/denom;
            const float speed2=sq(c.u)+sq(c.v);
            const float capacity=std::min(.032f,.0028f*std::max(0.f,speed2-.42f));
            // Suspended material is measured as equivalent packed bed volume.
            const float exchange=std::min(c.soil,(capacity*c.h-s)*dt*.48f);
            increment(c.soil,c.soilRounding,-exchange);
            s+=exchange;
            c.c=s*inv;
            const float front=std::max(0.f,speed2-g*c.h);
            const float source=ratio*f.breaking*inv*2.8f+dt*.24f*front;
            const float foam=std::max(0.f,(old*c.foam+ratio*f.foam)*inv);
            c.foam=sat((foam+source)/(1.f+source+dt*.78f));
            c.wet=std::max(c.wet*(1-dt*.085f),sat(24*c.h));
        } else {
            c.u=c.v=c.c=c.foam=0;
            if (s>0) increment(c.soil,c.soilRounding,s);
            c.wet*=1-dt*.085f;
        }
        c.bed=c.base+c.soil+uplift*c.quake;
    }

    void integrate() {
        elapsed+=step;
        if (scenario==3) uplift=smooth((float(elapsed)-.60f)/1.6f);
        if (scenario==4) friction=2.f-1.82f*smooth((float(elapsed)-1.1f)/.85f);
        std::fill(change.begin(),change.end(),Flux{});
        for(int j=0;j<N;++j) {
            for(int i=0;i<N;++i) {
                const int k=j*N+i;
                if(i+1<N) face<false>(cells[k],cells[k+1],change[k],change[k+1]);
                if(j+1<N) face<true>(cells[k],cells[k+N],change[k],change[k+N]);
            }
        }
        boundary();
        const float windFactor=dt*.001225f*.0015f*std::sqrt(east*east+south*south);
        for(int i=0;i<N*N;++i) apply(cells[i],change[i],windFactor*east,windFactor*south);
    }

public:
    void wind(double eastMps,double northMps) {
        if(std::isfinite(eastMps) && std::isfinite(northMps)) {
            east=float(std::clamp(eastMps,-90.,90.));
            south=-float(std::clamp(northMps,-90.,90.));
        }
    }

    void reset(int which) {
        scenario=std::clamp(which,1,4);
        elapsed=pending=waterExchange=sedimentExchange=0;
        uplift=0;
        friction=2;
        cells.assign(N*N,Cell{});
        change.resize(N*N);
        for(int j=0;j<N;++j)
            for(int i=0;i<N;++i) terrain(cells[j*N+i],coord(i),coord(j));
    }

    void advance(double delta) {
        if(!(delta>0) || !std::isfinite(delta) || cells.empty()) return;
        pending+=delta;
        while(pending+1.e-11>=step) {
            integrate();
            pending-=step;
        }
    }

    void pack(Grid grid) const {
        for(size_t i=0;i<cells.size();++i) {
            const auto& c=cells[i];
            grid[i][0]=c.bed; grid[i][1]=c.h;
            grid[i][2]=c.u; grid[i][3]=c.v;
        }
    }
    void packExtra(Grid grid) const {
        for(size_t i=0;i<cells.size();++i) {
            const auto& c=cells[i];
            grid[i][0]=c.foam; grid[i][1]=c.wet;
            grid[i][2]=sat(c.c/.014f); grid[i][3]=c.bed-c.start;
        }
    }

    // Net flow south across the edge between rows j and j+1 (m³/s).
    double flowSouth(int j) const {
        if (j<0 || j>=N-1 || cells.empty()) return 0;
        Flux a{},b{};
        for (int i=0;i<N;++i) {
            int k=j*N+i;
            face<true>(cells[k],cells[k+N],a,b);
        }
        return dx*b.water;
    }

    // Net external input in m³. Bed displacement does not inject water.
    double waterInput() const { return waterExchange; }
    double solidsInput() const { return sedimentExchange; }
    double waterVolume() const {
        double v=0;
        for(const auto& c:cells) v+=c.h;
        return v*dx*dx;
    }
    double solidVolume() const {
        double v=0;
        for(const auto& c:cells) v+=double(c.soil)+double(c.c)*c.h;
        return v*dx*dx;
    }
};
