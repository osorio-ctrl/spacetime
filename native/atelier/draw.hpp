#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
namespace atelier {
struct Sample {
    float x,y,z,u,v;
    uint32_t style;
    float nx,ny,nz;
    float bone;
};
static_assert(sizeof(Sample)==40);
struct Draw {
    bool ellen=false;
    std::vector<Sample> samples;
    std::vector<uint32_t> order;
    uint32_t solid=0;
    size_t vertexBytes()const{return samples.size()*sizeof(Sample);}
    size_t bytes()const{return vertexBytes()+order.size()*sizeof(uint32_t);}
};
}
