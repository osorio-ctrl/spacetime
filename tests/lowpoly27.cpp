#include "atelier/studio.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>

using namespace atelier;

int main(){
    Studio studio;
    for(int who:{3,4}){
        std::ifstream in(who==3?"app/src/main/assets/luna.bin":"app/src/main/assets/sol.bin",std::ios::binary);
        std::vector<uint8_t> bytes(std::istreambuf_iterator<char>(in),{});
        studio.low=std::make_unique<LowPoly>();
        studio.low->load(bytes,who==4);
        studio.choose(1,who);
        studio.step(.1,.5625);
        auto& draw=studio.draw;
        assert(!draw.ellen && draw.solid==draw.order.size() && draw.solid>0 && draw.solid<9000*3);
        for(size_t i=0;i<draw.solid;i+=3){
            auto point=[&](size_t k){
                auto p=draw.samples.at(draw.order[i+k]);
                return Vec3{p.x,p.y,p.z};
            };
            assert(length(cross(point(1)-point(0),point(2)-point(0)))>1e-12);
        }
        double t=studio.clock;
        auto first=draw.samples;
        for(int f=0;f<4;f++){
            studio.choose(7,f);
            studio.step(.2,.5625);
        }
        assert(studio.clock==t && first.size()==draw.samples.size());
        assert(!std::memcmp(first.data(),draw.samples.data(),draw.vertexBytes()));
        studio.choose(6,1);
        studio.step(.1,.5625);
        assert(draw.order.size()>draw.solid);
        for(auto i:draw.order)assert(i<draw.samples.size());
        printf("%d: %u triangles, static through all four framings, wireframe OK\n",who,draw.solid/3);
        bytes.pop_back();
        bool bad=false;
        try{studio.low->load(bytes,false);}catch(const std::runtime_error&){bad=true;}
        assert(bad);
        studio.choose(8,0);
        studio.choose(0,0);
        studio.step(.1,.5625);
        assert(draw.order.size()>draw.solid);
    }
    studio.choose(1,0);
    assert(!studio.low);
}
