#pragma once
#include "street.hpp"
#include "rail.hpp"
#include <numbers>
#include <string_view>

namespace city {
namespace transit {
constexpr float pi=std::numbers::pi_v<float>;
constexpr uint32_t ivory=0xf2f1e8, graphite=0x364149, gold=0xe8af3e, navy=0x153951;
constexpr float lane=1.52f;

// Cabin cruiser, local positive z towards bow. Beam 3.5 m. Keel extends
// below water so the water plane cuts the hull even at maximum heave.
inline void launch(Mesh& m,float x,float level,float z,float dir,uint32_t tint){
    auto p=[&](float u,float h,float s){return P{x+u,level+h,z+dir*s};};
    float station[]={-6,-2,2,4.25f,6.5f},beam[]={1.38f,1.78f,1.7f,1.18f,.08f};
    for(float side:{-1.f,1.f}){
        for(int j=0;j<4;j++){
            auto rim=[&](int i,float s,float h){
                return p(s*beam[i]*(h<0?.61f:1.f),h,station[i]);};
            m.quad(rim(j,side,-.72f),rim(j+1,side,-.72f),rim(j+1,side,.73f),rim(j,side,.73f),tint,Paint);
            m.quad(rim(j,side,.73f),rim(j+1,side,.73f),rim(j+1,0,.73f),rim(j,0,.73f),ivory,Wood);
            m.beam(rim(j,side,.73f),rim(j+1,side,.73f),.11f,ivory);
            if(j>=2){
                m.beam(rim(j,side,.73f),rim(j,side,1.22f),.052f,ivory);
                m.beam(rim(j,side,1.22f),rim(j+1,side,1.22f),.066f,ivory);
            }
        }
        // A restrained wake just above water, tapered towards the stern.
        for(float d:{0.f,1.f}){
            float s=side*(3.6f+d);
            m.tri(p(1.56f*side,.09f,2),p(s,.087f,-8),p(s+.19f*side,.087f,-7),0x92b3b3,Paint);
        }
        m.beam(p(1.07f*side,2.56f,.5f),p(1.36f*side,2.56f,.5f),.15f,side*dir>0?0xff291b:0x50e9ad,Glow);
        for(float t:{-2.61f,-1.1f,.6f,1.97f})
            m.beam(p(1.16f*side,1.24f,t),p(1.16f*side,2.38f,t),.095f,ivory);
    }
    auto deck=[&](float w,float y,float h,float a,float b,uint32_t color){
        m.box(p(-w,y,a),p(w,h,b),color,Metal);
    };
    deck(1.37f,.73f,1.42f,-3.4f,2.7f,ivory);
    deck(1.15f,1.42f,2.26f,-2.63f,2.f,navy);
    deck(1.38f,2.26f,2.43f,-3.15f,2.2f,ivory);
    deck(.82f,.74f,1.22f,-5.69f,-5.22f,0x915136);
    m.quad(p(-1.38f,.73f,-6),p(1.38f,.73f,-6),p(.84f,-.72f,-6),p(-.84f,-.72f,-6),tint,Paint);
    m.beam(p(0,2.43f,0),p(0,2.92f,0),.12f,ivory);
    m.beam(p(-.43f,2.94f,0),p(.43f,2.94f,0),.2f,ivory);
}

// Builder::streets already owns the asphalt over the canal. The deck follows
// the identical piecewise-planar terrain and carries sidewalks and tied arches.
inline void canal(Mesh& m,uint32_t seed){
    auto at=[&](float x,float z,float h=0.f){return P{x,m.ground(x,z)+h,z};};
    auto half=[](int i){return (i+1)%3==0?7.5f:5.f;};
    float level=1.e6f;
    for(float x:{204.f,225.f,246.f})for(int j=-9;j<=9;j++)
        level=std::min(level,m.ground(x,45.f*j)-4.13f);
    m.quad({204,level,-405},{246,level,-405},{246,level,405},{204,level,405},0x347682,Water);
    for(int j=-5;j<=4;j++){
        float z=90.f*j+45,w=half(j);
        for(float x:{204.f,246.f}){
            m.quad(at(x,z-w,-.49f),at(x,z+w,-.49f),{x,level-.3f,z+w},{x,level-.3f,z-w},0x797873,Concrete);
            for(float t:{-1.f,1.f}){
                float a=z+t*(w+.67f);
                m.box({x-1.2f,level-.21f,a-.92f},{x+1.2f,m.ground(x,a)-.49f,a+.92f},0xa29a8b,Stone);
            }
        }
        for(float side:{-1.f,1.f}){
            float q=z+side*(w+1.58f);
            float a=z+side*w;
            if((side>0&&j<4)||(side<0&&j>-5)){
                for(float x:{185.f,246.f}){
                    float r=x<200?204.f:262.5f;
                    m.quad(at(x,a),at(r,a),at(r,a,.14f),at(x,a,.14f),0xa8a398,Concrete);
                }
            }
            for(float x:{204.f,225.f}){
                float r=x+21.f;
                m.quad(at(x,z-w,-.49f),at(r,z-w,-.49f),at(r,z+w,-.49f),at(x,z+w,-.49f),0x746e67,Concrete);
                m.prism(at(x,a,.14f),at(r,a,.14f),at(r,q,.14f),at(x,q,.14f),{0,-.65f,0},0xb9b2a8,Tile);
            }
            uint32_t color=j%3==0?0xad4230:0x39687b;
            auto arch=[&](int i){
                float t=float(i-8)/8;
                return at(225+21*t,q,1.33f+7.5f*(1-t*t));
            };
            for(int i=0;i<=16;i++){
                P p=arch(i),base=at(p.x,q);
                if(i)m.beam(arch(i-1),p,.41f,color);
                m.beam(base,p,(i==0||i==16)?.45f:.083f,color);
            }
            for(float h:{.62f,1.17f})for(float x:{204.f,225.f})
                m.beam(at(x,q,h),at(x+21,q,h),.11f,graphite);
            for(float x:{204.f,246.f}){
                m.beam(at(x,q,.005f),at(x,q,4.1f),.14f,graphite);
                m.beam(at(x,q,4.1f),at(x,q,4.69f),.36f,0xffe3b7,Glow);
            }
            auto end=[&](float x,float a){return P{x,level-.3f,a};};
            if(j==-5||j==4){
                m.quad(end(225, z),end(225+21*side,z),at(225+21*side,z,-.48f),at(225,z,-.48f),0x756963,Stone);
            }
        }
    }
    for(float side:{-1.f,1.f})for(int j=-4;j<=4;j++){
        float mid=j*90.f,edge=225+side*21,street=side<0?185.f:262.5f;
        float a=mid-45+half(j-1),b=mid+45-half(j);
        for(int i=0;i<2;i++){
            float l=i==0?a:mid,r=i==0?mid:b;
            auto quad=[&](float x,float X,Material mat,uint32_t c){
                m.quad(at(x,l,.14f),at(X,l,.14f),at(X,r,.14f),at(x,r,.14f),c,mat);
            };
            quad(edge,edge+5*side,Tile,0xb9ad99);
            quad(edge+5*side,street-4*side,Grass,0x748849);
            quad(street-4*side,street,Tile,0xb4aea0);
            m.quad(at(street,l),at(street,r),at(street,r,.14f),at(street,l,.14f),0x999481,Concrete);
            m.quad(at(edge,l,.14f),at(edge,r,.14f),P{edge,level-.3f,r},P{edge,level-.3f,l},0x82776b,Stone);
            m.beam(at(edge,l,.15f),at(edge,r,.15f),.32f,0xcbbca3,Stone);
            for(float h:{.63f,1.19f})
                m.beam(at(edge,l,h),at(edge,r,h),.078f,graphite);
            for(int k=0;k<12;k++){
                float z=l+(r-l)*k/12.f;
                m.beam(at(edge,z,.21f),at(edge,z,1.22f),.094f,graphite);
            }
        }
        for(float v:{-26.f,-10.f,10.f,26.f}){
            float z=mid+v,x=edge+side*3.9f;
            m.beam(at(x,z),at(x,z,4.4f),.11f,graphite);
            m.beam(at(x,z,4.4f),at(x,z,4.91f),.32f,0xffe3b7,Glow);
            P base=at(x+side*4,z-.8f),top=base+P{0,6.1f,0};
            m.beam(base,top,.34f,0x745035,Wood);
            auto crown=[&](float k,float r,float h){return top+P{r*std::cos(k*pi/4),h,r*std::sin(k*pi/4)};};
            // Three overlapping, accordion-folded crowns along the canal.
            float rise=std::sin(1.831f*x+z)*.74f;
            for(int tier=0;tier<3;tier++){
                float span=2.91f-.47f*tier;
                float h=-1.18f+tier*1.49f+rise;
                uint32_t ink=tier==2?0xa5ba53:tier?0x598845:0x1f6656;
                for(int k=0;k<12;k++){
                    auto edgePoint=[&](int j){
                        return crown(j*8.f/12.f,span*(j%2?.79f:1.f),h+(j%2?.34f:0.f));
                    };
                    m.tri(edgePoint(k),edgePoint(k+1),top+P{0,h+2.44f,0},ink,Leaf);
                    if(!tier)m.tri(edgePoint(k+1),edgePoint(k),top+P{0,h-.64f,0},0x21453a,Leaf);
                }
            }
        }
        // Timber landing with steel uprights and a moored launch.
        if((j+int(side))%3==0){
            float x=edge-side*2.8f;
            m.box({edge,level+.21f,mid-11},{x,level+.54f,mid+11},0x986d49,Wood);
            for(int k=-2;k<=2;++k)m.beam({x,level-.3f,mid+5*k},{x,level+1.24f,mid+5*k},.27f,graphite);
            launch(m,x-side*2.23f,level,mid,side,0x8b4739);
        }
    }
    constexpr uint32_t paint[]={0x184266,0x963e2c,0x3a7778,0xeddabe};
    for(unsigned i=0;i<8;i++){
        auto start=m.vertices.size();
        float side=(i%2)?1.f:-1.f;
        launch(m,225+side*6,level,0,-side,paint[(i+seed)%4]);
        m.motion(start,49+i);
    }
}
} // namespace transit

inline void transport(Mesh& m,uint32_t seed){
    transit::canal(m,seed);
    constexpr uint32_t paint[]={0x98433b,0x3d6582,0xd2d1cd,0xe6a72a,0x395e53,0xb0b8ba,
                                0xf3ebe8,0x973428,0x353d47,0xa6afb7,0xf0ede9,0x7b878e};
    // Reuse parked vehicle geometry. A virtual curb places the centres in
    // the inner lanes. Road gradient is tracked per group in moveTraffic.
    roadside::Block lane{m,false,0,0,transit::lane+1.14f};
    for(unsigned i=0;i<48;i++){
        seed=seed*1664525u+1013904223u;
        auto start=m.vertices.size();
        lane.parked(i%2?1.f:-1.f,0,paint[(seed>>16)%12],true,true);
        for(size_t k=start;k<m.vertices.size();k++){
            auto& style=m.vertices[k].style;
            if((style&0xffffff)==0xf6f1df || (style&0xffffff)==0xaf2323)
                style=(style&0xffffff)|(Glow<<24);
        }
        m.motion(start,i+1);
    }
}

namespace transit {
// Local airport frame is transverse x and longitudinal z. The centreline
// is x=0, increasing z along the selected true runway heading.
inline P oriented(P p,float degrees){
    float a=degrees*pi/180;
    float c=std::cos(a),s=std::sin(a);
    return {c*p.x+s*p.z,p.y,s*p.x-c*p.z};
}
inline void airliner(Mesh& m,float x,float s,bool flying,uint32_t paint){
    auto start=m.vertices.size();
    auto at=[&](float u,float y,float z){
        return flying?P{x+u,y,s+z}:P{x+z,y,s-u};
    };
    auto strip=[&](P a,P b,float d,uint32_t color,Material mat=Metal){
        m.beam(a,b,d,color,mat);
    };
    // Loft the fuselage from elliptical sections, tapering to the tail cone.
    constexpr float station[]={-19.2f,-17,-12.1f,-9,9,13,15.8f,17.4f,18.3f,18.6f};
    constexpr float radius[]={.14f,.79f,1.74f,1.93f,1.93f,1.78f,1.51f,.93f,.51f,.06f};
    constexpr float axis[]={5.24f,4.84f,4.12f,4,4,3.96f,3.87f,3.6f,3.48f,3.47f};
    auto circle=[&](int i,int k){
        float a=k*pi/12;
        return at(radius[i]*std::sin(a),axis[i]+radius[i]*std::cos(a),station[i]);
    };
    for(int i=0;i<9;i++)for(int k=0;k<24;k++){
        int a=std::min(k,23-k);
        uint32_t rgb=i<2?paint:a>=8?0xb5bfca:ivory;
        if(i==6 && a==3)rgb=0x183146;
        if(a==6&&i<6)rgb=paint;
        m.quad(circle(i,k),circle(i,k+1),circle(i+1,k+1),circle(i+1,k),rgb,Paint);
    }
    for(int k=0;k<24;k++){
        m.tri(circle(9,k),circle(9,k+1),at(0,3.47f,18.63f),ivory,Paint);
        m.tri(circle(0,k),circle(0,k+1),at(0,5.24f,-19.25f),graphite);
    }
    // Vertical fin, swept mainplanes with slats, winglets and tailplanes.
    m.prism(at(-.12f,5,-18.3f),at(-.12f,11.8f,-19),at(-.12f,11.8f,-16.65f),
            at(-.12f,5,-10),{flying?.24f:0.f,0,flying?0.f:-.24f},paint,Paint);
    for(float side:{-1.f,1.f}){
        auto p=[&](float u,float h,float z){return at(side*u,h,z);};
        for(int k=-15;k<=15;k++){
            if(k==1||k==2)continue;
            float z=.571f*k;
            m.quad(p(1.942f,4.08f,z-.17f),p(1.942f,4.08f,z+.17f),
                   p(1.869f,4.57f,z+.17f),p(1.869f,4.57f,z-.17f),0x233545,Metal);
        }
        for(float z:{-10.6f,10.7f}){
            strip(p(1.89f,3.55f,z),p(1.89f,4.45f,z),.63f,0xb6bec7,Paint);
            strip(p(2.18f,4.04f,z),p(2.18f,4.23f,z),.19f,navy);
        }
        m.prism(p(1.39f,2.92f,-4.36f),p(1.39f,2.92f,3.1f),p(17.52f,4.21f,-4.87f),
                p(17.52f,4.21f,-6.34f),{0,-.27f,0},0xd2d9de,Metal);
        strip(p(1.39f,2.83f,3.1f),p(17.52f,4.12f,-4.87f),.23f,0x96a1aa);
        strip(p(1.39f,2.98f,-3.1f),p(17.52f,4.27f,-6.03f),.074f,graphite);
        m.quad(p(17.52f,4.21f,-6.34f),p(17.52f,4.21f,-4.87f),p(17.95f,6.28f,-5.81f),
               p(17.95f,6.28f,-6.59f),paint,Paint);
        strip(p(17.55f,4.12f,-5.3f),p(17.55f,4.12f,-4.87f),.27f,side<0?0xff2c1a:0x13f59e,Glow);
        strip(p(2.46f,2.8f,2.68f),p(3.f,2.86f,2.38f),.29f,0xffefdb,Glow);
        m.prism(p(.41f,4.93f,-17.3f),p(.41f,4.93f,-13.17f),p(6.6f,5.8f,-16.9f),
                p(6.6f,5.8f,-18.63f),{0,-.15f,0},0xcdd3da,Metal);
        // Turbofan, inlet ring, fan disc, pylon and exhaust cone.
        strip(p(5.7f,2.2f,1.87f),p(5.7f,3.17f,.3f),.65f,0xb4b8b9);
        auto rim=[&](float z,float r,int k){
            float a=k*pi/10;
            return p(5.7f+r*std::cos(a),1.84f+r*std::sin(a),z);
        };
        for(int k=0;k<20;k++){
            auto ring=[&](float a,float b,float r,float R,uint32_t c){
                m.quad(rim(a,r,k),rim(a,r,k+1),rim(b,R,k+1),rim(b,R,k),c,Metal);
            };
            ring(.05f,3.23f,.91f,1.18f,paint);
            ring(3.23f,3.44f,1.18f,1.15f,0xc2c6cb);
            ring(3.44f,3.44f,1.15f,1.025f,ivory);
            ring(3.44f,3.11f,1.025f,.98f,0x445159);
            ring(.05f,-.73f,.91f,.56f,graphite);
            m.tri(rim(3.11f,.98f,k),rim(3.11f,.98f,k+1),p(5.7f,1.84f,3.36f),k%2?0x2a3036:0x121b24);
            m.tri(rim(-.73f,.56f,k),rim(-.73f,.56f,k+1),p(5.7f,1.84f,-1.2f),0x202529);
        }
        m.tri(p(.15f,7.48f,-17.69f),p(.15f,8.13f,-14.4f),p(.15f,10.84f,-16.63f),ivory,Paint);
    }
    if(flying)m.motion(start,1);
    for(float u:{-2.66f,0.f,2.66f}){
        start=m.vertices.size();
        float z=u==0?12.93f:-1.86f,r=u==0?.36f:.54f;
        strip(at(u,r,z),at(u+std::clamp(-u,-.41f,.41f),2.72f,z),.23f,0xacada5);
        strip(at(u,r,z),at(u,2.38f,z+1.08f),.14f,0xcbc5b0);
        for(float side:{-1.f,1.f}){
            auto hub=[&](float d,float scale,int k){
                return at(u+side*d,r+scale*r*std::cos(k*pi/6),z+scale*r*std::sin(k*pi/6));
            };
            for(int k=0;k<12;k++){
                m.quad(hub(.03f,1,k),hub(.03f,1,k+1),hub(.34f,1,k+1),hub(.34f,1,k),0x1c2022);
                m.quad(hub(.34f,1,k),hub(.34f,1,k+1),hub(.34f,.47f,k+1),hub(.34f,.47f,k),0x25272a);
                m.tri(hub(.34f,.47f,k),hub(.34f,.47f,k+1),at(u+side*.35f,r,z),0xb4b4ae,Metal);
            }
        }
        if(flying)m.motion(start,u==0?2:u<0?3:4);
    }
}

inline void aerodrome(Mesh& m,float width){
    float h=width*.5f+64;
    m.box({width*.5f,-.24f,-37},{h+27,-.027f,37},0x9c9587,Concrete);
    for(float z:{-17.f,17.f}){
        m.box({h,0,z-14},{h+25,8,z+14},0xc5bdb0,Concrete);
        m.box({h-.14f,0,z-11},{h+.35f,6.8f,z+11},0x596a6d,Metal);
        for(int k=-4;k<=4;k++)m.beam({h-.22f,0,z+k*2.55f},{h-.22f,6.74f,z+k*2.55f},.13f,ivory);
        for(float side:{-1.f,1.f}){
            float a=z+side*15;
            m.quad({h-1,8,a},{h+26,8,a},{h+26,11,z},{h-1,11,z},0x737880,Metal);
        }
        m.tri({h,8,z-15},{h,8,z+15},{h,11,z},ivory,Paint);
    }
    m.beam({h-5,0,1},{h-5,11,1},.18f,graphite);
    for(int k=0;k<6;k++)
        m.beam({h-5,11-.14f*k,1+.6f*k},{h-5,10.86f-.14f*k,1.6f+.6f*k},.91f-.09f*k,k%2?ivory:0xe85c27,Paint);

    // Fixed-gear high-wing light aircraft for smaller or unpaved strips.
    auto start=m.vertices.size();
    m.box({-.66f,.69f,-1.38f},{.66f,1.49f,2.63f},ivory,Paint);
    m.box({-.65f,1.49f,-1.3f},{.65f,2.23f,1.4f},navy,Metal);
    m.box({-5.73f,2.23f,-.92f},{5.73f,2.42f,.83f},ivory,Paint);
    m.box({-2.1f,1.58f,-5.26f},{2.1f,1.71f,-4.08f},ivory,Paint);
    m.tri({0,1.4f,-5.08f},{0,3.17f,-5.75f},{0,1.59f,-3.43f},0x185386,Paint);
    m.beam({0,1.19f,-1},{0,1.49f,-5.18f},.53f,ivory,Paint);
    for(float side:{-1.f,1.f}){
        m.beam({.63f*side,.78f,.31f},{3.9f*side,2.27f,.3f},.085f,0xababab);
        m.beam({.67f*side,1.23f,-1.32f},{.67f*side,1.23f,2.6f},.11f,0x155483,Paint);
        m.beam({5.78f*side,2.28f,-.92f},{5.78f*side,2.28f,.83f},.21f,side<0?0xff2619:0x14ed76,Glow);
        m.beam({side*.52f,.8f,-.42f},{side*1.39f,.21f,-.42f},.095f,graphite);
        m.beam({side*1.27f,.21f,-.42f},{side*1.5f,.21f,-.42f},.42f,0x20232a);
    }
    m.beam({0,1.1f,2.62f},{0,1.1f,2.91f},.32f,graphite);
    m.beam({.83f,1.55f,2.84f},{-.83f,.65f,2.84f},.1f,graphite);
    m.beam({0,.18f,2.05f},{0,.72f,2.05f},.13f,graphite);
    m.beam({-.11f,.19f,2.05f},{.11f,.19f,2.05f},.38f,0x232329);
    m.motion(start,1);
}

inline Material pavement(std::string_view surface){
    auto has=[&](std::string_view token){return surface.find(token)!=surface.npos;};
    if(has("ASP")||has("BIT")||has("TAR")||surface.empty())return Asphalt;
    if(has("CON")||has("ICE")||has("SNOW"))return Concrete;
    if(has("GRASS")||has("GRAS")||has("TURF")||has("GRS")||has("SOD"))return Grass;
    return Soil;
}
inline int identifier(std::string_view text){
    int n=0;
    for(char c:text){
        if(c<'0'||c>'9'||n>=36)break;
        n=n*10+(c-'0');
    }
    return n<=36?n:0;
}
inline void runway(Mesh& m,float length,float width,float heading,bool major,
                   std::string_view designator,std::string_view surface,bool lit){

    float e=.5f*length,w=.5f*width,sideway=std::max(115.f,w+63.f);
    auto patch=[&](float x,float z,float a,float b,float h,uint32_t c,Material mat){
        // Keep the runway and markings on the same curved surface after
        // the tangent-plane projection in city.vert.
        int nx=1+int(a/120),nz=1+int(b/120);
        for(int i=0;i<nx;i++)for(int j=0;j<nz;j++){
            float l=x-a+2*a*i/nx,r=x-a+2*a*(i+1)/nx;
            float p=z-b+2*b*j/nz,q=z-b+2*b*(j+1)/nz;
            m.quad({l,h,p},{r,h,p},{r,h,q},{l,h,q},c,mat);
        }
    };
    patch(0,0,2700,e+2100,-.16f,0x7b8549,Grass);
    Material mat=pavement(surface);
    bool frozen=surface.find("ICE")!=surface.npos||surface.find("SNOW")!=surface.npos;
    uint32_t tint=frozen?0xd0d7dc:mat==Grass?0x87945b:mat==Soil?0xaa9071:mat==Concrete?0x908d86:0x4e4e50;
    if(major)patch(0,0,w+6,e+.5f,-.049f,0x767571,Concrete);
    patch(0,0,w,e,0,tint,mat);
    if(!major){
        for(float side:{-1.f,1.f})for(int j=0;j<=int(e/40);j++){
            float x=side*(w+.4f);
            for(float dir:{-1.f,1.f}){
                float z=j*dir*40;
                if(j==0&&dir<0)continue;
                m.box({x-.14f,-.21f,z-.21f},{x+.14f,.33f,z+.21f},ivory,lit?Glow:Paint);
                if(x>0&&(mat==Asphalt||mat==Concrete))patch(0,z,.16f,std::min(e*.21f,7.f),.02f,ivory,Paint);
            }
        }
        return;
    }
    patch(sideway,0,11,e,-.061f,0x646469,Asphalt);
    patch(sideway,0,.17f,e,.011f,gold,Paint);
    patch(193,0,92,148,-.031f,0x9b9993,Concrete);
    float scale=std::min({1.f,w/19,e/498});
    for(int i=0;i<=int(e-5);i+=30)for(float s:{-1.f,1.f}){
        if(i>0||s>0){
            if(i<e-101*scale)patch(0,s*i,.4f,8*scale,.021f,ivory,Paint);
            if(lit)m.box({-.22f,0,s*i-.24f},{.22f,.094f,s*i+.24f},ivory,Glow);
        }
        for(float a:{-1.f,1.f}){
            if(!lit||(i==0&&s<0))continue;
            m.box({a*w-.23f,0,s*i-.26f},{a*w+.23f,.28f,s*i+.26f},i>e-300?0xffc96a:ivory,Glow);
            m.box({sideway+a*11-.17f,-.08f,s*i-.19f},{sideway+a*11+.17f,.2f,s*i+.19f},0x3490fb,Glow);
        }
    }
    for(float s:{-1.f,1.f}){
        patch(s*(w-.91f),0,.49f,e,.025f,ivory,Paint);
        float end=s*(e-20);
        patch((sideway+w)*.5f,end,(sideway-w)*.5f,12,-.075f,0x616263,Asphalt);
        patch((sideway+w)*.5f,end,(sideway-w)*.5f,.21f,.024f,gold,Paint);
        if(lit)for(int i=-6;i<=6;i++){
            m.box({i*w/6-.23f,0,s*e-.28f},{i*w/6+.23f,.25f,s*e+.28f},s>0?0xfe4930:0x60ffa4,Glow);
        }
        for(float a:{-1.f,1.f}){
            for(int j=0;j<6;j++)patch(a*(1.72f+j*2.76f)*scale,s*(e-29*scale),.86f*scale,
                                      19*scale,.019f,ivory,Paint);
            patch(a*10.4f*scale,s*(e-302*scale),3.26f*scale,22*scale,.019f,ivory,Paint);
            for(int k=0;k<3;k++)patch(a*(7.6f+k*2.9f)*scale,s*(e-149*scale),.86f*scale,13*scale,.019f,ivory,Paint);
        }
        // Seven segment runway number, reciprocal at opposite threshold.
        constexpr int mask[]={63,6,91,79,102,109,125,7,127,111};
        int number=(int(std::round(heading/10.f))+(s>0?18:0)+359)%36+1;
        size_t slash=designator.find('/');
        int id=identifier(s>0&&slash!=designator.npos?designator.substr(slash+1):designator);
        if(id>0)number=id;
        for(int i=0;i<2;++i){
            int bits=mask[i?number%10:number/10];
            float x=(i? -4.f:4.f)*s;
            for(int j=0;j<7;j++){
                if(!(bits&(1<<j)))continue;
                bool bar=j==0||j==3||j==6;
                float u=bar?0:j<=2?-2.46f:2.46f;
                float v=j==0?10.f:j==3?-10.f:j==6?0.f:(j==1||j==5)?5.f:-5.f;
                patch((x+s*u)*scale,s*(e-(73+v)*scale),(bar?2.99f:.63f)*scale,
                      (bar?.87f:4.36f)*scale,.022f,ivory,Paint);
            }
        }
        if(lit)for(int k=1;k<=19;k++){
            float z=s*(e+k*28);
            int extent=k%5==0?6:1;
            m.beam({-extent*1.5f,.39f,z},{extent*1.5f,.39f,z},.17f,graphite);
            m.beam({0,-.16f,z},{0,.42f,z},.18f,graphite);
            for(int a=-extent;a<=extent;a++)m.box({a*1.5f-.23f,.45f,z-.27f},{a*1.5f+.23f,.9f,z+.27f},ivory,Glow);
        }
    }
}

// A low belt of generic fields, service buildings and groves leaves the
// extended centreline clear of obstacles. Seed fixes the surroundings.
inline void surroundings(Mesh& m,float length,uint32_t seed){
    auto random=[&](){seed=1664525u*seed+1013904223u;return float(seed>>8)/16777216.f;};
    float depth=.5f*length+1200;
    for(float side:{-1.f,1.f}){
        float origin=side>0?384.f:285.f;
        for(int j=0;j<21;j++){
            float a=depth*(2*j/21.f-1),b=a+depth*2/21.f;
            m.quad({side*(origin-12),-.056f,a},{side*origin,-.056f,a},
                   {side*origin,-.056f,b},{side*(origin-12),-.056f,b},0x696868,Asphalt);
        }
        for(int k=0;k<3;k++)for(int j=0;j<21;j++){
            float l=side*(origin+k*312),r=l+side*312;
            float a=depth*(2*j/21.f-1),b=a+depth*(2/21.f)-9;
            uint32_t tint=random()<.3f?0x908452:random()<.6f?0x678345:0x909c5f;
            m.quad({l,-.085f,a},{r,-.085f,a},{r,-.085f,b},{l,-.085f,b},tint,Grass);
            if(random()<.27f){
                m.box({l+side*25,-.21f,a+12},{l+side*76,6+9*random(),a+64},0xb2b4b3,Facade);
                m.box({l+side*104,-.21f,a+15},{l+side*139,7+6*random(),a+55},0x989fa1,Concrete);
            }
            float h=8+random()*16;
            for(int i=0;i<12;i++){
                float x=l+side*(i*17+14),z=b-7+8*random();
                P crown{x,h*(.68f+.35f*random()),z};
                for(int q=0;q<5;q++){
                    auto foot=[&](int n){return P{x+11*std::cos(n*2*pi/5),-.32f,z+11*std::sin(n*2*pi/5)};};
                    m.tri(foot(q),foot(q+1),crown,i%3?0x476636:0x335435,Leaf);
                }
            }
        }
    }
}

inline void terminal(Mesh& m,uint32_t seed){
    constexpr uint32_t liveries[]={0xbc3932,0x195489,0x207473,0x3a4467,0xe69131};
    // Two-storey concourse, exposed cantilever roof trusses, passenger
    // bridges and terminal apron. Aircraft bays are separated by 61 metres.
    m.box({256,-.22f,-137},{306,15.8f,137},0x447087,Glass);
    m.box({236,-.18f,-117},{257,9.8f,117},0x58809a,Glass);
    m.box({234,9.8f,-119},{257,10.5f,119},0x9fabb3,Metal);
    m.box({247,15.82f,-140},{309,16.5f,140},0x949faa,Metal);
    for(int i=-11;i<=11;i++){
        float z=i*12.f;
        m.beam({255,0,z},{255,16,z},.77f,ivory);
        m.beam({247,16,z},{267,21,z},.62f,ivory);
        m.beam({267,21,z},{309,16,z},.62f,ivory);
        m.beam({247,16,z},{255,10,z},.54f,ivory);
        if(i>-11)m.quad({247,16,z-12},{267,21,z-12},{267,21,z},{247,16,z},0xb9c3c8,Metal);
        if(i>-11)m.quad({267,21,z-12},{309,16,z-12},{309,16,z},{267,21,z},0x798c9b,Metal);
    }
    for(int i=0;i<4;i++){
        float z=-91.5f+i*61.f;
        airliner(m,185,z,false,liveries[(i+seed)%5]);
        m.box({206,3.25f,z-9},{237,5.89f,z-5.5f},0xb4bdc0,Metal);
        m.box({206,4.13f,z-9.12f},{236,5.25f,z-5.38f},0x34485b,Metal);
        m.box({194,3.1f,z-8.5f},{208,5.86f,z-5.94f},ivory,Paint);
        m.box({193.6f,3.25f,z-8.6f},{197.3f,5.66f,z-1.72f},0x839393,Metal);
        m.beam({207,0,z-7},{207,3.25f,z-7},1.32f,graphite);
        m.beam({195,0,z-7},{195,3.25f,z-7},.83f,graphite);
        m.quad({114,.022f,z-.18f},{204,.022f,z-.18f},{204,.022f,z+.18f},{114,.022f,z+.18f},gold,Paint);
        m.beam({226,0,z+24},{226,22,z+24},.49f,graphite);
        m.beam({226,22,z+20},{226,22,z+28},.58f,graphite);
        for(int j=-2;j<=2;j++){
            float a=z+24+j*1.8f;
            m.box({225.3f,21.6f,a-.52f},{226,22.4f,a+.52f},0xfff0bd,Glow);
        }
        // Apron baggage carts and tow tractor.
        for(int j=0;j<4;j++){
            float a=z+12+j*3.9f;
            m.box({207,.58f,a-1.39f},{209,2.15f,a+1.39f},j==3?gold:0xc3bfba,Paint);
            for(float offset:{-.83f,.83f})m.beam({206.9f,.37f,a+offset},{209.1f,.37f,a+offset},.73f,0x232626);
            if(j<3)m.beam({208,.72f,a+1},{208,.72f,a+3},.08f,graphite);
        }
    }
    // Tapered control tower with dark wraparound observation glazing.
    auto section=[&](float h,float r,float H,float R,uint32_t rgb,Material mat){
        auto ring=[&](int k,float y,float radius){
            return P{244+radius*std::cos(k*pi/8),y,178+radius*std::sin(k*pi/8)};
        };
        for(int i=0;i<16;i++){
            m.quad(ring(i,h,r),ring(i+1,h,r),ring(i+1,H,R),ring(i,H,R),rgb,mat);
            if(mat==Metal)m.beam(ring(i,h,r),ring(i,H,R),.22f,graphite);
            m.tri({244,H,178},ring(i,H,R),ring(i+1,H,R),0x989ca2,Concrete);
        }
    };
    section(-.2f,7,44,4,0xa9b0b4,Concrete);
    section(44,4,50,12,ivory,Paint);
    section(50,12,54,13,0x284551,Metal);
    section(54,13.5f,55.2f,13.5f,0xdadad1,Paint);
    m.beam({244,55,178},{244,65,178},.48f,graphite);
    m.beam({240,62,178},{248,62,178},.91f,ivory);
    m.beam({244,65,178},{244,65.8f,178},.79f,0xfe2612,Glow);
}
} // namespace transit

inline void airport(Mesh& m,double heading,double length,double width,uint32_t seed,
                    std::string_view designator={},std::string_view surface={},bool lit=true){
    size_t start=m.vertices.size();
    m.runwayHeading=float(std::fmod(std::fmod(heading,360.)+360.,360.));
    m.runwayLength=float(length);
    auto mat=transit::pavement(surface);
    bool major=length>=1200&&width>=21&&(mat==Asphalt||mat==Concrete);
    transit::runway(m,m.runwayLength,float(width),m.runwayHeading,major,designator,surface,lit);
    transit::surroundings(m,m.runwayLength,seed);
    if(major){
        transit::terminal(m,seed);
        transit::airliner(m,0,0,true,0x134872);
    }else transit::aerodrome(m,float(width));
    for(size_t i=start;i<m.vertices.size();++i){
        auto& p=m.vertices[i].pos;
        p=transit::oriented(p,m.runwayHeading);
    }
}

inline void moveTraffic(const Mesh& m,double t,float traffic,float shifts[64][4]){
    for(int k=0;k<64;k++)std::fill_n(shifts[k],4,0.f);
    auto move=[&](int group,P p){
        shifts[group][0]=p.x; shifts[group][1]=p.y; shifts[group][2]=p.z;
    };
    if(m.runwayLength>0){
        // Uniform acceleration on the ground up to rotation
        // speed, then a smooth flare into a 12% climb. Time is in seconds.
        double roll=.443*m.runwayLength;
        // Gear is appended last on airliners. The propeller model has
        // fixed gear and therefore only a single moving group.
        bool jet=!m.vertices.empty()&&m.vertices.back().group==4;
        double speed=jet?std::clamp(std::sqrt(roll*3.65),45.,74.):std::clamp(std::sqrt(roll*2.4),17.,34.);
        double start=jet?12.:4.;
        double accel=(speed*speed-start*start)/(2*roll);
        double groundTime=(speed-start)/accel;
        double initial=std::min(100.,.18*m.runwayLength);
        double pre=2*initial/(speed+std::sqrt(speed*speed-2*accel*initial));
        double period=groundTime+(.5*m.runwayLength+1800)/speed;
        double q=t+groundTime-pre;
        double age=q-period*std::floor(q/period)-groundTime;
        double s=speed*age+.5*(age<0?accel:1.22)*age*age;
        double lift=std::max(0.,s);
        float y=float(.12*(lift+95*std::expm1(-lift/95)));
        auto p=transit::oriented({0,y,float(s)},m.runwayHeading);
        move(1,p);
        if(!jet)return;
        // The retracted undercarriage is concealed inside the fuselage.
        float retract=std::clamp(float((age-1.8)/2.7),0.f,1.f);
        retract=retract*retract*(3-2*retract);
        move(2,p+P{0,2.42f*retract,0});
        for(int k:{3,4})
            move(k,p+transit::oriented(P{k==3?1.84f:-1.84f,2.84f,0}*retract,m.runwayHeading));
        return;
    }
    if(m.key<1 || m.key>=100000)return;
    move(57,{0,0,rail::position(t)});
    move(58,{0,0,-rail::position(t+19)});
    auto occupancy=std::clamp(traffic,0.f,1.f);
    for(int i=0;i<48;i++){
        // Modular permutation distributes sparse traffic evenly along both
        // lanes. Neighbours share a speed so they cannot overtake or overlap.
        int j=i/2;
        float side=i%2?1.f:-1.f;
        float x=side*transit::lane;
        double d=-side*(side<0?11.8:10.6)*t;
        double phase=33*j+5*std::sin(1.73*i)+(side<0?-11.:2.);
        float z=float(std::remainder(d+phase,792.));
        bool active=(float((11*j+(i%2))%24)+.5f)<24*occupancy;
        float y=active?m.ground(x,z)-m.ground(x,0):-5000.f;
        move(i+1,{0,y,z});
    }
    for(int i=0;i<8;i++){
        int side=i%2?1:-1;
        double distance=side*(side>0?3.64:3.21)*t;
        float z=float(std::remainder(193.*(i/2)+(side<0?-15.:9.)-distance,772.));
        float heave=.033f*float(std::sin(t*1.51+i));
        move(i+49,{0,heave,z});
    }
}
} // namespace city
