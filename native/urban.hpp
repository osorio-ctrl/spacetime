#pragma once
#include "city_mesh.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace city {
namespace urban {
using Ink=std::uint32_t;
constexpr float pi=3.14159265f;
struct Dice {
    Ink state;
    Ink operator()(){
        state+=0x9e3779b9u;
        Ink a=state;
        a=(a^(a>>16))*0x7feb352du;
        a=(a^(a>>15))*0x846ca68bu;
        return a^(a>>16);
    }
    float unit(){return float((*this)()>>8)/16777216.f;}
    float between(float a,float b){return a+(b-a)*unit();}
    int choose(int n){return int((*this)()%unsigned(n));}
    template<size_t N> Ink color(const Ink (&table)[N]){return table[choose(int(N))];}
};

// Piecewise planar slopes. Breaks pass through courtyard centres, never
// through junctions. The street mesh and the camera sample the same model.
struct Topography {
    float x[12]{},z[11]{};
    float operator()(float a,float b)const{
        float u=std::clamp(a/90.f+5.5f,0.f,10.9999f);
        float v=std::clamp(b/90.f+5.f,0.f,9.9999f);
        int i=int(u),j=int(v);
        return x[i]+(x[i+1]-x[i])*(u-i)+z[j]+(z[j+1]-z[j])*(v-j);
    }
    explicit Topography(Dice& d){
        float slope=d.between(.52f,1.55f);
        for(int i=1;i<12;i++)x[i]=x[i-1]+d.between(-slope,slope);
        for(int j=1;j<11;j++)z[j]=z[j-1]+d.between(-slope,slope);
        float origin=(*this)(0,0);
        for(float& value:x)value-=origin;
    }
};

enum Character {Atlantic,Pacific,OldTown,Coastal,Desert,Tropical,Alpine};
inline Character vernacular(double lat,double lon){
    if(lon>=94 && lat>20)return Pacific;
    if(lat>12&&lat<41&&lon>-18&&lon<80)return Desert;
    if(lat>47&&lon>-15&&lon<44)return lat>55?Alpine:OldTown;
    if(lon<-39&&lat>27)return Atlantic;
    if(std::abs(lat)<24)return Tropical;
    if((lon>-18&&lon<45&&lat<47)||lon<-40)return Coastal;
    return Atlantic;
}
inline float streetX(int i){return i%3==0?7.5f:5.f;}
inline float streetZ(int j){return (j+1)%3==0?7.5f:5.f;}
constexpr float curb=.14f;
struct Builder {
    Mesh& m;
    Dice rng;
    Character style;
    float density,coreX,coreZ;

    P floor(float x,float z,float h=curb)const{return {x,m.ground(x,z)+h,z};}
    void patch(float a,float b,float l,float r,Ink rgb,Material mat,float lift=curb){
        m.quad(floor(a,l,lift),floor(a,r,lift),floor(b,r,lift),floor(b,l,lift),rgb,mat);
    }
    void kerb(float x,float z,float u,float v){
        m.quad(floor(x,z,0),floor(u,v,0),floor(u,v),floor(x,z),0xa09887,Concrete);
    }
    void streets(){
        for(int i=-5;i<=5;++i)for(int j=-5;j<=4;++j){
            float a=i*90.f,b=j*90.f+45,x=streetX(i),z=streetZ(j);
            patch(a-x,a+x,b-z,b+z,0x545458,Asphalt,0);
            if(j<4){
                patch(a-x,a+x,b+z,b+45,0x505156,Asphalt,0);
                patch(a-x,a+x,b+45,b+90-streetZ(j+1),0x505156,Asphalt,0);
            }
            if(i<5){
                patch(a+x,a+45,b-z,b+z,0x565658,Asphalt,0);
                patch(a+45,a+90-streetX(i+1),b-z,b+z,0x565658,Asphalt,0);
            }
        }
    }
    // Four-sided terrain cells split at both height break lines.
    void plaza(float x,float z,int i,int j,bool park,bool works){
        float xx[]={x-45+streetX(i),x-41+streetX(i),x,x+41-streetX(i+1),x+45-streetX(i+1)};
        float zz[]={z-45+streetZ(j),z-41+streetZ(j),z,z+41-streetZ(j+1),z+45-streetZ(j+1)};
        m.pavements.push_back({xx[0],xx[4],zz[0],zz[4],curb});
        for(int u=0;u<4;u++)for(int v=0;v<4;v++){
            bool walk=(u==0||u==3||v==0||v==3);
            bool green=park||(!works&&density<.43f);
            Ink color=walk?0xb4aea0:works?0x99816a:green?(style==Desert?0x918752:0x648049):0x918d83;
            patch(xx[u],xx[u+1],zz[v],zz[v+1],color,walk?Tile:works?Soil:green?Grass:Concrete);
        }
        for(int n=0;n<4;n++){
            kerb(xx[n],zz[0],xx[n+1],zz[0]);kerb(xx[n],zz[4],xx[n+1],zz[4]);
            kerb(xx[0],zz[n],xx[0],zz[n+1]);kerb(xx[4],zz[n],xx[4],zz[n+1]);
        }
    }

