#pragma once
#include "mesh.hpp"
#include "onizaki_data.hpp"

namespace atelier {
inline void importedHead(Mesh& m){
    uint32_t base=uint32_t(m.vertices.size());
    for(auto& v:onizaki::points){
        Vec3 p{v[0]*1.e-6,v[1]*1.e-6-1.6624,v[2]*1.e-6-.020};
        p=p*.822+Vec3{0,1.455,0};
        // Extend only the lower neck under the collar. Its original open
        // rear edge sat a few millimetres above the jacket in profile.
        if(p.y<1.445) p.y-=.052*std::min(1.,(1.445-p.y)/.028);
        double t=std::clamp((p.y-1.400)/.066,0.,1.);
        Weight w(Neck,Head,t*t*(3.-2.*t));
        if(p.y<1.400)w=Weight(Chest,Neck,(p.y-1.35)/.05);
        m.add(p,v[3]/65535.,v[4]/65535.,v[5],Onizaki,w);
    }
    for(auto& f:onizaki::faces){
        if(f[3]<0)m.tri(base+f[0],base+f[1],base+f[2]);
        else m.quad(base+f[0],base+f[1],base+f[2],base+f[3]);
    }
}
}
