// Standalone interchange for Blender. The source of truth is Studio::build.
#include "atelier/studio.hpp"
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace {
using namespace atelier;
constexpr const char* names[]={
    "Pelvis","Spine","Chest","Neck","Head",
    "Clav.L","Arm.L","Fore.L","Hand.L","Thigh.L","Shin.L","Foot.L","Toe.L",
    "Clav.R","Arm.R","Fore.R","Hand.R","Thigh.R","Shin.R","Foot.R","Toe.R"
};
static_assert(std::size(names)==Bones);

void actor(bool male){
    Studio studio;
    studio.male=male;
    studio.build(0);
    const auto& model=studio.model;
    const auto& ix=model.indices;
    std::cout<<"{\"name\":\""<<(male?"Masculino":"Femenino")<<"\",\"bones\":[";
    for(int j=0;j<Bones;++j){
        auto p=studio.rig.bind(j,male);
        if(j)std::cout<<',';
        std::cout<<"[\""<<names[j]<<"\","<<studio.rig.parent(j)<<','<<p.x<<','<<-p.z<<','<<p.y<<']';
    }
    std::cout<<"],\"vertices\":[\n";
    for(size_t i=0;i<model.vertices.size();++i){
        const auto& v=model.vertices[i];
        if(i)std::cout<<",\n";
        std::cout<<'['<<v.p.x<<','<<-v.p.z<<','<<v.p.y<<','<<v.u<<','<<v.v<<','
                 <<(v.rgb&0xffffffu)<<','<<int(v.mat)<<','<<v.w.a<<','<<v.w.b<<','<<v.w.mix
                 <<','<<v.flex<<']';
    }
    std::cout<<"],\"faces\":[\n";
    // Mesh::quad emits (a,b,c), (c,d,a) into indices and records (a,b,c,d).
    // Consume only these exact pairs. Independent end caps stay triangles.
    size_t q=0;
    for(size_t i=0;i<ix.size();){
        if(i)std::cout<<',';
        if(q<model.quads.size() && i+6<=ix.size()){
            const auto& [a,b,c,d]=model.quads[q];
            std::array<uint32_t,6> pair={a,b,c,c,d,a};
            if(std::equal(pair.begin(),pair.end(),ix.begin()+i)){
                std::cout<<'['<<a<<','<<b<<','<<c<<','<<d<<"]\n";
                ++q;i+=6;
                continue;
            }
        }
        std::cout<<'['<<ix.at(i)<<','<<ix.at(i+1)<<','<<ix.at(i+2)<<"]\n";
        i+=3;
    }
    if(q!=model.quads.size())throw std::runtime_error("Quad/index order mismatch");
    std::cout<<"],\"quads\":"<<q<<",\"triangles\":"<<ix.size()/3-2*q<<'}';
}
}

int main(){
    std::ios::sync_with_stdio(false);
    std::cout<<std::setprecision(17)<<'[';
    actor(false);
    std::cout<<",\n";
    actor(true);
    std::cout<<"]\n";
    return !std::cout;
}
