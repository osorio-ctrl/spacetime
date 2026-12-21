#pragma once
#include "mesh.hpp"
#include <numbers>

namespace atelier::anatomy {

// Radii and signed centre in a horizontal slice of the bind pose. The same
// data is used by the clothing so that cloth and skin bend together.
struct Section { double x,z,rx,rz; Weight w; };
struct Slice { double y,x,z,rx,rz,maleX,maleRx,maleRz; };
inline double smooth(double lo,double hi,double t){
    t=std::clamp((t-lo)/(hi-lo),0.,1.);
    return t*t*(3.-2.*t);
}
template<size_t N> inline Section profile(const Slice (&s)[N],bool male,int side,double y,Weight w){
    y=std::clamp(y,s[N-1].y,s[0].y);
    size_t i=0;
    while(i+2<N && y<s[i+1].y)++i;
    auto sample=[&](double Slice::*field){
        const auto slope=[&](size_t j){return (s[j+1].*field-s[j].*field)/(s[j+1].y-s[j].y);};
        const auto tangent=[&](size_t j){
            if(j==0)return slope(0);
            if(j==N-1)return slope(N-2);
            const double a=slope(j-1),b=slope(j);
            return a*b<=0. ? 0. : 2*a*b/(a+b);
        };
        const double dy=s[i+1].y-s[i].y,t=(y-s[i].y)/dy,k=1.-t;
        return s[i].*field*k*k*(1.+2.*t)+s[i+1].*field*t*t*(1.+2.*k)
              +dy*t*k*(k*tangent(i)-t*tangent(i+1));
    };
    return {side*sample(male?&Slice::maleX:&Slice::x),sample(&Slice::z),
            sample(male?&Slice::maleRx:&Slice::rx),sample(male?&Slice::maleRz:&Slice::rz),w};
}
inline Section arm(bool male,int side,double y){
    static constexpr Slice sections[]={
        // y       x      z       rx      rz       male x,rx,rz
        {1.410,.165, .000,.0310,.0320,.186,.0360,.0370},
        {1.400,.165, .000,.0400,.0410,.186,.0450,.0460},
        {1.358,.165, .000,.0510,.0510,.186,.0600,.0600},
        {1.320,.177, .001,.0500,.0500,.193,.0570,.0565},
        {1.260,.193, .001,.0420,.0435,.205,.0470,.0500},
        {1.207,.207, .004,.0380,.0435,.215,.0450,.0520},
        {1.153,.221, .004,.0340,.0375,.226,.0380,.0440},
        {1.116,.231, .002,.0300,.0305,.233,.0340,.0350},
        {1.083,.240, .000,.0305,.0295,.240,.0345,.0335},
        {1.058,.246, .000,.0320,.0320,.246,.0370,.0370},
        {1.015,.254, .005,.0335,.0350,.254,.0380,.0400},
        { .973,.261, .010,.0300,.0320,.261,.0345,.0355},
        { .926,.268, .015,.0245,.0270,.268,.0280,.0310},
        { .881,.276, .020,.0205,.0250,.276,.0230,.0280},
        { .854,.280, .023,.0200,.0255,.280,.0220,.0285},
        { .842,.282, .024,.0190,.0250,.282,.0215,.0280},
        { .830,.284, .025,.0185,.0255,.284,.0210,.0280}
    };
    const int armBone=side<0?ArmL:ArmR,fore=side<0?ForeL:ForeR;
    Weight w;
    if(y>1.270)w={side<0?ClavL:ClavR,armBone,smooth(1.416,1.298,y)};
    else if(y>.945)w={armBone,fore,smooth(1.143,1.023,y)};
    else w={fore,side<0?HandL:HandR,smooth(.877,.807,y)};
    return profile(sections,male,side,y,w);
}
inline Section leg(bool male,int side,double y){
    static constexpr Slice sections[]={
        {.920,.088,-.004,.078,.088,.088,.080,.089},
        {.880,.089, .000,.081,.092,.089,.081,.093},
        {.815,.090, .001,.081,.089,.090,.082,.091},
        {.744,.091, .003,.077,.081,.091,.078,.084},
        {.665,.093, .007,.068,.073,.093,.071,.077},
        {.596,.096, .010,.057,.063,.096,.061,.068},
        {.531,.098, .013,.046,.051,.098,.051,.055},
        {.493,.100, .014,.044,.046,.100,.048,.049},
        {.478,.100, .013,.044,.045,.100,.048,.049},
        {.454,.100, .008,.042,.043,.100,.046,.047},
        {.410,.101,-.002,.044,.047,.101,.048,.052},
        {.341,.102,-.012,.052,.056,.102,.056,.060},
        {.287,.103,-.012,.048,.052,.103,.052,.056},
        {.206,.104,-.008,.034,.039,.104,.038,.043},
        {.136,.105,-.004,.025,.031,.105,.028,.034},
        {.102,.106,-.001,.027,.032,.106,.030,.035},
        {.088,.106, .000,.028,.033,.106,.031,.035},
        {.055,.106, .015,.030,.048,.106,.033,.052}
    };
    const int thigh=side<0?ThighL:ThighR,shin=side<0?ShinL:ShinR;
    Weight w;
    if(y>.707)w={Pelvis,thigh,smooth(.944,.807,y)};
    else if(y>.213)w={thigh,shin,smooth(.545,.411,y)};
    else w={shin,side<0?FootL:FootR,smooth(.142,.043,y)};
    return profile(sections,male,side,y,w);
}
inline bool shortSleeves(int outfit){
    switch(outfit){
    case 3:case 4:case 7:case 13:case 14:case 15:case 17:case 20:return true;
    default:return false;
    }
}

template<size_t N> using Loop=std::array<uint32_t,N>;
template<size_t N> inline void join(Mesh& m,const Loop<N>& a,const Loop<N>& b,int side,bool thumbOpening=false) {
    for(size_t j=0;j<N;++j) {
        if(thumbOpening && j>=17 && j<23)continue;
        const size_t k=(j+1)%N;
        if(side>0)m.quad(a[j],a[k],b[k],b[j]);
        else m.quad(a[j],b[j],b[k],a[k]);
    }
}

inline void neck(Mesh& m,bool male) {
    struct Course {double y,z,rx,rz;};
    constexpr Course neckRings[]={
        {1.510,-.012,.042,.043},{1.480,-.012,.042,.043},{1.458,-.012,.041,.042},
        {1.432,-.011,.042,.042},{1.403,-.009,.045,.044},{1.385,-.008,.050,.048},
        {1.369,-.007,.056,.051},{1.360,-.007,.059,.053}
    };
    Loop<32> last{},row{};
    for(const auto& p:neckRings) {
        const Weight w=p.y>=1.440?Weight(Neck,Head,smooth(1.446,1.508,p.y)):
                                  Weight(Chest,Neck,smooth(1.353,1.436,p.y));
        for(size_t j=0;j<row.size();++j){
            const double u=double(j)/row.size(),a=2*std::numbers::pi*u;
            const double x=std::cos(a)*(p.rx+(male?.004:0.));
            const double z=std::sin(a)*(p.rz+(male?.003:0.))+p.z;
            row[j]=m.add({x,p.y,z},.5+x/.18,(p.y-1.36)/.18,skin,Skin,w);
        }
        if(&p!=neckRings)join(m,last,row,1);
        last=row;
    }
}

// Dorsum (+d) faces slightly forward. The thumb lies on the +t side.
// Both hands use the same local basis, reflected along world X.
struct Palm {
    int side;
    bool male;
    double scale() const {return male?1.09:1.;}
    Weight weight(double y) const {
        return {side<0?ForeL:ForeR,side<0?HandL:HandR,smooth(.877,.807,y)};
    }
    double turn(double y) const {return .56*smooth(.842,.766,y);}
    Vec3 point(double y,double d,double t) const {
        const double a=turn(y),c=std::cos(a),s=std::sin(a);
        const double reach=.842-y;
        return {side*(.282+.144*reach+scale()*(d*c-t*s)),y,
                .024+.096*reach+scale()*(d*s+t*c)};
    }
};

inline void fingertip(Mesh& m,const Palm& p,int digit,Loop<16> root) {
    // Little, ring, middle, index, thumb. Radius and splay are in metres.
    constexpr double end[]={.692,.673,.664,.674,.728};
    constexpr double radius[]={.0071,.0081,.0087,.00825,.0105};
    const bool thumb=digit==4;
    const double top=thumb?.792:.755;
    const double L=top-end[digit];
    const double rad=radius[digit];
    auto centre=[&](double q){
        // Rest pose with slight flexion toward the palm at each knuckle.
        const double reach=.038*q*(2.-q);
        const double d=thumb?-.006-.6*reach:-.0005-.002*q-.006*q*q*q;
        const double t=thumb?.034+.8*reach:(digit-1.5)*(.020+.004*q);
        return Vec3{d,top-q*L,t};
    };
    auto taper=[](double q){
        constexpr double u[]={0.,.14,.31,.46,.51,.63,.73,.79,.90,.94,.978,1.};
        constexpr double r[]={1.08,1.05,.94,.96,.99,.88,.93,.89,.84,.75,.53,.23};
        for(int i=1;i<12;++i)if(q<=u[i])return r[i-1]+(r[i]-r[i-1])*(q-u[i-1])/(u[i]-u[i-1]);
        return r[11];
    };
    auto surface=[&](double q,double angle,double lift=0.){
        const auto c=centre(q);
        const double r=rad*taper(q)*(thumb?1.28-.28*q:1.)+lift;
        const double h=r*std::cos(angle),v=r*std::sin(angle);
        if(!thumb)return p.point(c.y,c.x+h,c.z+v);
        // Opposed thumb. Its ring plane follows the curve of its axis from
        // the side of the palm down to the distal joint.
        const double theta=std::atan2(L,.076*(1.-q)),b=v*std::sin(theta);
        return p.point(c.y+v*std::cos(theta),c.x+.8*h-.6*b,c.z+.6*h+.8*b);
    };
    for(double q:{.045,.14,.31,.46,.51,.63,.73,.79,.90,.94,.978,1.}) {
        if(thumb && q<.1) continue;
        const auto c=centre(q);
        Loop<16> row{};
        for(int j=0;j<16;++j){
            const double a=(j+(thumb?1:-2))*std::numbers::pi/8.;
            row[j]=m.add(surface(q,a),0,0,skin,Skin,p.weight(c.y));
        }
        join(m,root,row,p.side);
        root=row;
    }
    const auto tip=centre(1.);
    uint32_t cap=m.add(p.point(tip.y-.00045,tip.x,tip.z),0,0,skin,Skin,p.weight(tip.y));
    for(int j=0;j<16;++j){
        int k=(j+1)%16;
        if(p.side>0)m.tri(root[j],root[k],cap);
        else m.tri(root[k],root[j],cap);
    }
    // Curved nail plate conforms to the last phalanx. Round the free edge.
    std::array<uint32_t,7> prior{};
    for(double q:{.808,.820,.855,.90,.935,.947}) {
        const auto c=centre(q);
        std::array<uint32_t,7> row{};
        const double arc=q<.81?.32:q>.94?.40:.655;
        for(int j=0;j<7;++j){
            const double a=(thumb?.45:0.)+arc*(j-3)/3.;
            row[j]=m.add(surface(q,a,.00032),0,0,q>.94?0xfff5ed:0xf6cfc7,Nail,p.weight(c.y));
            if(q>.808 && j){
                if(p.side>0)m.quad(prior[j-1],prior[j],row[j],row[j-1]);
                else m.quad(prior[j-1],row[j-1],row[j],prior[j]);
            }
        }
        prior=row;
    }
}

// Locally fair the branching rows of the palm. Only quad neighbours count,
// avoiding diagonal bias. Leave the nail beds and wrist joint untouched.
inline void fairWebs(Mesh& m,const Palm& p,size_t start,size_t firstQuad) {
    struct Sum {Vec3 point{}; int count=0;};
    std::vector<Sum> sums(m.vertices.size()-start);
    for(int pass=0;pass<5;++pass){
        std::fill(sums.begin(),sums.end(),Sum{});
        for(size_t i=firstQuad;i<m.quads.size();++i){
            const auto& corners=m.quads[i];
            for(int j=0;j<4;++j){
                auto& s=sums[corners[j]-start];
                s.point+=m.vertices[corners[(j+1)%4]].p+m.vertices[corners[(j+3)%4]].p;
                s.count+=2;
            }
        }
        for(size_t i=start;i<m.vertices.size();++i){
            const auto& s=sums[i-start];
            auto& v=m.vertices[i];
            if(!s.count || v.mat!=Skin) continue;
            const double influence=smooth(.743,.755,v.p.y)*smooth(.828,.806,v.p.y);
            v.p+=(s.point/s.count-v.p)*(.48*influence);
            v.w=p.weight(v.p.y);
        }
    }
}

inline void limb(Mesh& m,bool male,int side,int outfit){
    const auto startArm=m.vertices.size();
    Palm hand{side,male};
    Loop<40> last{},row{};
    // Start inside the cuff. No hidden upper-body skin under the garments.
    bool first=true;
    for(double y:{1.210,1.188,1.165,1.140,1.117,1.101,1.090,1.083,1.074,1.060,
                  1.040,1.015,.990,.962,.935,.905,.891,.871,.856,.842}){
        if(!shortSleeves(outfit) && y>.905)continue;
        auto s=arm(male,side,y);
        for(int j=0;j<40;++j){
            const double a=(j-8)*std::numbers::pi/20.;
            row[j]=m.add({s.x+side*s.rx*std::cos(a),y,s.z+s.rz*std::sin(a)},
                         0,0,skin,Skin,s.w);
        }
        if(!first)join(m,last,row,side);
        first=false;
        last=row;
    }
    const size_t startPalm=m.vertices.size()-40,firstQuad=m.quads.size();
    struct Band {double y,d,t;};
    constexpr Band bands[]={{.832,.0186,.0258},{.820,.0189,.0298},{.807,.020,.036},
                            {.792,.0195,.039},{.777,.017,.040},{.766,.014,.040},
                            {.759,.011,.040},{.755,.0095,.040}};
    Loop<16> thumb{};
    int k=0;
    for(const auto& b:bands){
        const double square=smooth(.805,.755,b.y);
        for(int j=0;j<40;++j){
            if(k==3 && j>17 && j<23)continue;
            const double a=(j-8)*std::numbers::pi/20.;
            const double line=std::clamp(j<=18?(j-8)/8.:(28-j)/8.,-1.,1.);
            const double depth=j<16?1.:j<20?(18-j)/2.:j<36?-1.:(j-38)/2.;
            const double d=b.d*((1.-square)*std::cos(a)+square*depth*(1.-.24*line*line));
            const double t=b.t*((1.-square)*std::sin(a)+square*line);
            row[j]=m.add(hand.point(b.y,d,t),0,0,skin,Skin,hand.weight(b.y));
        }
        // The boundary of a 6x2 opening becomes the proximal thumb loop.
        if(k==2 || k==4)
            for(int j=0;j<=6;++j)thumb[k==2?j:14-j]=row[j+17];
        if(k==3){thumb[7]=row[23];thumb[15]=row[17];}
        join(m,last,row,side,k==3 || k==4);
        last=row;
        ++k;
    }
    // Partition the end of the palm into four connected 16-sided rings.
    // The three web curves are shared by the adjacent digits.
    uint32_t web[5][5]{};
    for(int f=0;f<=4;++f){
        web[f][0]=last[f*4];
        web[f][4]=last[36-f*4];
        for(int j=1;j<=3;++j){
            if(f==0)web[f][j]=last[40-j];
            else if(f==4)web[f][j]=last[16+j];
            else{
                Vec3 d=m.vertices[web[f][0]].p, v=m.vertices[web[f][4]].p;
                web[f][j]=m.add(d+(v-d)*(j/4.),0,0,skin,Skin,hand.weight(.755));
            }
        }
    }
    for(int f=0;f<4;++f){
        Loop<16> start{};
        for(int j=0;j<4;++j){
            start[j]=last[4*f+j];
            start[4+j]=web[f+1][j];
            start[8+j]=last[32-4*f+j];
            start[12+j]=web[f][4-j];
        }
        fingertip(m,hand,f,start);
    }
    fingertip(m,hand,4,thumb);
    fairWebs(m,hand,startPalm,firstQuad);
    // The procedural skin tint is shared by the two sides of a hand. Use
    // its rotating tangent plane as one continuous mirrored UV chart so
    // neither the thumb nor the shared interdigital webs need split seams.
    Vec3 origin{};
    for(size_t i=startArm;i<m.vertices.size();++i){
        auto& v=m.vertices[i];
        const double y=v.p.y;
        if(y<=.842)origin=hand.point(y,0.,0.);
        else if(y!=origin.y){
            const auto axis=arm(male,side,y);
            origin={axis.x,y,axis.z};
        }
        const auto r=v.p-origin;
        const double angle=hand.turn(y)-.13;
        const double across=r.z*std::cos(angle)-side*r.x*std::sin(angle);
        v.u=.4+across/.234;
        v.v=((1.21-y)+1.94*std::max(0.,.907-y))/1.025;
    }
}
} // namespace atelier::anatomy

namespace atelier {
inline void body(Mesh& m,bool male,int outfit) {
    anatomy::neck(m,male);
    for(int side:{-1,1})anatomy::limb(m,male,side,outfit);
}
} // namespace atelier
