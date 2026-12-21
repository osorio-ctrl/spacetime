#pragma once
#include "ellen_pose.hpp"
#include "draw.hpp"
#include "garments.hpp"
#include "ellen_parts.hpp"
#include <cstring>
#include <stdexcept>
namespace atelier {
// The GLB is triangulated. Never weld seams, regenerate normals or infer quads.
struct Ellen {
    struct Vertex {
        Vec3 p,n;
        float u,v;
        std::array<uint16_t,4> joints;
        std::array<float,4> weights;
        uint32_t material;
    };
    std::array<Vec3,263> rest;
    std::array<int,263> parent;
    EllenPose pose;
    Wardrobe26 wardrobe;
    std::array<std::vector<uint32_t>,6> visible;
    std::vector<uint8_t> regions;
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    explicit Ellen(const std::vector<uint8_t>& bytes){
        size_t offset=0;
        auto read=[&]<class T>(T& dst){
            if(bytes.size()-offset<sizeof(T))throw std::runtime_error("Truncated ELL2");
            std::memcpy(&dst,bytes.data()+offset,sizeof(T));offset+=sizeof(T);
        };
        auto triple=[&](bool point){
            std::array<float,3> a;read(a);
            Vec3 v{a[0],a[1],a[2]};
            return point?(v+Vec3{0,.556924,0})*.026:v;
        };
        uint32_t signature;read(signature);
        if(signature!=0x324c4c45)throw std::runtime_error("Expected ELL2");
        for(int j=0;j<263;++j){
            read(parent[j]);rest[j]=triple(true);
            if(parent[j]>=j||parent[j]<-1)throw std::runtime_error("Invalid skeleton");
        }
        vertices.resize(43101);indices.reserve(106050);
        size_t base=0;
        for(uint32_t material=0;material<6;++material){
            uint32_t count,faces;read(count);read(faces);
            if(base+count>vertices.size()||faces%3||faces>106050-indices.size())throw std::runtime_error("Invalid primitive");
            auto v=vertices.data()+base;
            for(size_t i=0;i<count;++i){
                v[i].p=triple(true);v[i].material=material+20;
            }
            for(size_t i=0;i<count;++i)v[i].n=triple(false);
            for(size_t i=0;i<count;++i){read(v[i].u);read(v[i].v);}
            for(size_t i=0;i<count;++i){
                read(v[i].joints);
                for(auto j:v[i].joints)if(j>=263)throw std::runtime_error("Invalid bone");
            }
            for(size_t i=0;i<count;++i)read(v[i].weights);
            for(size_t i=0;i<faces;++i){
                uint32_t index;read(index);
                if(index>=count)throw std::runtime_error("Invalid face");
                indices.push_back(base+index);
            }
            base+=count;
        }
        if(base!=vertices.size()||indices.size()!=106050||offset!=bytes.size())throw std::runtime_error("Incomplete GLB");
    }
    void dress(const std::vector<uint8_t>& bytes){
        wardrobe.load(bytes);
        regions.resize(vertices.size());
        for(size_t i=0;i<indices.size();i+=3){
            int tag=parts::part(i/3);
            if(tag==1)continue;
            // Only mask triangles wholly inside both fitted short patterns.
            bool insideShorts=tag==3;
            for(int k=0;k<3;++k)insideShorts&=vertices[indices[i+k]].p.y>.793;
            for(int k=0;k<3;++k){
                auto j=indices[i+k];regions[j]=uint8_t(tag);
                visible[5].push_back(j);
                if(tag)for(int style=0;style<5;++style)
                    if((tag!=5||style==2)&&!(insideShorts&&(style==0||style==3)))visible[style].push_back(j);
            }
        }
    }
    void evaluate(Draw& draw,const Rig& rig,int motion,int view,double time,double wind,double water,int style=-1,double wet=0){
        pose.update(rig,rest,parent,motion,time,wind,water);
        draw.ellen=true;
        draw.samples.clear();draw.order=style<0?indices:visible.at(style);
        draw.samples.reserve(vertices.size()+263);
        for(const auto& v:vertices){
            Vec3 p{},n{};
            int best=0;
            for(int k=0;k<4;++k){
                double w=v.weights[k];if(w==0)continue;
                if(w>v.weights[best])best=k;
                int j=v.joints[k];
                p+=(pose.position[j]+pose.rotation[j].apply(v.p-rest[j]))*w;
                n+=pose.rotation[j].apply(v.n)*w;
            }
            if(!motion){p=v.p;n=v.n;}
            uint32_t color=v.material<<24;
            if(style>=0&&style<5){
                int region=regions[draw.samples.size()];
                if(region==3){
                    color=style==4?0x1b46201e:0x1cffdecf;
                    // Continuous stocking edge, interpolated in the rest frame.
                    if(!style&&v.p.x<0)color=0x1d000000|(uint32_t(v.p.y*255.+.5)<<16);
                }else if(region==5||(v.material==25&&v.p.y>.95&&v.p.y<1.04))color=0x1cffdecf;
            }
            draw.samples.push_back({float(p.x),float(p.y),float(p.z),v.u,v.v,
                color,float(n.x),float(n.y),float(n.z),float(v.joints[best])});
        }
        if(style>=0&&style<5)wardrobe.sew(draw,pose,rest,style,time,wind,water,wet,motion);
        draw.solid=uint32_t(draw.order.size());
        if(view==1){
            draw.order.reserve(draw.solid*3);
            for(size_t i=0;i<draw.solid;i+=3){
                auto a=draw.order[i],b=draw.order[i+1],c=draw.order[i+2];
                draw.order.insert(draw.order.end(),{a,b,b,c,c,a});
            }
        }else if(view==2){
            auto first=uint32_t(draw.samples.size());
            for(uint32_t j=0;j<263;++j){
                auto p=pose.position[j];
                draw.samples.push_back({float(p.x),float(p.y),float(p.z),0,0,0,0,0,1,0});
                if(j>=212&&j<=222)continue;
                if(parent[j]>0)draw.order.insert(draw.order.end(),{first+uint32_t(parent[j]),first+j});
            }
        }
    }
};
}
