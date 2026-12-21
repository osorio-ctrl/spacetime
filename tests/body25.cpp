#include "atelier/body.hpp"
#include "atelier/rig.hpp"
#include <cassert>
#include <cstdio>
#include <set>

namespace {
using namespace atelier;
void landmarks(bool male,int side) {
    Rig rig;
    auto b=side<0?ClavL:ClavR;
    // Check against the skeleton as well as against the measured silhouette.
    for(int j:{1,2,3,4,5,6}){
        Vec3 pivot=rig.bind(b+j,male);
        auto s=(j<4?anatomy::arm:anatomy::leg)(male,side,pivot.y);
        assert(std::abs(s.x-pivot.x)<1.e-10 && std::abs(s.z-pivot.z)<1.e-10);
        assert(s.w.b==b+j && std::abs(s.w.mix-.5)<.2);
    }
    auto wrist=anatomy::arm(male,side,.842);
    auto fore=anatomy::arm(male,side,1.015);
    assert(wrist.rx>.016 && wrist.rx<.66*fore.rx && wrist.rz<.76*fore.rz);
    assert(anatomy::leg(male,side,.341).rx>1.7*anatomy::leg(male,side,.136).rx);
}

void inspect(const Mesh& m,bool shortSleeve){
    std::set<std::pair<unsigned,unsigned>> edges;
    std::vector<std::vector<unsigned>> graph(m.vertices.size());
    for(size_t i=0;i<m.indices.size();i+=3){
        for(int j=0;j<3;++j){
            auto a=m.indices[i+j],b=m.indices[i+(j+1)%3];
            assert(a!=b && m.vertices.at(a).mat==m.vertices.at(b).mat);
            assert(edges.emplace(a,b).second);
            // No hidden 1 -> 0 checkerboard seam at the digits or thumb.
            assert(std::abs(m.vertices[a].u-m.vertices[b].u)<.14);
            assert(std::abs(m.vertices[a].v-m.vertices[b].v)<.18);
            graph[a].push_back(b);
            graph[b].push_back(a);
        }
        auto& a=m.vertices[m.indices[i]];
        auto& b=m.vertices[m.indices[i+1]];
        auto& c=m.vertices[m.indices[i+2]];
        assert(std::abs((b.u-a.u)*(c.v-a.v)-(b.v-a.v)*(c.u-a.u))>1.e-10);
    }
    int openSkin=0,openNail=0;
    for(auto [a,b]:edges)if(!edges.contains({b,a})){
        auto& v=m.vertices[a];
        if(v.mat==Skin){
            // The sole open skin rings are under the collar, head and cuffs.
            auto y=v.p.y;
            assert(y==m.vertices[b].p.y && (y==1.51||y==1.36||y==(shortSleeve?1.21:.905)));
            ++openSkin;
        }else ++openNail;
    }
    assert(openSkin==144 && openNail==220);
    for(unsigned i=0;i<m.vertices.size();++i){
        auto& v=m.vertices[i];
        assert(!graph[i].empty() && (v.mat==Skin||v.mat==Nail));
        assert(v.u>=0 && v.u<=1 && v.v>=0 && v.v<=1);
        auto w=v.w;
        assert(w.a>=0 && w.a<Bones && w.b>=0 && w.b<Bones);
        assert(w.mix>=0 && w.mix<=1 && length(v.p)<1.52);
        if(v.p.y<.807){
            assert(w.b==(v.p.x<0?HandL:HandR) && w.mix==1.);
        }
    }
    for(int side:{-1,1}){
        // A horizontal cut below the webs separates five tips and five nails.
        std::vector<bool> seen(m.vertices.size());
        std::vector<double> tips;
        int nails=0;
        for(unsigned i=0;i<seen.size();++i){
            auto& v=m.vertices[i];
            if(seen[i] || v.p.x*side<=0 || v.p.y>=.745)continue;
            std::vector<unsigned> component{i};
            seen[i]=true;
            Vec3 tip=v.p;
            for(size_t j=0;j<component.size();++j)for(auto k:graph[component[j]]){
                auto p=m.vertices[k].p;
                if(seen[k]||p.y>=.745)continue;
                seen[k]=true;
                component.push_back(k);
                if(p.y<tip.y)tip=p;
            }
            if(v.mat==Nail){
                assert(component.size()==42);
                ++nails;
            }else{
                tips.push_back(tip.y);
                if(tip.y<.67)assert(length(tip-Vec3{.30*side,.664,.043})<.012);
            }
        }
        std::sort(tips.begin(),tips.end());
        assert(tips.size()==5 && nails==5);
        constexpr double expected[]={.664,.673,.674,.692,.728};
        for(size_t i=0;i<5;++i)assert(std::abs(tips[i]-expected[i])<.001);
    }
}
void motion(const Mesh& m,bool male){
    std::vector<Vec3> points(m.vertices.size());
    for(int clip=0;clip<5;++clip){
        Rig rig;
        for(int frame=0;frame<24;++frame){
            rig.update(male,clip,movement::period[clip]/24);
            for(size_t i=0;i<points.size();++i){
                auto& v=m.vertices[i];
                Vec3 a=rig.transform(v.w.a,v.p), b=rig.transform(v.w.b,v.p);
                Vec3 p=a+(b-a)*v.w.mix;
                points[i]={float(p.x),float(p.y),float(p.z)};
            }
            for(size_t i=0;i<m.indices.size();i+=3){
                auto a=points[m.indices[i]],b=points[m.indices[i+1]],c=points[m.indices[i+2]];
                assert(length(cross(b-a,c-a))>1.e-10);
            }
        }
    }
}
}
int main(){
    for(bool male:{false,true}){
        for(int side:{-1,1})landmarks(male,side);
        for(int outfit:{0,3}){
            atelier::Mesh m;
            atelier::body(m,male,outfit);
            inspect(m,outfit==3);
            motion(m,male);
            std::printf("male=%d outfit=%d vertices=%zu triangles=%zu poses=120\n",
                        male,outfit,m.vertices.size(),m.indices.size()/3);
        }
    }
}
