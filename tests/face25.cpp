#include "atelier/face.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <map>
#include <utility>

int main(){
    using namespace atelier;
    Mesh reference;
    face(reference,true);
    for(bool male:{true}){
        double area=1.;
        for(int iteration=0;iteration<=8;++iteration){
            Mesh m;
            face(m,male,iteration/8.);
            assert(m.indices==reference.indices);
            assert(m.quads==reference.quads);
            assert(m.vertices.size()==reference.vertices.size());
            std::map<std::pair<unsigned,unsigned>,int> skinEdges;
            double minY=2,maxY=0;
            auto point=[&](unsigned id){
                auto& v=m.vertices.at(id);
                assert(v.w.a==Head&&v.w.b==Head);
                assert(std::isfinite(v.u)&&std::isfinite(v.v));
                assert(std::abs(v.p.x)<.122&&std::abs(v.p.z)<.125);
                if(v.mat==Iris)assert(v.u>=-.001&&v.u<=1.001&&v.v>=-.001&&v.v<=1.001);
                if(v.mat==Sclera){
                    minY=std::min(v.p.y,minY);
                    maxY=std::max(v.p.y,maxY);
                }
                return Vec3{float(v.p.x),float(v.p.y),float(v.p.z)};
            };
            double irisArea=0;
            for(size_t i=0;i<m.indices.size();i+=3){
                unsigned a=m.indices[i],b=m.indices[i+1],c=m.indices[i+2];
                Vec3 p=point(a),q=point(b),r=point(c);
                Vec3 n=cross(q-p,r-p);
                assert(length(n)>0);
                if(m.vertices[a].mat==Iris){
                    assert(n.z>0);
                    irisArea+=.5*n.z;
                }
                if(m.vertices[a].mat==Face){
                    ++skinEdges[{a,b}];++skinEdges[{b,c}];++skinEdges[{c,a}];
                }
            }
            for(auto& [edge,count]:skinEdges){
                assert(count==1);
                assert(skinEdges.at({edge.second,edge.first})==1);
            }
            if(!iteration)assert(maxY-minY>.016&&maxY-minY<.025);
            assert(irisArea<area);
            area=irisArea;
        }
        assert(area<1.5e-6);
        std::printf("male=%d blink topology stable over 9 samples, %zu triangles\n",
                    male,reference.indices.size()/3);
    }
}
