#pragma once
#include "city_mesh.hpp"
namespace city {
// A persistent light-space height field, rasterized once per static
// neighbourhood. Every surface competes for the maximum height along
// the incident ray, including balconies, bridge beams and foliage.
inline std::vector<uint8_t> visibility(const Mesh& mesh){
    constexpr int N=2048;
    std::vector<uint8_t> result(N*N*4);
    for(int channel:{0,2}){
    auto project=[&](size_t i){
        auto p=mesh.vertices[mesh.indices[i]].pos;
        if(channel)return P{1023.5f+2*p.x,p.y,1023.5f+2*p.z};
        return P{1023.5f+2*(p.x+p.y*(.53f/.73f)),p.y,1023.5f+2*(p.z-p.y*(.43f/.73f))};
    };
    for(size_t i=0;i<mesh.indices.size();i+=3){
        if(mesh.vertices[mesh.indices[i]].group)continue;
        P a=project(i),b=project(i+1),c=project(i+2);
        int x0=std::max(0,int(std::ceil(std::min({a.x,b.x,c.x}))));
        int z0=std::max(0,int(std::ceil(std::min({a.z,b.z,c.z}))));
        int x1=std::min(N-1,int(std::floor(std::max({a.x,b.x,c.x}))));
        int z1=std::min(N-1,int(std::floor(std::max({a.z,b.z,c.z}))));
        P u=b-a,v=c-a;
        float det=u.x*v.z-u.z*v.x;
        if(std::abs(det)<1.e-6f)continue;
        for(int z=z0;z<=z1;++z)for(int x=x0;x<=x1;++x){
            float r=((x-a.x)*v.z-(z-a.z)*v.x)/det;
            float s=((z-a.z)*u.x-(x-a.x)*u.z)/det;
            if(r<-.00001f||s<-.00001f||r+s>1.00001f)continue;
            int h=std::clamp(int((128+a.y+u.y*r+v.y*s)*64),0,65535);
            uint8_t* d=result.data()+(z*N+x)*4+channel;
            if(h>256*d[0]+d[1]){d[0]=uint8_t(h>>8);d[1]=uint8_t(h);}
        }
    }
    }
    return result;
}
}
