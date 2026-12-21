#pragma once
#include "city_mesh.hpp"

namespace city {
namespace roadside {
constexpr uint32_t cream=0xebe7d6, yellow=0xe2a640, iron=0x43494c, rubber=0x212429;

// Across and along the block, then height relative to pavement, all in metres.
struct Block {
    Mesh& m;
    bool east;
    float axis, mid, width;
    P at(float u,float v,float h=0)const{
        float x=east?mid+v:axis+u, z=east?axis+u:mid+v;
        return {x,m.ground(x,z)+h,z};
    }
    void stripe(float u,float v,float w,float d,uint32_t color=cream)const{
        const auto p=[&](float x,float z){return at(u+w*x,v+d*z,.025f);};
        m.quad(p(-.5f,-.5f),p(.5f,-.5f),p(.5f,.5f),p(-.5f,.5f),color,Paint);
    }
    void marks(float lo,float hi,bool near)const{
        const bool avenue=width>6;
        // End each line before the crossing. Split at block centre for grade changes.
        for(float side:{-1.f,1.f}){
            float end=45-(side<0?lo:hi);
            if(avenue){
                for(float t:{-.145f,.145f})stripe(t,side*(end-6)*.5f,.105f,end-6,yellow);
            }
            for(float t=3;t<end-7;t+=6.f){
                if(!avenue)stripe(0,side*t,.12f,2.6f);
                else for(float edge:{-2.75f,2.75f})stripe(edge,side*t,.13f,2.8f);
            }
            if(!near)continue;
            for(float edge:{-1.f,1.f})stripe(edge*(width-2.16f),side*(end-7)*.5f,.10f,end-7);
            for(float u=-width+.7f;u<width-.3f;u+=.92f)stripe(u,side*(end-2.4f),.44f,3.1f);
            float lane=side*(east?1.f:-1.f);
            stripe(lane*(width-2.1f)*.5f,side*(end-5),width-2.45f,.35f);
            if(avenue){
                float x=lane*1.39f,t=side*(end-10);
                stripe(x,t-side*1.3f,.25f,2.6f);
                m.tri(at(x-.69f,t,.025f),at(x+.69f,t,.025f),at(x,t+side*1.55f,.025f),cream,Paint);
            }
        }
    }
    void lamp(float side,float v,bool detail)const{
        auto p=[&](float u,float h){return at(side*(width+.65f+u),v,h+.14f);};
        m.beam(p(0,-.08f),p(0,7.3f),.155f,iron);
        m.beam(p(0,7.2f),p(-1.9f,7.9f),.11f,iron);
        m.beam(p(-1.8f,7.88f),p(-2.65f,7.88f),.28f,iron);
        if(detail){
            m.beam(p(0,4.72f),p(1.36f,4.72f),.064f,iron);
            m.hang(p(.14f,4.72f),p(1.30f,4.72f),v<0?0xc84131:0x117483,Cardstock::Banner);
            m.beam(p(0,0),p(0,.77f),.34f,0x33383c);
            m.beam(p(-1.9f,7.78f),p(-2.53f,7.78f),.16f,0xffefd3,Glow);
        }
    }
    void crossing(float side,float v)const{
        auto p=[&](float u,float h,float d=0.f){return at(side*(width+.72f+u),v+d,h+.14f);};
        m.beam(p(0,-.04f),p(0,3.25f),.11f,iron);
        if(width>6){
            auto signal=[&](float u,float top){
                m.beam(p(u,top-1.14f),p(u,top),.40f,0x303639);
                for(int j=0;j<3;++j){
                    float h=top-.23f-j*.34f;
                    bool on=east?j==0:j==2;
                    uint32_t c=on?(east?0xff3621:0x31ed9c):0x181718;
                    float d=v>0?-.213f:.213f;
                    for(int k=0;k<8;++k){
                        auto rim=[&](int t){
                            float angle=.78539816f*t;
                            return p(u+.127f*std::cos(angle),h+.127f*std::sin(angle),d);
                        };
                        m.tri(p(u,h,d),rim(k),rim(k+1),c,on?Glow:Solid);
                    }
                }
            };
            signal(0,3.36f);
            if(std::abs(axis)<50 && std::abs(mid)<105){
                m.beam(p(0,3.3f),p(0,6.8f),.14f,iron);
                m.beam(p(0,6.7f),p(-6.9f,6.7f),.16f,iron);
                m.beam(p(0,5.37f),p(-2.9f,6.7f),.077f,iron);
                for(float x:{-4.1f,-6.8f})signal(x,6.65f);
            }
        }else{
            float d=v>0?-1.f:1.f;
            m.tri(p(-.48f,2.85f,.065f*d),p(.48f,2.85f,.065f*d),p(0,2.02f,.065f*d),0xb62626,Paint);
            m.tri(p(-.32f,2.76f,.08f*d),p(.32f,2.76f,.08f*d),p(0,2.21f,.08f*d),cream,Paint);
        }
    }
    void drain(float side)const{
        // Cast-iron inlet against the kerb, then an access cover in the driving lane.
        float x=side*(width-.27f),t=side*27.f;
        auto slot=[&](float u,float v,float w,float d,float h,uint32_t color){
            m.quad(at(u-w,v-d,h),at(u+w,v-d,h),at(u+w,v+d,h),at(u-w,v+d,h),color,Solid);
        };
        slot(x,t,.22f,.43f,.014f,0x242126);
        for(int j=-4;j<=4;++j)slot(x,t+.09f*j,.21f,.023f,.022f,0x655b52);
        x=side*1.52f;t=side*6.9f;
        auto rim=[&](int k,float r){
            float a=.39269908f*k;
            return at(x+r*std::cos(a),t+r*std::sin(a),.015f);
        };
        for(int i=0;i<16;++i){
            m.tri(at(x,t,.015f),rim(i,.35f),rim(i+1,.35f),0x37363a);
            m.quad(rim(i,.35f),rim(i+1,.35f),rim(i+1,.41f),rim(i,.41f),0x676364,Metal);
        }
        for(int j=-2;j<=2;++j)slot(x+j*.087f,t,.018f,.24f,.021f,0x535153);
    }
    void shelter(float side)const{
        // Cantilevered steel roof, slatted seat and route diagram.
        auto p=[&](float u,float h,float d){return at(side*(width+u),side*7.f+d,h+.14f);};
        for(float z:{-2.f,2.f}){
            m.beam(p(1.76f,0,z),p(1.76f,2.56f,z),.13f,iron);
            m.beam(p(1.76f,1.96f,z),p(.58f,2.58f,z),.08f,iron);
            m.beam(p(1.22f,0,z*.56f),p(1.22f,.46f,z*.56f),.10f,iron);
            m.beam(p(.99f,.42f,z*.56f),p(1.62f,.42f,z*.56f),.09f,iron);
        }
        for(float u:{1.06f,1.22f,1.38f,1.54f})
            m.beam(p(u,.52f,-1.54f),p(u,.52f,1.54f),.13f,0x976849,Wood);
        for(float h:{.84f,.99f})
            m.beam(p(1.73f,h,-2.f),p(1.73f,h,2.f),.12f,0x936646,Wood);
        m.prism(p(.28f,2.55f,-2.34f),p(1.98f,2.55f,-2.34f),p(1.98f,2.55f,2.34f),
                p(.28f,2.55f,2.34f),{0,.13f,0},0x254d5d,Metal);
        m.beam(p(.53f,2.52f,-1.9f),p(.53f,2.52f,1.9f),.08f,0xffeccf,Glow);
        float z=side*2.f;
        m.prism(p(.42f,.27f,z),p(1.78f,.27f,z),p(1.78f,2.48f,z),
                p(.42f,2.48f,z),east?P{.07f,0,0}:P{0,0,.07f},0x285168,Metal);
        for(float offset:{-.014f,.084f}){
            float d=z+offset;
            m.quad(p(.49f,.44f,d),p(1.7f,.44f,d),p(1.7f,2.16f,d),p(.49f,2.16f,d),0xdddcd6,Paint);
            float sign=offset>0?1.f:-1.f;
            m.beam(p(.85f,.63f,d),p(.85f,1.92f,d),.039f,0xdd593a);
            m.beam(p(.57f,.91f,d+.01f*sign),p(1.53f,1.72f,d+.01f*sign),.037f,0x196ca5);
            for(int j=0;j<6;++j)
                m.beam(p(.82f,.64f+j*.25f,d+.02f*sign),p(.88f,.64f+j*.25f,d+.02f*sign),.067f,iron);
        }
    }
    void parked(float side,float v,uint32_t color,bool detail,bool moving=false)const{
        // Local positive longitudinal coordinate points towards the hood.
        const float dir=east?side:-side;
        auto a=[&](float x,float h,float z){return at(side*(width-1.14f)+x,v+dir*z,h);};
        constexpr uint32_t window=0x304159;
        // A dark paper contact cutout follows the axle group and grade.
        m.quad(a(-1.02f,.016f,-2.12f),a(1.02f,.016f,-2.12f),
               a(1.02f,.016f,2.09f),a(-1.02f,.016f,2.09f),0x292236,Shade);
        auto band=[&](float h,float w,float back,float front,
                      float H,float W,float rear,float nose,uint32_t c){
            Material card=c==window?Windshield:Coachwork;
            for(float s:{-1.f,1.f})
                m.quad(a(s*w,h,back),a(s*w,h,front),a(s*W,H,nose),a(s*W,H,rear),c,card);
            m.quad(a(-w,h,front),a(w,h,front),a(W,H,nose),a(-W,H,nose),c,card);
            m.quad(a(-w,h,back),a(w,h,back),a(W,H,rear),a(-W,H,rear),c,card);
        };
        bool van=(color&1)!=0;
        float top=van?1.87f:1.44f, rear=van?-1.84f:-1.11f;
        band(.23f,.85f,-2.1f,2.15f,.87f,.91f,-2.2f,2.05f,color);
        band(.87f,.91f,-2.2f,2.05f,.95f,.86f,-1.98f,1.49f,color);
        band(.95f,.86f,-1.98f,1.49f,top,.72f,rear,.64f,window);
        m.quad(a(-.72f,top,rear),a(.72f,top,rear),a(.72f,top,.64f),a(-.72f,top,.64f),color,Coachwork);
        m.quad(a(-.85f,.23f,-2.1f),a(.85f,.23f,-2.1f),a(.85f,.23f,2.15f),a(-.85f,.23f,2.15f),rubber);
        if(detail){
            m.quad(a(-.42f,.44f,2.145f),a(.42f,.44f,2.145f),a(.42f,.72f,2.1f),a(-.42f,.72f,2.1f),rubber);
            for(float end:{2.155f,-2.2f})
                m.quad(a(-.22f,.46f,end),a(.22f,.46f,end),a(.22f,.58f,end),a(-.22f,.58f,end),cream,Paint);
        }
        for(float s:{-1.f,1.f}){
            if(detail){
                if(moving)
                    m.hang(a(.7f*s,.31f,-1.83f),a(.91f*s,.31f,-1.83f),rubber,Cardstock::Flap,dir>0);
                m.beam(a(.86f*s,.92f,-.32f),a(.72f*s,top,-.32f),.08f,iron);
                m.beam(a(.86f*s,.93f,1.47f),a(.72f*s,top,.64f),.065f,color);
                m.beam(a(.86f*s,.93f,-1.96f),a(.72f*s,top,rear),.073f,color);
                m.beam(a(.84f*s,1.01f,1.02f),a(1.03f*s,1.06f,1.05f),.10f,color);
                for(float h:{-.97f,.30f})m.beam(a(.91f*s,.77f,h),a(.91f*s,.77f,h+.18f),.043f,iron);
            }
            for(float z:{-1.42f,1.38f}){
                // Recessed rubber wheel, visible outboard rim and tyre tread.
                auto rim=[&](float x,float t){return a(s*x,.34f+.34f*std::cos(t),z+.34f*std::sin(t));};
                for(int k=0;k<8;++k){
                    float t=.78539816f*k,T=t+.78539816f;
                    m.tri(a(.94f*s,.34f,z),rim(.94f,t),rim(.94f,T),rubber);
                    if(detail && k>=2 && k<=5)
                        m.quad(rim(.94f,t),rim(.94f,T),rim(.71f,T),rim(.71f,t),rubber);
                }
                if(detail){
                    auto hub=[&](int k){
                        float t=.78539816f*k;
                        return a(s*.952f,.34f+.181f*std::cos(t),z+.181f*std::sin(t));
                    };
                    for(int k=1;k<7;++k)m.tri(hub(0),hub(k),hub(k+1),0xabafb2,Metal);
                }
            }
            auto light=[&](float z,uint32_t c){
                m.quad(a(s*.42f,.56f,z),a(s*.82f,.56f,z),a(s*.82f,.77f,z),a(s*.42f,.77f,z),c,Metal);
            };
            light(2.14f,0xf6f1df);
            light(-2.21f,0xaf2323);
        }
    }
};

inline void site(Mesh& m){
    // Half-built concrete frame, open formwork and edge guards on a level datum.
    float base=m.ground(46,-11)+.3f;
    for(int j=0;j<4;++j){
        float h=base+3.4f*j;
        m.box({32,h,-25},{61,h+.24f,4},0xb8afa0,Concrete);
        for(int i=0;i<5;++i)for(int k=0;k<5;++k){
            float x=33+6.7f*i,z=-24+6.7f*k;
            float bottom=j==0?m.ground(x,z)-.7f:h;
            m.box({x,bottom,z},{x+.49f,h+3.44f,z+.49f},0xaca59c,Concrete);
        }
        for(float offset:{.75f,1.28f}){
            m.beam({32.8f,h+offset,-24},{32.8f,h+offset,3},.095f,yellow);
            m.beam({33,h+offset,3.3f},{60,h+offset,3.3f},.095f,yellow);
        }
    }
    m.box({47,base-2,-16},{52,base+15,-8},0xaaa496,Concrete);
    // Tower crane, braced lattice, counterweight and suspended load.
    const float floor=m.ground(24,-17)+.15f;
    constexpr uint32_t orange=0xe99820;
    auto c=[&](float x,float y,float z){return P{24+x,floor+y,-17+z};};
    auto strut=[&](P a,P b){m.beam(a,b,.115f,orange);};
    m.box(c(-2,-.5f,-2),c(2,.95f,2),0x978f86,Concrete);
    for(float s:{-1.f,1.f}){
        for(float t:{-1.f,1.f})m.beam(c(s,0,t),c(s,29,t),.22f,orange);
        for(int i=0;i<14;++i){
            float a=i%2?1.f:-1.f;
            strut(c(s,2*i,a),c(s,2*i+2,-a));
            strut(c(a,2*i,s),c(-a,2*i+2,s));
        }
        m.beam(c(-10,29,s),c(35,29,s),.24f,orange);
        for(int i=-10;i<35;i+=3){
            strut(c(i,29,s),c(i+1.5f,31,0));
            strut(c(i+3,29,s),c(i+1.5f,31,0));
        }
        strut(c(0,29,s),c(0,36,0));
        strut(c(0,36,0),c(s>0?30:-9,29,s));
    }
    m.beam(c(-10,31,0),c(35,31,0),.22f,orange);
    m.box(c(-10,26.7f,-1.2f),c(-7,28.95f,1.2f),0x8c8a80,Concrete);
    m.box(c(-1,26,1),c(1,28.1f,2.3f),0x4a6071,Metal);
    m.box(c(-1,28.1f,1),c(1,28.5f,2.3f),orange,Metal);
    for(float x:{21.f,22.f})m.beam(c(x,29,0),c(21.5f,20,0),.055f,iron);
    for(float x:{18.f,25.f})m.beam(c(21.5f,20,0),c(x,18,0),.055f,iron);
    m.box(c(17,17.6f,-.28f),c(26,18,.28f),iron,Metal);

    // Excavator on tracks with articulated arm, cylinder and bucket.
    auto e=[&](float x,float y,float z){return P{20+x,m.ground(20+x,5+z)+.14f+y,5+z};};
    for(float x:{-1.f,1.f})
        m.beam(e(x,.32f,-2.1f),e(x,.32f,2.1f),.74f,rubber);
    m.box(e(-1.35f,.68f,-2),e(1.35f,1.65f,1.36f),orange,Metal);
    m.box(e(-1.25f,1.65f,-.85f),e(.05f,2.97f,1.1f),0x314957,Metal);
    m.box(e(-1.3f,2.97f,-.94f),e(.14f,3.14f,1.17f),orange,Metal);
    m.beam(e(.56f,1.55f,.4f),e(.56f,4.1f,2.8f),.56f,orange);
    m.beam(e(.56f,4.1f,2.8f),e(.56f,3.65f,4.3f),.49f,orange);
    m.beam(e(.56f,3.65f,4.3f),e(.56f,.67f,5.3f),.41f,orange);
    m.beam(e(.55f,1.f,1.24f),e(.55f,3.9f,3),.17f,iron);
    m.beam(e(.55f,4.1f,2.8f),e(.55f,2.f,4.8f),.13f,iron);
    m.beam(e(.55f,.54f,4.63f),e(.55f,.79f,5.46f),1.1f,iron);
    for(float x:{-1.22f,.03f}){
        for(float z:{-.84f,.16f,1.08f})
            m.beam(e(x,1.64f,z),e(x,2.98f,z),.092f,rubber);
        for(float z:{-1.66f,-1.04f,-.42f,.2f,.82f,1.44f})
            m.beam(e(x-.18f,.37f,z),e(x+.18f,.37f,z),.36f,iron);
    }
    for(int i=0;i<10;++i)
        m.beam(e(-.9f+i*.17f,.98f,-2.07f),e(-.9f+i*.17f,1.4f,-2.07f),.098f,iron);
    for(int i=0;i<4;++i){
        float z=18+i*.66f;
        m.beam(e(-3,.32f,z),e(5,.32f,z),.55f,0x8d8474,Concrete);
        if(i<3)m.beam(e(-3,.89f,z+.32f),e(5,.89f,z+.32f),.55f,0xa59a85,Concrete);
    }
    // Material spoil heaps behind the excavator and the cleared vehicle access.
    for(int i=0;i<3;++i){
        float x=15+6*i,r=2.4f+.25f*i;
        P top{x+.37f,m.ground(x,16)+r*.79f,16};
        auto toe=[&](int j){
            float a=.52359878f*j;
            P p{x+r*std::cos(a),0,16+r*std::sin(a)};
            p.y=m.ground(p.x,p.z)+.09f;
            return p;
        };
        for(int j=0;j<12;++j)m.tri(top,toe(j),toe(j+1),0xa98762,Soil);
    }
    for(int i=-3;i<=3;++i){
        if(i==1)continue;
        float z=i*8.f;
        P a{12,m.ground(12,z-4)+.14f,z-4},b{12,m.ground(12,z+4)+.14f,z+4};
        m.beam(a,a+P{0,1.44f,0},.1f,iron);
        for(float h:{.46f,1.06f})
            m.beam(a+P{0,h,0},b+P{0,h,0},.18f,h>.5f?orange:cream);
    }
    for(float z:{4.f,28.f}){
        P a{12,m.ground(12,z)+.14f,z};
        m.beam(a,a+P{0,1.44f,0},.1f,iron);
    }
    for(float z:{.5f,2.f,3.5f,12.5f,14.f,15.5f}){
        P base{6.84f,m.ground(6.84f,z),z};
        m.box(base+P{-.23f,0,-.23f},base+P{.23f,.056f,.23f},rubber);
        auto strip=[&](float y0,float y1,uint32_t tint){
            auto ring=[&](float y,int i){
                float r=.18f*(1.f-y/.91f),a=.78539816f*i;
                return base+P{r*std::cos(a),y,r*std::sin(a)};
            };
            for(int i=0;i<8;++i)m.quad(ring(y0,i),ring(y0,i+1),ring(y1,i+1),ring(y1,i),tint,Paint);
        };
        strip(.055f,.37f,0xe06520);
        strip(.37f,.55f,cream);
        strip(.55f,.75f,0xe06520);
    }
}
} // namespace roadside

inline void streets(Mesh& m,uint32_t seed){
    using namespace roadside;
    auto random=[&](){seed=seed*1664525u+1013904223u;return seed>>8;};
    auto half=[](bool east,int index){return (index+(east?1:0))%3==0?7.5f:5.f;};
    constexpr uint32_t fleet[]={0xb7bbbe,0x2c3135,0x824136,0xdfded8,0xedefef,0x344c67,
                                0x404959,0xa0a2a6,0x273c50,0xa23428,0xdfcaa0,0x5b6e67};
    site(m);
    for(bool east:{false,true}){
        for(int i=-5;i<=(east?4:5);++i){
            for(int j=east?-4:-5;j<=(east?4:5);++j){
                float axis=90.f*i+(east?45.f:0.f),mid=90.f*j+(east?45.f:0.f);
                float dist=std::hypot(axis,mid);
                if(dist>360)continue;
                float width=half(east,i);
                Block q{m,east,axis,mid,width};
                float lo=half(!east,east?j:j-1),hi=half(!east,east?j+1:j);
                q.marks(lo,hi,dist<165);
                if(dist>=175)continue;
                bool close=dist<100;
                for(float s:{-1.f,1.f}){
                    q.lamp(s,-18.f,close);
                    q.lamp(s,18.f,close);
                    float ends=s*(east?1.f:-1.f);
                    q.crossing(s,ends*(45-(ends<0?lo:hi)-5));
                    bool stop=width>6 && close && (axis!=0 || s<0);
                    if(stop)q.shelter(s);
                    if(close){
                        q.drain(s);
                        for(float v:{-27.f,-24.f,24.f,27.f}){
                            P foot=q.at(s*(width+.5f),v,.14f);
                            m.beam(foot,foot+P{0,.78f,0},.15f,iron);
                            m.beam(foot+P{0,.64f,0},foot+P{0,.72f,0},.156f,cream);
                        }
                        // Hydrant and capped transverse outlets.
                        auto h=[&](float u,float y){return q.at(s*(width+.68f+u),-12,.14f+y);};
                        m.beam(h(0,0),h(0,.82f),.21f,0xb1432e);
                        m.beam(h(0,.8f),h(0,.92f),.3f,0xb1432e);
                        m.beam(h(-.24f,.56f),h(.24f,.56f),.13f,iron);
                    }
                    for(int k=-3;k<=3;++k){
                        if((random()%100)>(close?55U:22U) && !(axis==0 && k==-2))continue;
                        if(stop && std::abs(k-s)<1.5f)continue;
                        if(axis==0 && mid==0 && s>0 && k>=0 && k<=2)continue; // site gate
                        float v=k*6.65f+.01f*float(random()%65);
                        q.parked(s,v,fleet[random()%12],dist<55);
                    }
                }
            }
        }
    }
}
} // namespace city