    // Tapered polygonal drum with an optional flat cap. No hidden bottom.
    void drum(P p,float r,float r2,float h,Ink rgb,Material mat,int n,bool cap=true){
        P c=p+P{0,h,0};
        P u{1,0,0};
        for(int i=1;i<=n;i++){
            float a=2*pi*i/n;
            P v{std::cos(a),0,std::sin(a)};
            if(r2==0)m.tri(p+u*r,p+v*r,c,rgb,mat);
            else{
                m.quad(p+u*r,p+v*r,c+v*r2,c+u*r2,rgb,mat);
                if(cap)m.tri(c+u*r2,c+v*r2,c,rgb,mat);
            }
            u=v;
        }
    }
    void tree(float x,float z,float height,bool detail){
        static constexpr Ink colors[]={0x435f36,0x4f6736,0x365640,0x667537,0x728543,0x4c712f};
        P p=floor(x,z);Ink color=rng.color(colors);
        m.beam(p,p+P{0,.67f*height,0},.035f*height,0x654d37,Wood);
        bool palm=style==Tropical||style==Desert;
        if(palm){
            P top=p+P{0,.66f*height,0};
            for(int i=0;i<8;i++){
                float a=i*2.4f;
                P v{std::cos(a),0,std::sin(a)},w{-v.z,0,v.x};
                P k=top+v*(.15f*height)+P{0,.11f*height,0};
                P b=top+v*(.32f*height)+P{0,height*rng.between(-.13f,.10f),0};
                m.quad(top,k-w*(.054f*height),b,k+w*(.054f*height),rng.color(colors),Leaf);
            }
        }else if(style==Alpine||rng.unit()<.15f){
            drum(p+P{0,height*.21f,0},height*.235f,0,height*.79f,color,Leaf,7);
        }else{
            int n=detail?7:5;
            float r=height*rng.between(.22f,.334f);
            drum(p+P{0,height*.30f,0},r*.36f,r,height*.29f,color,Leaf,n,false);
            drum(p+P{0,height*.59f,0},r,r*.48f,height*.295f,color,Leaf,n);
            if(detail){
                Ink shade=rng.color(colors);
                for(int i=0;i<4;i++){
                    float a=i*2.40f+.71f*x;
                    P branch=p+P{r*.7f*std::cos(a),height*(.39f+.041f*i),r*.7f*std::sin(a)};
                    drum(branch,r*.35f,r*.59f,.21f*height,i%2?shade:color,Leaf,5,false);
                    drum(branch+P{0,.21f*height,0},r*.59f,r*.225f,height*.22f,color,Leaf,5);
                }
            }
        }
    }
    void garden(float x,float z,int level){
        // Crossing paths and a low octagonal reflecting pool.
        for(int n=-1;n<=0;n++){
            float a=x+31*n,b=a+31,l=z+31*n,r=l+31;
            for(int k=-1;k<=0;k++){
                patch(a,b,z+k*1.7f,z+(k+1)*1.7f,0xc8bca1,Tile,.163f);
                patch(x+k*1.7f,x+(k+1)*1.7f,l,r,0xc8bca1,Tile,.171f);
            }
        }
        drum(floor(x,z),5.4f,5.4f,.44f,0xbebbb0,Stone,12);
        drum(floor(x,z,.58f),4.9f,4.9f,.046f,0x408d91,Water,12);
        drum(floor(x,z,.63f),.99f,.42f,1.2f,0x918273,Stone,8);
        for(int i=0;i<25;i++){
            float a=rng.between(6,30),b=rng.between(6,30);
            tree(x+(i&1?a:-a),z+(i&2?b:-b),rng.between(5,14),level>=2);
        }
    }

