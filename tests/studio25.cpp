#include "atelier/studio.hpp"
#include <cassert>
#include <cstdio>
using namespace atelier;

int main(){
    Mesh face;
    importedHead(face);
    assert(face.vertices.size()==2399 && face.quads.size()==1720);
    assert(face.indices.size()==3824*3);
    double minZ=1,maxZ=-1,backNeck=2;
    for(const auto& v:face.vertices){
        minZ=std::min(minZ,v.p.z); maxZ=std::max(maxZ,v.p.z);
        if(v.p.z<-.035)backNeck=std::min(backNeck,v.p.y);
    }
    assert(std::abs(maxZ-minZ-.228005)<1.e-6 && backNeck<1.41);
    Studio s;
    size_t count=0,largest=0;
    for(int sex:{0,1})for(int hair=0;hair<3;++hair)for(int outfit=0;outfit<22;++outfit){
        s.choose(1,sex); s.choose(2,hair); s.choose(3,outfit);
        s.choose(4,outfit%5); s.choose(5,outfit%4); s.choose(6,hair);
        auto f=s.step(.033,.5625);
        assert(f.portrait && s.draw.solid==s.model.indices.size());
        largest=std::max(largest,s.points.size());
        for(auto& v:s.model.vertices){
            assert(std::isfinite(v.u) && std::isfinite(v.v));
            assert(v.w.a>=0 && v.w.a<Bones && v.w.b>=0 && v.w.b<Bones);
            assert(v.w.mix>=0 && v.w.mix<=1);
        }
        for(auto i:s.draw.order)assert(i<s.draw.samples.size());
        for(size_t j=0;j<s.draw.solid;j+=3){
            auto a=s.points.at(s.draw.order[j]),b=s.points.at(s.draw.order[j+1]),c=s.points.at(s.draw.order[j+2]);
            assert(length(a)<2.5 && length(b)<2.5 && length(c)<2.5);
            assert(length(cross(b-a,c-a))>0.);
        }
        ++count;
    }
    s.choose(8,0);
    assert(!s.active && s.draw.samples.empty() && s.points.empty());
    printf("Onizaki depth %.2f mm, back neck %.3f m, %zu combinations, max %zu vertices\n",
           (maxZ-minZ)*1000.,backNeck,count,largest);
}
