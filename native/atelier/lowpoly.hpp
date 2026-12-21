#pragma once
#include "draw.hpp"
#include "../math3.hpp"
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace atelier {
// A static, flat-coloured surface per face. Polygon boundaries are
// preserved separately from the fan indices for the wireframe view.
struct LowPoly {
    Draw surface;
    bool man=false;
    void load(const std::vector<uint8_t>& bytes,bool male){
        Draw tmp;
        if(bytes.size()<8 || std::memcmp(bytes.data(),"LP27",4))
            throw std::runtime_error("Missing low poly figure");
        size_t cursor=4;
        std::vector<uint32_t> edges;
        while(cursor<bytes.size()){
            if(bytes.size()-cursor<4)throw std::runtime_error("Invalid face");
            uint32_t n=bytes[cursor++],rgb=uint32_t(bytes[cursor++])<<16;
            rgb|=uint32_t(bytes[cursor++])<<8;
            rgb|=bytes[cursor++];
            if(n<3||n>32||bytes.size()-cursor<n*12||tmp.samples.size()>100000)
                throw std::runtime_error("Invalid polygon");
            uint32_t start=tmp.samples.size();
            for(uint32_t i=0;i<n;++i){
                float p[3];
                std::memcpy(p,bytes.data()+cursor,12);
                cursor+=12;
                for(float a:p)if(!(std::abs(a)<3.f))throw std::runtime_error("Invalid point");
                tmp.samples.push_back({p[0],p[1],p[2],0,0,(30u<<24)|rgb,0,0,1,0});
                if(i>=2)tmp.order.insert(tmp.order.end(),{start,start+i-1,start+i});
                edges.insert(edges.end(),{start+i,start+(i+1)%n});
            }
        }
        tmp.solid=tmp.order.size();
        tmp.order.insert(tmp.order.end(),edges.begin(),edges.end());
        surface=std::move(tmp);
        man=male;
    }
    void show(Draw& dst,bool wire)const{
        dst=surface;
        if(!wire)dst.order.resize(dst.solid);
    }
};
}
