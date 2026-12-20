#include "entry.hpp"
#include <cstdio>
#include <cstdlib>

static void check(bool ok,const char* message) {
    if (!ok) {
        std::fprintf(stderr,"FAIL %s\n",message);
        std::exit(1);
    }
}

int main() {
    double error=0;
    for (int kind=6;kind<=9;++kind) {
        double previous=0;
        for (int speed=80;speed<=130;++speed) {
            Entry e;
            e.reset(kind,speed*.01);
            const double start=.5*dot(e.velocity,e.velocity);
            double contact=0,peak=0,peakR=0,peakT=0,depth=0,lastMass=1;
            for (int k=1;k<=720;++k) {
                e.advance(1./120);
                const double r=length(e.position);
                if (r<1.12 && !contact) contact=e.time;
                if (r<.95 && !depth) depth=e.time;
                if (e.power>peak) {peak=e.power;peakR=r;peakT=e.time;}
                check(e.position.z>.7 && e.remaining>=0 && e.remaining<=lastMass,"front hemisphere and mass");
                check(e.heat>=0 && e.heat<=1 && e.power>=0 && e.power<=1,"intensity range");
                if (r>1.2) check(e.power<.003 && e.fragmentation==0,"premature flash");
                const double balance=start+e.gravityWork-e.depositedEnergy-.5*e.remaining*dot(e.velocity,e.velocity);
                error=std::max(error,std::abs(balance));
                check(std::abs(balance)<1e-11,"kinetic energy accounting");
                lastMass=e.remaining;
            }
            check(contact>1.8 && contact<3.2 && peakT>contact && depth>peakT,"event order");
            check(peak>.9 && peakR>.98 && peakR<1.01,"deposition layer");
            check(e.remaining==0 && e.radius==0 && e.fragmentation>.98,"disintegration");
            check(e.depositedEnergy>previous,"speed dependence");
            previous=e.depositedEnergy;
            check(e.trailCount>=12 && e.trailCount<=16,"trail count");
            check(length(e.trail[0])<.96 && length(e.trail[e.trailCount-1])>1.19,"trail extent");
            const auto points=e.trail;
            const auto glow=e.heatTrail;
            e.advance(5);
            for(int i=0;i<e.trailCount;++i) {
                check(length(points[i]-e.trail[i])==0 && e.heatTrail[i]<glow[i],"persistent cooling trail");
            }
            if (speed==100) {
                std::printf("kind %d contact %.4f peak %.4f at t%.4f R%.5f buried %.4f trail %d\n",
                            kind,contact,peak,peakT,peakR,depth,e.trailCount);
            }
            e.advance(3);
            check(e.time<1e-9 && e.trailCount==0 && e.remaining==1 && e.power<1e-10,"cycle");
        }
        // Decimal frame intervals leave extremely small residual substeps.
        Entry slow;
        slow.reset(kind);
        for(int i=0;i<21;++i) {
            slow.advance(.1);
            check(slow.power<.003,"roundoff flash at dt=0.1");
        }
    }
    std::printf("204 entries max |dE|=%.3g\n",error);
}
