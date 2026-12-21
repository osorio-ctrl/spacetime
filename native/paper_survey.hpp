#pragma once
#include "city_mesh.hpp"
#include <cstring>
#include <stdexcept>

namespace city {
// PCF1 stores welded vertices as three UNORM16 coordinates followed by a
// colour table and 16-bit triangle indices. Preserve a single scale for XYZ.
inline void survey(Mesh& m,const std::vector<uint8_t>& raw,P centre={},float span=0){
    auto bad=[](){throw std::runtime_error("Bad PCF1 survey");};
    if(raw.size()<24||memcmp(raw.data(),"PCF1",4))bad();
    uint32_t count,n;
    P size;
    memcpy(&count,raw.data()+4,4);
    memcpy(&n,raw.data()+8,4);
    memcpy(&size,raw.data()+12,12);
    if(!count||count>65535||!n||n%3||n>900000||24+count*9ull+n*2ull!=raw.size()||
       !(size.x>0&&size.y>0&&size.z>0&&size.x+size.y+size.z<5000))bad();
    float width=std::max({size.x,size.y,size.z});
    float scale=span>0?span/width:1;
    size=size*scale;
    uint32_t start=m.vertices.size();
    for(uint32_t i=0;i<count;i++){
        uint16_t q[3];
        memcpy(q,raw.data()+24+i*6,6);
        auto rgb=raw.data()+24+count*6+i*3;
        P p{size.x*(q[0]/65535.f-.5f),size.y*q[1]/65535.f,size.z*(q[2]/65535.f-.5f)};
        uint32_t paint=uint32_t(Relief)<<24|rgb[0]<<16|rgb[1]<<8|rgb[2];
        m.vertices.push_back({centre+p,p.x+.37f*p.z,p.y+.46f*p.z,paint});
    }
    for(uint32_t i=0;i<n;i+=3){
        uint16_t f[3];
        memcpy(f,raw.data()+24+count*9+i*2,6);
        if(*std::max_element(f,f+3)>=count)bad();
        P a=m.vertices[start+f[0]].pos;
        P normal=perpendicular(m.vertices[start+f[1]].pos-a,m.vertices[start+f[2]].pos-a);
        if(std::abs(normal.x)+std::abs(normal.y)+std::abs(normal.z)>1.e-9f)
            for(auto id:f)m.indices.push_back(start+id);
    }
    if(span>0)return;
    m.radius=width*1.43f;
    m.target=size.y*.43f;
    for(int i=0;i<3;i++){
        float x=size.x*.5f+width*(.047f+.012f*i),z=size.z*.5f+width*(.047f+.012f*i);
        float h=width*.014f;
        m.box({-x,-(i+1)*h,-z},{x,-i*h,z},i==0?0xe3ceaa:i==1?0x755044:0xb39066,Solid);
    }
}
}