    struct Lot {
        Mesh& m;
        float x,z;
        int dx,dz; // inward normal
        P at(float u,float y,float v) const{return {x+v*dx+u*dz,y,z+v*dz-u*dx};}
        void block(float u,float y,float v,float w,float h,float d,Ink color,Material mat)const{
            P a=at(u-w*.5f,y,v),b=at(u+w*.5f,y+h,v+d);
            m.box({std::min(a.x,b.x),y,std::min(a.z,b.z)},
                  {std::max(a.x,b.x),y+h,std::max(a.z,b.z)},color,mat);
        }
        void hip(float width,float depth,float y,float h,float end,Ink color)const{
            float s=width*.5f+.36f;
            P a=at(-s,y,-.39f),b=at(s,y,-.39f),c=at(s,y,depth+.39f),d=at(-s,y,depth+.39f);
            P e=at(-s+end,y+h,depth*.5f),f=at(s-end,y+h,depth*.5f);
            m.quad(a,b,f,e,color,Roof);m.quad(c,d,e,f,color,Roof);
            m.tri(b,c,f,color,Roof);m.tri(d,a,e,color,Roof);
        }
    };
    void fitOut(Lot lot,float w,float d,float base,Ink paint,Ink trim,Dice plan,bool rich);
    void building(Lot lot,float w,float d,int level,float business,int floors,bool tower);
    void beacon(float x,float z,int n,bool twins){
        float base=m.ground(x,z)+.62f;
        m.box({x-24,base-2,z-17},{x+24,base+6.4f,z+17},0xb7b7b0,Facade);
        m.box({x-24.7f,base+6.4f,z-17.7f},{x+24.7f,base+7,z+17.7f},0x73757b,Metal);
        base+=7;
        if(twins){
            for(float s:{-1.f,1.f}){
                int floors=n+(s>0?0:6);
                float y=base+floors*3.2f,a=x+s*13;
                m.box({a-8,base,z-12},{a+8,y,z+12},0x385c6a,Glass);
                for(float side:{-1.f,1.f}){
                    float edge=a+side*7.5f;
                    m.box({edge-1,base,z-12.45f},{edge+1,y+3.2f,z+12.45f},0xb3b6b6,Metal);
                }
                m.box({a-5,y,z-7},{a+5,y+4,z+7},0x677984,Concrete);
            }
            float bridge=base+3.2f*int(n*.72f);
            m.box({x-6,bridge,z-3},{x+6,bridge+6.4f,z+3},0x566678,Glass);
            m.box({x-6,bridge+6.4f,z-3.18f},{x+6,bridge+6.97f,z+3.18f},0xb0b0b2,Metal);
        }else{
            // A ring of glass bays with a progressively recessed crown.
            P p{x,base,z};
            for(int tier=0;tier<3;++tier){
                float radius=15.f-2.37f*tier;
                float h=3.2f*std::max(4,int(n*(.64f-.208f*tier)));
                drum(p,radius,radius,h,0x477483,Glass,14,false);
                p.y+=h;
                drum(p,radius+.32f,radius+.32f,1.18f,0x989fa1,Metal,14);
                p.y+=1.18f;
            }
            drum(p,8,3,12,0xa3b3be,Metal,14);
            drum(p+P{0,12,0},1.f,0,21,0xc7c9c6,Metal,8);
        }
    }
    void block(int i,int j);
    void outskirts();
};
#include "shopfront.inl"
inline void Builder::building(Lot lot,float w,float d,int level,float business,int floors,bool tower){
    static constexpr Ink paints[][6]={
        {0x997568,0xa79885,0xad604b,0xb7b9b7,0xdacfb9,0x91634b},
        {0xc5c7cc,0xcfbeae,0xb69e8a,0x9ba7a7,0xd6c4a5,0xe8e4de},
        {0xd6cbb0,0xcda996,0xb7c3bd,0xe3d1b3,0xe3d8c0,0xd8b395},
        {0xf1e3c5,0xeac6a3,0xe4d5bb,0xb9d3cc,0xebd0b6,0xe9e2d4},
        {0xe4cba9,0xd5ad8c,0xbd936d,0xd1bb96,0xf4e5c4,0xdcb892},
        {0xa7c4a4,0xf3dfc4,0xcc927c,0x92b5c3,0xe4c086,0xf0e2ce},
        {0xcdc5b2,0x924f46,0xdac991,0x91a4ac,0xa7977f,0xe3dbcf}
    };
    static constexpr Ink glass[]={0x416179,0x486e7f,0x61848f,0x35526a,0x556474,0x39525a};
    static constexpr Ink slate[]={0x555965,0x494d51,0x697483,0x675d59};
    static constexpr Ink tile[]={0x995441,0xae6047,0x9c5839,0xc17b57};
    static constexpr Ink cloth[]={0x23685d,0x844233,0x324256,0xbb7d34,0xc6b690};
    const bool office=tower||(floors>6&&rng.unit()<business*.57f);
    const bool pitched=!office&&floors<7&&style!=Desert&&style!=Pacific&&
            (style==OldTown||style==Alpine||rng.unit()<(floors<3?.86f:.29f));
    Ink facade=office?rng.color(glass):rng.color(paints[style]);
    Material wall=office?Glass:style==Atlantic&&rng.choose(3)!=0?Brick:floors<3?Stucco:Facade;
    Ink trim=office?0x5f6a71:0xe5d8be;
    float lo=1000,base=-1000;
    for(float u:{-.5f*w,0.f,.5f*w})for(float v:{0.f,.5f*d,d}){
        auto p=lot.at(u,0,v);float y=m.ground(p.x,p.z)+curb;
        lo=std::min(lo,y);base=std::max(base,y);
    }
    base+=.067f;
    float h=3.2f*floors,y=base+h;
    // Embed the footing into the slope without shearing the facade UVs.
    if(level>=1)lot.block(0,lo-.10f,-.064f,w+.128f,base-lo+.12f,d+.128f,0x908c84,Stone);
    else base=lo-.04f;
    // Additional roof profiles break the repetitive horizontal skyline.
    Dice plan{rng.state^0x7adab327u};
    bool open=!tower&&w>=10&&d>=10&&(level>=2||(level==1&&plan.choose(3)==0));
    if(open){
        auto corner=lot.at(-w/2,0,0),other=lot.at(w/2,0,d);
        m.floors.push_back({std::min(corner.x,other.x),std::max(corner.x,other.x),
                            std::min(corner.z,other.z),std::max(corner.z,other.z),base+.02f});
        fitOut(lot,w,d,base+.02f,facade,trim,plan,level>=2);
        if(floors>1)lot.block(0,base+3.18f,0,w,h-3.18f,d,facade,wall);
    }else lot.block(0,base,0,w,y-base,d,facade,wall);

    if(!tower&&level>0){
        int shape=plan.choose(5);
        if(shape==0||shape==1){
            // Offset oriel or twin display bays, with a folded metal canopy.
            for(float s:{-1.f,1.f}){
                if((shape==1&&s>0)||floors<2)continue;
                float u=s*w*.27f,a=std::min(w*.31f,4.2f),rise=std::min(12.8f,h-3.2f);
                lot.block(u,base+3.2f,-.87f,a,rise,.88f,facade,wall);
                lot.block(u,base+3.2f+rise,-.96f,a+.21f,.17f,1.08f,trim,Metal);
                for(float z:{-1.f,1.f})lot.block(u+z*(a/2-.09f),base+3.21f,-.92f,.18f,rise,.15f,trim,Wood);
            }
        }else if(shape==2&&floors>1){
            for(float s:{-1.f,1.f})
                lot.block(s*(w*.5f-.48f),base+3.21f,-.50f,.48f,h-2.92f,.58f,trim,Stone);
            lot.block(0,y,-.37f,w,.56f,.46f,facade,Solid);
        }
        if((pitched||floors<4)&&level>=2){
            float peak=std::min(w*.17f,2.8f);
            auto a=lot.at(-w*.44f,y,-.39f),b=lot.at(w*.44f,y,-.39f),c=lot.at(0,y+peak,-.39f);
            m.tri(a,b,c,facade);
            m.beam(a,c,.18f,trim,Wood);m.beam(b,c,.18f,trim,Wood);
            lot.block(0,y+.19f,-.48f,.94f,peak*.43f,.13f,0x374254,Solid);
            lot.block(0,y+.17f,-.52f,.095f,peak*.46f,.08f,trim,Wood);
            for(float s:{-1.f,1.f}){
                auto e=lot.at(s*w*.44f,y,-.39f);
                m.quad(e,c,c+P{float(lot.dx)*d*.33f,0,float(lot.dz)*d*.33f},
                       e+P{float(lot.dx)*d*.33f,0,float(lot.dz)*d*.33f},0x974029,Roof);
            }
        }
    }

    if(tower){
        // Setbacks, vertical piers and an off-axis mechanical crown.
        int top=std::max(3,floors/4);
        float rise=3.2f*top;
        lot.block(0,y-.04f,1.25f,w-2.5f,rise+.04f,d-2.5f,facade,Glass);
        for(float s:{-1.f,1.f}){
            lot.block(s*(w*.5f-.84f),base,-.39f,1.f,h+1.5f,d+.78f,trim,Metal);
            lot.block(s*(w*.5f-2.4f),y,.76f,.67f,rise+2.4f,d-1.52f,trim,Metal);
        }
        y+=rise;
        lot.block(0,y-.1f,1.07f,w-2.1f,.67f,d-2.14f,0xa1a7aa,Metal);
        lot.block(w*.1f,y+.57f,d*.28f,w*.46f,4.8f,d*.45f,trim,Metal);
        if(rng.choose(3)!=0){
            auto p=lot.at(w*.1f,y+5.37f,d*.53f);
            drum(p,1.46f,.47f,5.8f,trim,Metal,8);
            drum(p+P{0,5.8f,0},.38f,0,rng.between(9,27),0xb3b1ae,Metal,6);
        }
    }else if(pitched){
        float rise=std::min(d*.29f,rng.between(1.9f,4.95f));
        lot.hip(w,d,y,rise,std::min(d*.34f,w*.34f),style==Coastal||style==Tropical?rng.color(tile):rng.color(slate));
        if(level>0)lot.block(w*.22f,y,d*.36f,.81f,rise+.71f,.84f,0x926c59,Stone);
        if(level>1&&style==OldTown){
            for(float pos=-w*.5f+2.6f;pos<w*.5f-1.6f;pos+=5.f){
                lot.block(pos,y+.12f,1.25f,1.74f,rise*.56f,2.45f,trim,Concrete);
                lot.block(pos,y+.81f,1.21f,1.13f,rise*.28f,.08f,0x374e5b,Metal);
            }
        }
    }else{
        lot.block(0,y-.06f,-.24f,w+.48f,.33f,d+.48f,office?trim:0x969591,Concrete);
        if(level>0||floors>8){
            lot.block(.09f*w,y+.27f,.44f*d,4.2f,2.43f,3.74f,0xa69e90,Concrete);
            if(level>1){
                if(style==Desert||style==Tropical)
                    drum(lot.at(-.27f*w,y+.27f,d*.25f),1.2f,1.2f,1.89f,0x75787b,Metal,9);
                else for(int k=0;k<3;k++)
                    lot.block(-.25f*w,y+.27f,1.4f+k*2,2.1f,.88f,1.58f,0x797e80,Metal);
                for(float a:{.13f,d-.31f})
                    lot.block(0,y+.27f,a,w,.59f,.18f,trim,Stone);
            }
        }
    }
    if(level<2)return;
    if(!tower){
        // Projecting cornices frame residential bays.
        lot.block(0,base+3.03f,-.33f,w+.34f,.18f,d+.66f,trim,Stone);
        if(pitched)lot.block(0,y-.21f,-.32f,w+.64f,.21f,d+.64f,trim,Stone);
        if(!office&&floors>1&&rng.unit()<(style==Atlantic?.43f:.83f)){
            int n=level==3?std::min(8,floors):std::min(4,floors);
            bool longDeck=style==Pacific||style==Coastal;
            float span=longDeck?w-.96f:std::min(6.9f,w-.74f);
            for(int k=1;k<n;++k){
                float height=base+k*3.2f;
                lot.block(0,height,-1.25f,span,.16f,1.34f,trim,Stone);
                lot.block(0,height+.16f,-1.23f,span,.76f,.11f,0x4e626c,Metal);
                if(level==3)for(float dir:{-1.f,1.f})
                    lot.block(dir*(span*.5f-.075f),height+.16f,-1.14f,.15f,.76f,1.16f,trim,Concrete);
            }
        }
    }
    if(level>=2){
        // Keep the street plan stable when dressing a shop.
        Dice shop{rng.state^0x43b7d4fu};
        if(!tower&&floors>1&&shop.unit()<.78f){
            Ink color=shop.color(cloth);
            for(float u=-w*.5f+.37f;u<w*.5f-3.f;u+=5.f){
                float span=std::min(4.66f,w*.5f-u-.13f);
                P a=lot.at(u,base+2.94f,-.07f),b=lot.at(u+span,base+2.94f,-.07f);
                P c=lot.at(u+span,base+2.56f,-1.54f),e=lot.at(u,base+2.56f,-1.54f);
                m.quad(a,b,c,e,color,Canopy);
                m.hang(e,c,color,Cardstock::Valance);
            }
        }
        for(float u:{-w*.5f+.22f,w*.5f-.22f})lot.block(u,base,-.14f,.37f,3.13f,.23f,trim,Stone);
        lot.block(0,lo,-.64f,3.1f,(base-lo)*.60f,.57f,0x94897c,Stone);
        lot.block(0,lo,-.34f,3.1f,base-lo,.28f,trim,Stone);
    }
}

} // namespace urban
} // namespace city
#include "civic_arch.hpp"
namespace city {
namespace urban {
inline void Builder::block(int i,int j){
    float x=90.f*i+45,z=90.f*j+90;
    float radial=std::hypot(x,z);
    int level=radial<72?3:radial<188?2:radial<325?1:0;
    if((i==0&&j==1)||(i==-2&&j==-2)){
        plaza(x,z,i,j,false,false);
        Civic{*this,m,{x,m.ground(x,z),z}}.terrace();
        return;
    }
    if(i==-1&&j==1){
        plaza(x,z,i,j,false,false);
        Civic{*this,m,{x,m.ground(x,z)+.64f,z}}.library();
        return;
    }
    if((i==-1&&j==-1)||(j==0&&(i==-1||i==0))){
        plaza(x,z,i,j,true,false);
        // Separate random stream keeps changes in the interior from
        // affecting footprints throughout the other districts.
        Builder local{m,Dice{rng()},style,density,coreX,coreZ};
        Civic precinct{local,m,{x,m.ground(x,z)+.54f,z}};
        precinct.build();
        return;
    }
    bool works=i==0&&j==-1;
    bool park=(i==-1&&j==-2)||(radial>110&&rng.unit()<.068f);
    plaza(x,z,i,j,park,works);
    if(park){garden(x,z,level);return;}
    float dx=x-coreX,dz=z-coreZ;
    float business=std::min(1.f,.21f*density+density*1.15f*std::exp(-(dx*dx+dz*dz)/45000.f));
    float lx=x-41+streetX(i),rx=x+41-streetX(i+1);
    float lz=z-41+streetZ(j),rz=z+41-streetZ(j+1);
    if(works){
        for(int k=0;k<3;k++)
            building({m,rx-.4f,lz+11.5f+k*22,-1,0},20,10,2,business,3+rng.choose(4),false);
        return;
    }
    bool high=density>.42f&&((i==0&&j==-3)||(i==-1&&j==-4)||(i==1&&j==-2));
    if(high||(level!=3&&business>.76f&&rng.unit()<.64f)){
        float w=rng.choose(2)?30:37.5f;
        int n=int(8+density*rng.between(14,33));
        if(high&&j<-2)beacon(x,z,n,j==-4);
        else building({m,x,z-14,0,1},w,27.5f,level,business,n,true);
        for(int k=-2;k<=2;++k){
            tree(x+k*12,z-24,7.5f,level>0);tree(x+k*12,z+25,7.8f,false);
        }
        return;
    }
    float depth=density>.7f?17.5f:15.f;
    for(int side=0;side<4;++side){
        int a=side==0?1:side==1?-1:0,b=side==2?1:side==3?-1:0;
        float low=a?lz:lx+depth+2.f,highEdge=a?rz:rx-depth-2.f;
        int n=std::max(1,int((highEdge-low)/rng.between(16.f,22.f)+.5f));
        float step=(highEdge-low)/n;
        for(int k=0;k<n;++k){
            float t=low+step*(k+.5f);
            float inset=rng.between(.21f,1.3f);
            float w=std::floor((step-rng.between(1.35f,3.8f))/2.5f)*2.5f;
            // Facades share a 2.5 m bay grid with the fragment shader.
            // Snap the nearest blocks so no shop window wraps a corner.
            if(level>=2){
                inset=1.f;
                float left=std::ceil((t-step*.5f+.33f)/2.5f)*2.5f;
                float right=std::floor((t+step*.5f-.33f)/2.5f)*2.5f;
                w=std::min(w,right-left);
                t=std::clamp(std::round((t-w*.5f)/2.5f)*2.5f,left,right-w)+w*.5f;
            }
            float d=a?depth:12.5f;
            Lot lot{m,a?(a>0?lx+inset:rx-inset):t,b?(b>0?lz+inset:rz-inset):t,a,b};
            if(level<3&&rng.unit()<.05f+.28f*(1.-density)){
                tree(lot.at(0,0,6).x,lot.at(0,0,6).z,rng.between(5,13),level>=2);
                continue;
            }
            int floors=1+int(density*rng.between(1,6)+business*business*rng.between(1,14));
            if(level==3)floors=std::min(floors,4+rng.choose(3));
            building(lot,w,d,level,business,floors,false);
        }
    }
    int count=level>0?6:3;
    for(int k=0;k<count;k++){
        float a=x+rng.between(-9,9),b=z+rng.between(-13,13);
        tree(a,b,rng.between(5.5f,12.f),level>=2);
    }
}

// Extend the four street edges into belts of increasingly coarse suburbs.
// Rotate and round the quadrilateral grid gradually outside the core. Adjacent
// cells share endpoints, including every slope break on the original border.
inline void Builder::outskirts(){
    static constexpr Ink plots[]={0x76804f,0x688154,0x979078,0x9c977f,0x918e88};
    static constexpr Ink walls[]={0xa89988,0x85736a,0xc2b7a3,0xbaa380,0x989392,0xa8937c};
    static constexpr Ink roofs[]={0x747372,0x54585f,0x844f38,0x947568};
    constexpr float radii[]={0,90,204,347,533,764,1052,1417,1865};
    constexpr float increments[]={-455,-405,-315,-225,-135,-45,45,135,225,315,405,455};
    constexpr float vertical[]={-410,-360,-270,-180,-90,0,90,180,270,360,410};
    float twist=rng.between(-.21f,.21f);
    auto belt=[&](float x,float z,int k){
        P p=floor(x,z,0);
        if(!k)return p;
        float r=std::hypot(x,z),t=radii[k];
        float theta=twist*t/1000.f;
        float a=std::cos(theta),b=std::sin(theta);
        float f=1.f+t/r;
        return P{(x*a-z*b)*f,p.y*std::max(0.f,1.f-t/250.f),(x*b+z*a)*f};
    };
    auto district=[&](P a,P b,P c,P d,int k){
        auto at=[&](float u,float v){
            return (a*(1-u)+b*u)*(1-v)+(d*(1-u)+c*u)*v;
        };
        float road=.092f/(1+.26f*k),ring=(k==2||k==5?16.f:9.f)/(radii[k+1]-radii[k]);
        // Subdivide paving and road together to avoid cracks on slopes.
        P ab=at(road,0),dc=at(road,1),ad=at(0,ring),bc=at(1,ring),join=at(road,ring);
        m.quad(a,ab,join,ad,0x515255,Asphalt);
        m.quad(ab,b,bc,join,0x545458,Asphalt);
        m.quad(ad,join,dc,d,0x535459,Asphalt);
        bool fields=rng.unit()<(.03f+.036f*k+.27f*(1-density));
        m.quad(join,bc,c,dc,fields?rng.color(plots):0x9f9a8e,fields?Grass:Concrete);
        if(fields){
            for(int j=0;j<5;++j){
                P spot=at(rng.between(.20f,.86f),rng.between(.21f,.9f));
                spot.y-=.34f;
                drum(spot,rng.between(4,12),0,rng.between(6,15),rng.choose(2)?0x4a693f:0x33553f,Leaf,5);
            }
            return;
        }
        int n=k==0?2:3;
        bool tall=k<4&&density>.48f&&rng.choose(6)==0;
        bool glass=tall&&rng.choose(2);
        Ink facade=glass?0x607d8c:rng.color(walls);
        for(int i=0;i<n;i++)for(int j=0;j<n;j++){
            if(rng.unit()>.78f+.18f*density)continue;
            float u=road+(1-road)*(i+.5f)/n,v=ring+(1-ring)*(j+.5f)/n;
            float w=(1-road)*rng.between(.25f,.424f)/n,l=(1-ring)*rng.between(.245f,.424f)/n;
            float y=at(u,v).y;
            int floors=1+int(density*rng.between(0,tall?24.f:std::max(2.f,10.f-k)));
            P lt=at(u-w,v-l),rt=at(u+w,v-l),lb=at(u-w,v+l),rb=at(u+w,v+l);
            lt.y=rt.y=lb.y=rb.y=y+3.2f*floors;
            P foot{0,3.2f*floors+1.3f,0};
            Material mat=glass?Glass:floors<3?Stucco:Facade;
            m.quad(lt,lb,rb,rt,rng.color(roofs),Roof);
            auto face=[&](P p,P q){m.quad(p,q,q-foot,p-foot,facade,mat);};
            face(lt,rt);face(rt,rb);face(rb,lb);face(lb,lt);
        }
    };
    for(float sign:{-1.f,1.f})for(int k=0;k<8;k++){
        for(int j=1;j<12;j++){
            float a=increments[j-1],b=increments[j],z=410*sign;
            district(belt(a,z,k),belt(b,z,k),belt(b,z,k+1),belt(a,z,k+1),k);
        }
        for(int j=1;j<11;j++){
            float a=vertical[j-1],b=vertical[j],x=455*sign;
            district(belt(x,a,k),belt(x,b,k),belt(x,b,k+1),belt(x,a,k+1),k);
        }
    }
}
} // namespace urban

inline void town(Mesh& m,double latitude,double longitude,int population,std::uint32_t seed){
    urban::Dice d{seed};
    m.vertices.reserve(280000);
    m.indices.reserve(420000);
    m.height=urban::Topography(d);
    float size=std::clamp((std::log10(float(std::max(1,population)))-3.25f)/3.55f,.0f,1.f);
    urban::Builder builder{m,d,urban::vernacular(latitude,longitude),size,d.between(-80,80),d.between(-226,-101)};
    builder.streets();
    for(int i=-5;i<5;++i)for(int j=-5;j<4;++j)if(i!=2)builder.block(i,j);
    builder.outskirts();
}
} // namespace city
