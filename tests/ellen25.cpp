#include "atelier/ellen.hpp"
#include <cassert>
#include <fstream>
#include <iterator>
#include <cstdio>

int main(){
    using namespace atelier;
    std::ifstream file("app/src/main/assets/ellen.bin",std::ios::binary);
    std::vector<uint8_t> bytes(std::istreambuf_iterator<char>(file),{});
    Ellen m(bytes);
    Rig r;
    Draw d;
    r.update(false,0,.01);
    m.evaluate(d,r,0,0,0,0,0);
    assert(d.ellen && d.samples.size()==43101 && d.solid==106050 && m.indices==d.order);
    size_t faces[6]={};
    for(size_t i=0;i<m.vertices.size();++i){
        const auto& v=m.vertices[i]; auto s=d.samples[i];
        assert(float(v.p.x)==s.x && float(v.p.y)==s.y && float(v.p.z)==s.z);
        assert(s.u==v.u && s.v==v.v && float(v.n.x)==s.nx && float(v.n.y)==s.ny && float(v.n.z)==s.nz);
        double sum=0;
        for(auto w:v.weights)sum+=w;
        assert(std::abs(1.-sum)<2.e-5);
    }
    for(size_t i=0;i<d.solid;i+=3){
        auto mat=m.vertices.at(d.order[i]).material;
        for(int k=1;k<3;++k)assert(m.vertices.at(d.order[i+k]).material==mat);
        ++faces[mat-20];
    }
    size_t expected[]={3384,44,46,8032,20248,3596};
    assert(std::equal(std::begin(faces),std::end(faces),std::begin(expected)));
    double t=0,maximum=0;
    for(int action=0;action<5;++action)for(int k=0;k<60;++k){
        t+=1./30.;
        r.update(false,action,1./30.);
        m.evaluate(d,r,action,k%4,t,.8,.5);
        for(auto i:d.order)assert(i<d.samples.size());
        for(auto v:d.samples)assert(std::isfinite(v.x+v.y+v.z+v.nx+v.ny+v.nz));
        for(int j=1;j<263;++j){
            int p=m.parent[j];
            double error=std::abs(length(m.pose.position[j]-m.pose.position[p])-length(m.rest[j]-m.rest[p]));
            if(j>3)maximum=std::max(maximum,error);
        }
    }
    printf("V2: 43101 vertices, 6 index streams, 35350 triangles, 300 poses, max internal bone length change %.8f m\n",maximum);
    assert(maximum<1e-5);
}
