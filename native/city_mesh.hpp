#pragma once
#include <algorithm>
#include "cardstock.hpp"
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace city {
struct P {
    float x,y,z;
    P operator+(P b) const {return {x+b.x,y+b.y,z+b.z};}
    P operator-(P b) const {return {x-b.x,y-b.y,z-b.z};}
    P operator*(float k) const {return {x*k,y*k,z*k};}
};
inline P perpendicular(P a,P b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline P unitP(P a){return a*(1.f/std::max(.00001f,std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z)));}
enum Material : uint32_t {Solid=0, Facade=1, Glass=2, Brick=3, Roof=4, Asphalt=5, Tile=6, Grass=7, Soil=8, Leaf=9, Paint=10, Concrete=11, Metal=12, Water=13, Scan=14, Wood=15, Stone=16, Glow=17, Stucco=18, Photo=19, Banner=20, Valance=21, Curtain=22, Flap=23, Canopy=24, Coachwork=25, Windshield=26, Poster=27, Shade=28, Page=29, Rug=30, Relief=31, Shelves=32};
struct Vertex {P pos; float u,v; uint32_t style; uint8_t group=0,corner=0,node=0,axis=0;};
static_assert(sizeof(Vertex)==28);
struct Mesh {
    std::shared_ptr<int> identity=std::make_shared<int>(0);
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<uint8_t> texture,wall;
    std::function<float(float,float)> height;
    float runwayHeading=0,runwayLength=0;
    void motion(size_t firstVertex,unsigned group){
        for(size_t n=firstVertex;n<vertices.size();++n)vertices[n].group=group;
    }
    int key=0;
    float radius=380, target=0;
    float ground(float x,float z)const{return height?height(x,z):0.f;}
    // Keep raised pedestrian surfaces separate from the terrain used for
    // generating foundations, roadway and curb geometry.
    struct Pavement {float left,right,nearZ,farZ,rise;};
    std::vector<Pavement> pavements;
    struct Shop {P centre;int dx,dz,kind;uint32_t seed;float r,depth,split,display;bool rich;};
    std::vector<Shop> shops;
    struct Floor {float left,right,nearZ,farZ,height;};
    std::vector<Floor> floors;
    float loftZ=0;
    float footHeight(float x,float z)const{
        for(const auto& f:floors)
            if(x>=f.left&&x<=f.right&&z>=f.nearZ&&z<=f.farZ)return f.height;
        float y=ground(x,z);
        for(const auto& p:pavements)
            if(x>=p.left&&x<=p.right&&z>=p.nearZ&&z<=p.farZ)return y+p.rise;
        return y;
    }
    size_t triangles()const{return indices.size()/3;}
    void face(P a,P b,P c,P d,uint32_t rgb,Material mat,bool four){
        auto start=uint32_t(vertices.size());
        P n=perpendicular(b-a,c-a);
        float base=std::min({a.y,b.y,c.y,d.y});
        bool floor=std::abs(n.y)>std::max(std::abs(n.x),std::abs(n.z));
        auto add=[&](P p){
            float u=floor||std::abs(n.z)>std::abs(n.x)?p.x:p.z;
            vertices.push_back({p,u,floor?p.z:p.y-base,(mat<<24)|(rgb&0xffffffu)});
            if(four)vertices.back().corner=uint8_t(vertices.size()-start);
        };
        add(a);add(b);add(c);
        indices.insert(indices.end(),{start,start+1,start+2});
        if(four){add(d);indices.insert(indices.end(),{start,start+2,start+3});}
    }
    void tri(P a,P b,P c,uint32_t rgb,Material mat=Solid){face(a,b,c,c,rgb,mat,false);}
    void quad(P a,P b,P c,P d,uint32_t rgb,Material mat=Solid){face(a,b,c,d,rgb,mat,true);}
    // Across the grain, then down. Share the displacement and print
    // coordinates on both sides of every crease, including the end caps.
    void hang(P left,P right,uint32_t rgb,Cardstock::Profile profile,bool flip=false){
        uint8_t axis=std::abs(right.x-left.x)>std::abs(right.z-left.z)?0:1;
        if(flip)axis+=2;
        auto point=[&](P p,int i){return p-P{0,float(Cardstock::stock[profile].length*i/Cardstock::links),0};};
        for(int i=0;i<Cardstock::links;++i){
            auto start=vertices.size();
            quad(point(left,i),point(right,i),point(right,i+1),point(left,i+1),
                 rgb,Material(Banner+int(profile)));
            for(int k=0;k<4;k++){
                auto& v=vertices[start+k];
                v.node=uint8_t(i+(k>=2));v.axis=axis;
                v.u=k==1||k==2;v.v=float(v.node)/Cardstock::links;
            }
        }
    }
    void prism(P a,P b,P c,P d,P offset,uint32_t rgb,Material mat){
        auto top=(mat==Facade||mat==Glass||mat==Brick||mat==Stucco)?Concrete:mat;
        quad(a,b,c,d,rgb,top);
        quad(a+offset,b+offset,c+offset,d+offset,rgb,top);
        auto side=[&](P l,P r){quad(l,r,r+offset,l+offset,rgb,mat);};
        side(a,b);side(b,c);side(c,d);side(d,a);
    }
    void box(P a,P b,uint32_t rgb,Material mat=Solid){
        prism(a,{b.x,a.y,a.z},{b.x,a.y,b.z},{a.x,a.y,b.z},{0,b.y-a.y,0},rgb,mat);
    }
    void beam(P a,P b,float width,uint32_t rgb,Material mat=Metal){
        P axis=unitP(b-a),u=unitP(perpendicular(axis,std::abs(axis.y)>.8f?P{1,0,0}:P{0,1,0}))*(width*.5f);
        P v=perpendicular(axis,u);
        prism(a-u-v,a+u-v,a+u+v,a-u+v,b-a,rgb,mat);
    }
};
}
