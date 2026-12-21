#pragma once
#include "rig.hpp"

namespace atelier {
// Orientations are absolute deltas in the bind frame. A point with unit
// influence i maps to position[i]+rotation[i].apply(point-rest[i]).
struct EllenPose {
    using Q=movement::Q;
    std::array<Q,263> rotation{};
    std::array<Vec3,263> position{};

    void update(const Rig& rig,const std::array<Vec3,263>& rest,
                const std::array<int,263>& parents,int motion,
                double clock,double wind,double water) {
        if(motion==0){rotation.fill(Q{});position=rest;return;}
        // The file's skin references glTF nodes 5..267 in this order.
        auto at=[&](int n){return rest[n-5];};
        auto mix=[](Q a,Q b,double t){
            double s=dot(a.v,b.v)+a.w*b.w<0.?-t:t;
            Q r{(1.-t)*a.w+s*b.w,a.v*(1.-t)+b.v*s};
            double d=1./std::sqrt(r.w*r.w+dot(r.v,r.v));
            return Q{r.w*d,r.v*d};
        };
        // Recover the two orthogonal basis columns of each rigid transform.
        std::array<Q,Bones> frame{};
        for(int b=0;b<Bones;++b){
            Vec3 o=rig.transform(b,{});
            Q q=Q::align(movement::x,rig.transform(b,movement::x)-o);
            frame[b]=Q::align(q.apply(movement::y),rig.transform(b,movement::y)-o)*q;
        }
        std::array<bool,263> keyed{};
        auto set=[&](int n,Q q){rotation[n-5]=q;keyed[n-5]=true;};
        const Q hips=frame[Pelvis];
        set(8,hips);
        set(9,mix(hips,frame[Spine],.42));
        set(10,frame[Spine]);
        set(11,frame[Chest]);
        set(12,frame[Neck]);
        set(13,frame[Head]);

        // Use original shoulder spacing and align A-pose arms with a
        // relaxed stance. Slight abduction keeps the hands off the skirt.
        Vec3 shift=(rig.joint(Pelvis)-rig.bind(Pelvis,false))*1.02;
        std::array<Vec3,2> ankles{};
        for(int side=0;side<2;++side){
            int b=side?ClavR:ClavL;
            int a=side?85:130,e=side?86:135,h=side?87:141;
            double s=side?1.:-1.;
            Q upper=frame[b+1]*Q::align(at(e)-at(a),{.105*s,-.26,-.008});
            Q wrist=Q::align(at(h)-at(e),{.073*s,-.234,.024});
            Q lower=frame[b+2]*wrist;
            set(side?84:123,frame[b]);
            set(a,upper);set(e,lower);set(h,frame[b+3]*wrist);
            set(side?111:139,mix(upper,lower,.5));
            set(side?109:137,mix(lower,frame[b+3]*wrist,.42));
            // Preserve ankle trajectories relative to the individual soles.
            int k=side?228:244;
            ankles[side]=at(k+2)+(rig.joint(b+6)-rig.bind(b+6,false))*1.02;
            Vec3 gap=at(8)+hips.apply(at(k)-at(8))+shift-ankles[side];
            double reach=length(at(k+1)-at(k))+length(at(k+2)-at(k+1))-.0001;
            shift.y+=std::min(0.,std::sqrt(std::max(0.,reach*reach-gap.x*gap.x-gap.z*gap.z))-gap.y);
        }
        double swing[2]{};
        for(int side=0;side<2;++side){
            int b=side?ThighR:ThighL,k=side?228:244;
            Vec3 hip=at(8)+hips.apply(at(k)-at(8))+shift;
            Vec3 upper=at(k+1)-at(k),lower=at(k+2)-at(k+1);
            Vec3 leg=ankles[side]-hip,axis=normalized(leg);
            double d=(dot(upper,upper)-dot(lower,lower)+dot(leg,leg))/(2.*length(leg));
            Vec3 pole=hips.apply(movement::z);
            Vec3 knee=axis*d+normalized(pole-axis*dot(axis,pole))*std::sqrt(std::max(0.,dot(upper,upper)-d*d));
            Q thigh=Q::align(upper,knee),shin=Q::align(lower,leg-knee);
            set(k,thigh);set(k+1,shin);set(k+2,frame[b+2]);set(k+3,frame[b+3]);
            set(side?233:252,mix(thigh,shin,.5));
            set(side?236:250,mix(shin,frame[b+2],.48));
            set(k+10,mix(hips,thigh,.4));set(k+12,mix(hips,thigh,.54));
            set(side?262:260,mix(hips,thigh,.42));
            set(side?264:266,mix(hips,thigh,.18));
            swing[side]=std::atan2(-knee.z,-knee.y);
        }
        const double gust=wind*(.72+.18*std::sin(3.*clock)+.10*std::sin(6.33*clock));
        const double surf=water*std::sin(clock*2.04);
        // Seven independent skirt strips plus the shorter centre back.
        // The waist follows the spine, the hem yields to the advancing leg.
        for(int strip=0;strip<8;++strip){
            int first=strip==7?213:162+5*strip;
            int edge=strip%3;
            double bend=strip==6?std::min({0.,swing[0],swing[1]}):
                        strip==7?std::max({0.,swing[0],swing[1]}):swing[strip<3];
            if(strip<6)bend=edge==0?std::min(0.,bend):edge==2?std::max(0.,bend):bend*.24;
            for(int j=0;j<(strip==7?3:4);++j){
                double t=std::min(1.,(j+(strip==7?1.:0.))/3.);
                double ripple=.018*std::sin(clock*4.1-.72*j+strip*.75);
                double outward=(strip==7 || edge==2)?1.:-1.;
                double lift=(edge==1&&strip<6?0.:outward)*water*(.11+.044*std::sin(clock*2.-.6*j));
                set(first+j,mix(frame[Spine],hips,t)*Q::rotate({
                    t*(.38+.62*t)*(bend*.72+ripple+lift),0,t*t*(.10*gust+.045*surf)}));
            }
        }
        for(int n=217;n<=223;++n){
            double u=(n-217)/6.,phase=clock*(2.2+water)-u*2.85;
            set(n,mix(frame[Spine],hips,u)*Q::rotate({
                .09*std::cos(phase)+water*.23+.06*surf,
                (.07+.28*u+.14*water)*std::sin(phase)-.09*gust,0}));
        }
        // One FK pass over the original hierarchy, including fingers,
        // unweighted helpers, hair segments and all terminal joints.
        for(int i=0;i<263;++i){
            int p=parents[i],n=i+5;
            Q parent=p<0?Q{}:rotation[p];
            position[i]=p<0?rest[i]+shift:position[p]+parent.apply(rest[i]-rest[p]);
            if(!keyed[i])rotation[i]=parent;
            if((n>=26&&n<=55)||(n>=62&&n<=65)||(n>=70&&n<=83)){
                double wave=std::sin(4.3*clock-.68*n);
                double drag=std::clamp(-.0016*rig.accel.x,-.028,.028);
                rotation[i]=parent*Q::rotate({.012*wave+.026*gust,0.,.041*gust+.009*wave+drag*.63});
            }
        }
    }
};
} // namespace atelier
