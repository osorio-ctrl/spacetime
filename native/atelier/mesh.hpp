#pragma once
#include "../math3.hpp"
#include <vector>
#include <algorithm>
#include <array>
#include <cstdint>

namespace atelier {
// Metres. Y up, +Z nose/feet forward. x<0 is suffix L here.
// y crown 1.700, chin 1.455, eyes 1.556, neck reaches 1.510.
// Head centre z=0, x radius .100, z rear -.112, cheek front .097.
// Shoulder (.165,1.358,0) male (.186,1.358,0), elbow (.24,1.083,0)
// wrist (.282,.842,.024), middle ends (.30,.664,.043).
// Hip(.089,.880,0), knee(.10,.478,.013), ankle(.106,.088,0).
// Male shares vertical landmarks. Absolute bind positions, no world scaling.
enum Bone {Pelvis, Spine, Chest, Neck, Head,
    ClavL, ArmL, ForeL, HandL, ThighL, ShinL, FootL, ToeL,
    ClavR, ArmR, ForeR, HandR, ThighR, ShinR, FootR, ToeR, Bones};
enum Mat {Skin, Face, Hair, Ink, Sclera, Iris, Glint, Lip, Cloth, Trim, Leather, Metal, Sole, Nail, Ear, Blush, Onizaki};
struct Weight {
    int a,b; double mix; // fraction assigned to b
    Weight(int bone=Pelvis):a(bone),b(bone),mix(0){}
    Weight(int first,int second,double blend):a(first),b(second),mix(std::clamp(blend,0.,1.)){}
};
struct Vertex { Vec3 p; double u,v; uint32_t rgb; Mat mat; Weight w; double flex; };
struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<std::array<uint32_t,4>> quads;
    uint32_t add(Vec3 p,double u,double v,uint32_t rgb,Mat mat,Weight w,double flex=0){
        vertices.push_back({p,u,v,rgb,mat,w,flex});return uint32_t(vertices.size()-1);
    }
    void tri(uint32_t a,uint32_t b,uint32_t c){indices.insert(indices.end(),{a,b,c});}
    void quad(uint32_t a,uint32_t b,uint32_t c,uint32_t d){
        quads.push_back({a,b,c,d});tri(a,b,c);tri(c,d,a);
    }
};
constexpr uint32_t skin=0xffe6d9;
}
