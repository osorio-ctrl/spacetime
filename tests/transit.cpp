// c++ -std=c++20 -O2 -Inative tests/transit.cpp -o build/transit && build/transit
#include "transit.hpp"
#include "urban.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace city;
static void validate(const Mesh& m){
    assert(m.triangles()<65000 && m.triangles()>0);
    for(auto v:m.vertices){
        assert(v.group<64 && std::isfinite(v.pos.x+v.pos.y+v.pos.z));
        assert(std::isfinite(v.u+v.v));
    }
    for(auto i:m.indices)assert(i<m.vertices.size());
    for(size_t i=0;i<m.indices.size();i+=3){
        auto a=m.vertices[m.indices[i]],b=m.vertices[m.indices[i+1]],c=m.vertices[m.indices[i+2]];
        assert(a.group==b.group&&b.group==c.group);
        auto n=perpendicular(b.pos-a.pos,c.pos-a.pos);
        assert(std::abs(n.x)+std::abs(n.y)+std::abs(n.z)>1.e-8f);
    }
}
static void testTraffic(){
    Mesh m;
    urban::Dice rng{514};
    m.height=urban::Topography(rng);
    m.key=3;
    transport(m,9471);
    validate(m);
    float shift[64][4],second[64][4];
    for(int j=-100;j<=2000;++j){
        double t=j*.1;
        moveTraffic(m,t,1,shift);
        for(int i=1;i<=48;++i){
            float x=(i%2?-1:1)*transit::lane,z=shift[i][2];
            assert(std::abs(z)<=396);
            assert(std::abs(shift[i][1]+m.ground(x,0)-m.ground(x,z))<1.e-5f);
            for(int k=i+2;k<=48;k+=2)assert(std::abs(shift[k][2]-z)>20);
        }
        for(int i=49;i<=56;++i){
            assert(std::abs(shift[i][2])<=386 && std::abs(shift[i][1])<.034f);
            for(int k=i+2;k<=56;k+=2)assert(std::abs(shift[i][2]-shift[k][2])>175);
        }
        moveTraffic(m,t,0,second);
        for(int i=1;i<=48;++i)assert(second[i][1]<-1000);
        moveTraffic(m,t,1,second);
        assert(!std::memcmp(shift,second,sizeof shift));
    }
    std::printf("canal, ships and road traffic %zu triangles, 2101 times sampled\n",m.triangles());
}

static void testRunway(float heading,float length,float width,bool jet){
    Mesh m;
    m.key=300001;
    airport(m,heading,length,width,571,"17/35",jet?"ASP":"GRASS",jet);
    validate(m);
    float shift[64][4];
    float a=heading*transit::pi/180;
    auto along=[&](){return shift[1][0]*std::sin(a)-shift[1][2]*std::cos(a);};
    moveTraffic(m,0,.72f,shift);
    float s=along();
    assert(std::abs(s+std::min(100.f,length*.18f))<.001f);
    assert(shift[1][1]==0);
    for(int j=1;j<=18*60;++j){
        moveTraffic(m,j/60.,.72f,shift);
        assert(std::abs(shift[1][0]*std::cos(a)+shift[1][2]*std::sin(a))<.001f);
        assert(along()>s);
        s=along();
        if(s<0)assert(shift[1][1]==0);
        if(s>100)assert(shift[1][1]>3);
    }
    if(jet)assert(shift[2][1]>shift[1][1]+2);
    std::printf("heading %.1f deg, %g x %g m, %zu triangles, climb %.2f m after 18 s\n",
                heading,length,width,m.triangles(),shift[1][1]);
}
int main(){
    testTraffic();
    testRunway(68.371f,2200.05f,45.11f,true);
    testRunway(0,4999.94f,199.95f,true);
    testRunway(180,49.99f,2.44f,false);
    testRunway(270,800,18,false);
}
