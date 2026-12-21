#include "urban.hpp"
#include <cassert>
#include <cstdio>

// A horizontal ray along the north entrance axis must cross the threshold
// without hitting a wall. This also detects accidentally sealed galleries.
static bool cutsDoor(city::P a,city::P b,city::P c,city::P eye,float reach){
    using namespace city;
    auto dot=[](P p,P q){return p.x*q.x+p.y*q.y+p.z*q.z;};
    P u=b-a,v=c-a,ray{0,0,-1},h=perpendicular(ray,v);
    float det=dot(u,h);
    if(std::abs(det)<1.e-7f)return false;
    P t=eye-a,r=perpendicular(t,u);
    float i=dot(t,h)/det,j=dot(ray,r)/det,z=dot(v,r)/det;
    return i>=0&&j>=0&&i+j<=1&&z>0&&z<reach;
}

int main(){
    using namespace city;
    for(unsigned k=0;k<7;++k){
        Mesh m;
        urban::Dice d{31*k};
        m.height=urban::Topography(d);
        urban::Builder b{m,d,urban::Character(k),.5f,0,0};
        b.block(-1,-1);b.block(-1,0);b.block(0,0);
        assert(m.triangles()<80000);
        unsigned panels[8]{};
        for(auto& vertex:m.vertices){
            if(vertex.group){
                assert(vertex.group>=112&&vertex.group<=119);
                ++panels[vertex.group-112];
            }
        }
        for(unsigned count:panels)assert(count==24);
        for(size_t j=0;j<m.indices.size();j+=3){
            auto p=[&](int i){return m.vertices.at(m.indices[j+i]).pos;};
            auto normal=perpendicular(p(1)-p(0),p(2)-p(0));
            assert(std::abs(normal.x)+std::abs(normal.y)+std::abs(normal.z)>.0000001f);
            for(float x:{-45.f,45.f}){
                P eye{x,m.ground(x,90)+2.10f,108};
                assert(!cutsDoor(p(0),p(1),p(2),eye,13));
            }
        }
        std::printf("style %u: %zu triangles, 8 detachable panels, entrances clear\n",k,m.triangles());
    }
}
