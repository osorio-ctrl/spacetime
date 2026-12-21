#pragma once
#include "city_mesh.hpp"
#include "math3.hpp"
#include <unordered_map>

namespace city {
// Static near-vertical faces in 8 m bins. Two swept rays at shoulder
// and knee height leave actual window and door openings traversable.
struct Walls {
    std::unordered_map<int,std::vector<unsigned>> bins;
    static int cell(double a){return int(std::floor(std::clamp(a,-4000.,4000.)/8.));}
    static int index(int x,int z){return x+1024*z;}
    void build(const Mesh& m){
        bins.clear();
        for(unsigned i=0;i<m.indices.size();i+=3){
            auto& v=m.vertices[m.indices[i]];
            if(v.group || (v.style>>24)==Leaf)continue;
            P a=v.pos,b=m.vertices[m.indices[i+1]].pos,c=m.vertices[m.indices[i+2]].pos;
            if(std::max({a.y,b.y,c.y})-std::min({a.y,b.y,c.y})<.55f)continue;
            auto n=perpendicular(b-a,c-a);
            if(std::abs(n.y)>.42f*(std::abs(n.x)+std::abs(n.z)))continue;
            int x0=cell(std::min({a.x,b.x,c.x})),x1=cell(std::max({a.x,b.x,c.x}));
            int z0=cell(std::min({a.z,b.z,c.z})),z1=cell(std::max({a.z,b.z,c.z}));
            if((x1-x0+1)*(z1-z0+1)>360)continue;
            for(int x=x0;x<=x1;x++)for(int z=z0;z<=z1;z++)bins[index(x,z)].push_back(i);
        }
    }
    Vec3 sweep(const Mesh& m,Vec3 from,Vec3 offset) const {
        double distance=length(offset);
        if(distance<1e-7||bins.empty())return offset;
        auto dir=offset/distance;
        double limit=distance+.21;
        Vec3 end=from+dir*limit;
        auto pos=[&](unsigned i){auto p=m.vertices[m.indices[i]].pos;return Vec3{p.x,p.y,p.z};};
        for(int x=cell(std::min(from.x,end.x));x<=cell(std::max(from.x,end.x));x++)
        for(int z=cell(std::min(from.z,end.z));z<=cell(std::max(from.z,end.z));z++){
            auto it=bins.find(index(x,z));if(it==bins.end())continue;
            for(auto i:it->second){
                auto a=pos(i),ab=pos(i+1)-a,ac=pos(i+2)-a;
                auto normal=cross(dir,ac);
                double det=dot(ab,normal);
                if(std::abs(det)<1e-9)continue;
                for(double dy:{.12,1.06}){
                    auto v=from-a;v.y-=dy;
                    double u=dot(v,normal)/det;
                    if(u<0.||u>1.)continue;
                    auto q=cross(v,ab);
                    double w=dot(dir,q)/det;
                    if(w<0.||u+w>1.)continue;
                    double t=dot(ac,q)/det;
                    if(t>1.e-5)limit=std::min(limit,t);
                }
            }
        }
        return dir*std::max(0.,limit-.21);
    }
};
}
