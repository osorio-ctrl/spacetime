#pragma once
#include "city_mesh.hpp"
#include "catalog.hpp"
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <memory>

namespace city {
struct Place {
    double lat=0,lon=0;
    int population=0;
    std::string file;
    float pixel=0;
    bool located=true;
    Vec3 direction()const{
        constexpr double rad=.017453292519943;
        return {cos(lat*rad)*cos(lon*rad),sin(lat*rad),-cos(lat*rad)*sin(lon*rad)};
    }
};
struct Gazetteer {
    std::vector<Place> towns,flights,blocks,surveys;
    Catalog::Reader read;
    void load(const Catalog::Reader& loader){
        read=loader;
        for(int air:{0,1,2,3}){
            auto raw=read(air==3?"surveys.tsv":air==2?"blocks.tsv":air?"flights.tsv":"towns.bin");
            std::istringstream input(std::string(raw.begin(),raw.end()));
            auto& out=air==3?surveys:air==2?blocks:air?flights:towns;
            out.clear();
            std::string row;
            while(std::getline(input,row)){
                if(row.empty())continue;
                std::istringstream fields(row);
                auto next=[&](){
                    std::string v;
                    if(!std::getline(fields,v,'\t'))throw std::runtime_error("Bad gazetteer");
                    return v;
                };
                Place p;
                if(air){next();next();p.file=next();}
                auto lat=next(),lon=next();
                p.located=lat!="NA"&&lon!="NA";
                if(p.located){p.lat=std::stod(lat);p.lon=std::stod(lon);}
                if(air)p.pixel=std::stof(next());
                else p.population=std::stoi(next());
                out.push_back(p);
            }
        }
    }
    int closest(Vec3 direction)const{
        double best=-2;
        int id=0;
        for(size_t i=0;i<towns.size();++i){
            double a=dot(direction,towns[i].direction());
            if(a>best){id=int(i)+1;best=a;}
        }
        return id;
    }
};

// Retain the photograph at full resolution. Triangulate the measured
// elevation grid in metre units and choose the shorter diagonal on slopes.
inline void surfaceModel(Mesh& m,const std::vector<uint8_t>& bytes,float pitch){
    int n=int(std::sqrt(bytes.size()/6));
    if(n<8||n>2048||size_t(n*n*6)!=bytes.size()||pitch<=0)throw std::runtime_error("Bad surface grid");
    m.texture.assign(bytes.begin(),bytes.begin()+n*n*4);
    auto h=std::make_shared<std::vector<uint16_t>>(n*n);
    std::memcpy(h->data(),bytes.data()+n*n*4,n*n*2);
    float mid=(n-1)*.5f;
    m.height=[h,n,pitch,mid](float x,float z){
        auto at=[&](float c){return std::clamp(int(c/pitch+mid+.5f),0,n-1);};
        return (*h)[at(z)*n+at(x)]*.01f;
    };
    m.radius=n*pitch*.68f;m.target=m.ground(0,0);
    // A shared monotone axis keeps all adjacent strips watertight.
    // Preserve centimetric samples at the focus, decimate the periphery.
    std::vector<int> axis;
    for(int j=0;j<n-1;){
        axis.push_back(j);
        float distance=std::abs(j-mid);
        j+=distance<60?1:distance<190?2:4;
    }
    axis.push_back(n-1);
    const uint32_t count=uint32_t(axis.size());
    m.vertices.reserve(count*count);
    m.indices.reserve((count-1)*(count-1)*6);
    for(uint32_t row=0;row<count;++row)for(uint32_t col=0;col<count;++col){
        int i=axis[col],j=axis[row];
        uint32_t a=row*count+col,b=a+1,c=a+count,d=c+1;
        m.vertices.push_back({{(i-mid)*pitch,(*h)[j*n+i]*.01f,(j-mid)*pitch},(i+.5f)/n,(j+.5f)/n,Photo<<24});
        if(col+1>=count||row+1>=count)continue;
        int r=axis[col+1],s=axis[row+1];
        if(std::abs((*h)[j*n+i]-(*h)[s*n+r])<std::abs((*h)[j*n+r]-(*h)[s*n+i]))
            m.indices.insert(m.indices.end(),{a,c,d,a,d,b});
        else m.indices.insert(m.indices.end(),{a,c,b,b,c,d});
    }
}
// Extruded municipal building footprints, parks and centre lines.
inline void mappedDistrict(Mesh& m,const std::vector<uint8_t>& bytes){
    uint32_t n=0,k=0;
    if(bytes.size()<12||memcmp(bytes.data(),"MSC1",4))throw std::runtime_error("Bad MSC1 header");
    memcpy(&n,bytes.data()+4,4);memcpy(&k,bytes.data()+8,4);
    if(!n||!k||k%3||12+n*20ull+k*4ull!=bytes.size())throw std::runtime_error("Bad MSC1 length");
    m.vertices.reserve(k);m.indices.reserve(k);
    for(uint32_t i=0;i<k;i+=3){
        uint32_t index[3],style=0;P p[3];
        memcpy(index,bytes.data()+12+n*20+i*4,12);
        for(int j=0;j<3;j++){
            if(index[j]>=n)throw std::runtime_error("Bad MSC1 index");
            auto src=bytes.data()+12+index[j]*20;
            memcpy(&p[j],src,12);memcpy(&style,src+12,4);
        }
        m.tri(p[0],p[1],p[2],style,Material(style>>24));
    }
    // Use a world-space vertical origin for the two triangles in each
    // extruded facade so that the rows of windows meet at the diagonal.
    for(auto& vertex:m.vertices){
        Material mat=Material(vertex.style>>24);
        if(mat==Glass||mat==Brick||mat==Facade||mat==Stucco)vertex.v=vertex.pos.y;
    }
    m.radius=375;m.target=34;
}
inline void readModel(Mesh& m,const std::vector<uint8_t>& bytes){
    uint32_t n=0,k=0;
    if(bytes.size()<12||memcmp(bytes.data(),"MSH1",4))throw std::runtime_error("Bad MSH1 header");
    memcpy(&n,bytes.data()+4,4);memcpy(&k,bytes.data()+8,4);
    size_t end=12+n*20ull+k*4ull;
    if(!n||!k||n>2000000||k>6000000||k%3||end>=bytes.size())throw std::runtime_error("Bad MSH1 extent");
    float r=0,y=0;
    m.vertices.resize(n);
    for(unsigned i=0;i<n;i++){
        auto& v=m.vertices[i];
        float t[5];memcpy(t,bytes.data()+12+i*20,20);
        for(float value:t)if(!std::isfinite(value))throw std::runtime_error("Invalid mesh");
        v={{t[0],t[1],t[2]},t[3],t[4],Photo<<24};
        r=std::max(r,std::hypot(t[0],t[2]));y=std::max(y,t[1]);
    }
    m.indices.resize(k);memcpy(m.indices.data(),bytes.data()+12+n*20,k*4);
    if(*std::max_element(m.indices.begin(),m.indices.end())>=n)throw std::runtime_error("Bad MSH1 index");
    m.target=y*.42f;m.radius=std::max(r*1.38f,y*1.2f);
    int size=int(std::sqrt((bytes.size()-end)/3));
    if(size<1||size>4096||end+size*size*3!=bytes.size())throw std::runtime_error("Bad photo");
    m.texture.resize(size*size*4,255);
    for(int i=0;i<size*size;++i)memcpy(&m.texture[i*4],&bytes[end+i*3],3);
    // Highest triangle under the observer. Cache the small spatial bins
    // for navigation instead of ray casting the entire survey on each move.
    constexpr int side=128;
    float span=std::max(.01f,r);
    auto bin=[span](float x){return std::clamp(int((x/span+1.f)*(side/2)),0,side-1);};
    auto bins=std::make_shared<std::vector<std::vector<uint32_t>>>(side*side);
    for(uint32_t i=0;i<k;i+=3){
        P a=m.vertices[m.indices[i]].pos,b=m.vertices[m.indices[i+1]].pos,c=m.vertices[m.indices[i+2]].pos;
        for(int j=bin(std::min({a.z,b.z,c.z}));j<=bin(std::max({a.z,b.z,c.z}));++j)
            for(int l=bin(std::min({a.x,b.x,c.x}));l<=bin(std::max({a.x,b.x,c.x}));++l)
                (*bins)[j*side+l].push_back(i);
    }
    m.height=[bins,bin,&m](float x,float z){
        float best=0;
        for(auto i:(*bins)[bin(z)*side+bin(x)]){
            P a=m.vertices[m.indices[i]].pos,b=m.vertices[m.indices[i+1]].pos-a,c=m.vertices[m.indices[i+2]].pos-a;
            float d=b.x*c.z-b.z*c.x;
            if(std::abs(d)<1e-9f)continue;
            float u=((x-a.x)*c.z-(z-a.z)*c.x)/d,v=((z-a.z)*b.x-(x-a.x)*b.z)/d;
            if(u>=0&&v>=0&&u+v<=1)best=std::max(best,a.y+u*b.y+v*c.y);
        }
        return best;
    };
}
}
