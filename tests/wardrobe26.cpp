#include "atelier/ellen.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <string>

using namespace atelier;
std::vector<uint8_t> asset(const char* name){
    std::ifstream f(std::string("app/src/main/assets/")+name,std::ios::binary);
    assert(f);
    return {std::istreambuf_iterator<char>(f),{}};
}
int main(){
    Ellen actor(asset("ellen.bin"));
    actor.dress(asset("looks.bin"));
    assert(actor.indices.size()==35350*3);
    assert(actor.visible[5].size()==(35350-1572)*3);
    std::set<size_t> unique;
    size_t contacts=0;
    for(int style=0;style<6;++style){
        auto& lines=actor.visible[style];
        for(auto i:lines)assert(actor.regions[i]!=1);
        Rig rig;
        Draw d;
        const auto& g=actor.wardrobe;
        double maxViolation=0;
        if(style<5){
            const auto& mesh=g.clothes[style];
            assert(unique.insert(mesh.points.size()).second);
            for(auto [a,b,c,e]:mesh.quads){
                Vec3 p=mesh.points[a].bind,q=mesh.points[b].bind,r=mesh.points[c].bind,s=mesh.points[e].bind;
                assert(length(cross(q-p,r-p))>1e-12);
                assert(length(cross(r-p,s-p))>1e-12);
            }
        }
        for(int k=0;k<100;++k){
            double t=k/30.;
            int move=k/20;
            rig.update(false,move,1./30.);
            actor.evaluate(d,rig,move,k==0?1:0,t,k>15?.92:0,k>=74?.8:0,style,k>40?.87:0);
            assert(d.solid==lines.size()+(style==5?0:6*g.clothes[style].quads.size()));
            for(auto i:d.order)assert(i<d.samples.size());
            for(auto& v:d.samples)assert(std::isfinite(v.x+v.y+v.z+v.nx+v.ny+v.nz)&&std::abs(v.y)<3);
            if(style==5)continue;
            const auto& piece=g.clothes[style];
            for(size_t i=0;i<piece.points.size();++i){
                auto& v=piece.points[i];
                if(!v.inside)continue;
                size_t j=v.inside-1;
                Vec3 n=normalized({v.bind.x,0,v.bind.z});
                double target=std::clamp(.42*dot(v.bind-piece.points[j].bind,n),0.,.006);
                double actual=dot(g.pos[i]-g.pos[j],actor.pose.rotation[3].apply(n));
                maxViolation=std::max(maxViolation,target-actual);
                ++contacts;
            }
        }
        assert(maxViolation<1.e-8);
        printf("Look %d: 100 poses, %zu garment quads, max paired layer deficit %.3g m\n",
             style,style==5?size_t(0):g.clothes[style].quads.size(),maxViolation);
    }
    assert(contacts>10000);
    printf("Tested %zu paired layer constraints. All six tail masks active.\n",contacts);
}
