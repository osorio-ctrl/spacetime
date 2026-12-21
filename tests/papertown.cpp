#include "world.hpp"
#include "urban.hpp"
#include "transit.hpp"
#include <cassert>
#include <fstream>
#include <cstdio>

int main(){
    using namespace city;
    size_t total=0;
    for(unsigned i=0;i<12;i++){
        Mesh m;
        town(m,i*8.-23,i*18.-71,i%2?22000:11400000,13131*i+1);
        streets(m,13131*i+1);
        transport(m,13131*i+1);
        rail::build(m);
        Walls walls;
        walls.build(m);
        unsigned seen=0;
        for(auto s:m.shops){
            if(s.rich)seen|=1u<<s.kind;
            Vec3 dir{1.*s.dx,0,1.*s.dz},p{s.centre.x,s.centre.y+1.68,s.centre.z};
            // Walk the centre line from the street past both door frames.
            double distance=s.split+2;
            assert(length(walls.sweep(m,p-dir,dir*distance))>distance-.01);
            auto from=p-dir;
            from.y=m.footHeight(from.x,from.z)+1.68;
            assert(length(walls.sweep(m,from,dir*1.25))>1.24);
        }
        assert(m.shops.size()>=50&&seen==255u);
        total+=m.shops.size();
        assert(m.loftZ>185&&m.loftZ<189);
        float z=m.loftZ-1, y=m.footHeight(49,z), base=y;
        for(int k=1;k<=80;++k){
            assert(length(walls.sweep(m,{49,y+1.68,z},{0,0,-.1}))>.099);
            z-=.1f;
            float next=m.footHeight(49,z);
            assert(next>=y&&next-y<.18f);
            y=next;
        }
        assert(std::abs(y-base-3.06f)<.001);
    }
    assert(rail::position(0)==-320&&rail::position(6)==-320&&rail::position(28)==0);
    assert(rail::position(50)==320&&rail::position(56)==320&&rail::position(100)==-320);
    const auto files=[](const char* name){
        std::ifstream f(std::string("app/src/main/assets/")+name,std::ios::binary);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{});
    };
    World w;
    w.load(files);
    auto visit=[&](int key){
        w.gesture(30,key);
        return w.step(.02,900,540);
    };
    auto block=visit(1).cityMesh;
    assert(block&&block->key==1);
    int count[2]={};
    for(auto v:block->vertices)if(v.group==57||v.group==58)++count[v.group-57];
    assert(count[0]>1000&&count[1]>1000);
    float shifts[64][4];
    moveTraffic(*block,28,1,shifts);
    assert(shifts[57][2]==0&&shifts[58][2]==-rail::position(47));
    for(int k=-15;k>=-28;--k)assert(visit(k).cityMesh==block);
    w.gesture(35);
    auto player=w.step(.02,900,540);
    assert(player.cityMesh==block&&player.geoView[3]==1);
    assert(std::abs(player.obj[0].pos[0]-45)<.01&&std::abs(player.obj[0].pos[2]-block->loftZ+.7)<.01);
    for(int k=150001;k<=150009;k++){
        auto m=visit(k).cityMesh;
        assert(m&&m->key==k&&m->triangles()>=13000&&m->triangles()<14100);
        assert(m->vertices[0].style>>24==Relief);
        for(auto v:m->vertices)assert(std::isfinite(v.pos.x+v.pos.y+v.pos.z));
        for(auto j:m->indices)assert(j<m->vertices.size());
    }
    printf("%zu walkable layouts, 12 lofts, both trains, 9 PCF1 surveys\n",total);
}
