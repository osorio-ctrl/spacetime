#include "atelier/rig.hpp"
#include <cassert>
#include <iostream>
#include <limits>

namespace {
using namespace atelier;
double angle(Vec3 a,Vec3 b){
    return std::acos(std::clamp(dot(normalized(a),normalized(b)),-1.,1.));
}
void check(const Rig& rig,bool male){
    assert(length(rig.accel)<38.00001);
    for(int i=0;i<Bones;++i){
        Vec3 j=rig.joint(i);
        int p=rig.parent(i);
        assert(p<i && (p>=0 || i==Pelvis));
        assert(length(j)<2.5);
        assert(length(rig.transform(i,rig.bind(i,male))-j)<1.e-9);
        if(p>=0){
            // Each child's pivot must be shared by both adjacent bones.
            assert(length(rig.transform(p,rig.bind(i,male))-j)<1.e-9);
            double a=length(j-rig.joint(p)),b=length(rig.bind(i,male)-rig.bind(p,male));
            assert(std::abs(a-b)<1.e-9);
        }
        auto axis=[&](Vec3 dir){return rig.transform(i,rig.bind(i,male)+dir)-j;};
        assert(length(cross(axis({1,0,0}),axis({0,1,0}))-axis({0,0,1}))<1.e-9);
    }
    for(int side:{0,1}){
        const int k=side?ShinR:ShinL;
        const int e=side?ForeR:ForeL;
        double knee=angle(rig.joint(k)-rig.joint(k-1),rig.joint(k+1)-rig.joint(k));
        double elbow=angle(rig.joint(e)-rig.joint(e-1),rig.joint(e+1)-rig.joint(e));
        assert(knee<2.5 && elbow<2.61);
        double x=side?.106:-.106;
        assert(rig.transform(k+1,{x,0,-.058}).y>=-1.e-6);
        assert(rig.transform(k+2,{x,0,.175}).y>=-1.e-6);
    }
}

void cycle(int motion,bool male){
    constexpr int steps=960;
    constexpr double duration[]={1,4.6,1.04,.72,6.4};
    const double dt=duration[motion]/steps;
    Rig rig;
    rig.update(male,motion,0.);
    const auto first=rig;
    int planted=0,air=0;
    double peak=0,high=0,reach=0,footSpeed=0;
    for(int i=1;i<=steps;++i){
        auto left=rig.joint(FootL);
        rig.update(male,motion,dt);
        check(rig,male);
        auto foot=rig.joint(FootL);
        if(motion==0){
            Vec3 p{.07,.91,.126};
            for(int k=0;k<Bones;++k)assert(length(p-rig.transform(k,p))<1.e-12);
            assert(length(rig.accel)==0);
        }
        if(left.y<.088000001 && foot.y<.088000001){
            ++planted;
            double dz=(left.z-foot.z)/dt;
            if(planted==1)footSpeed=dz;
            // A supporting foot is fixed in the virtual ground frame.
            assert(std::abs(footSpeed-dz)<1.e-6 && std::abs(left.x-foot.x)<1.e-8);
        }
        if(foot.y>.088001&&rig.joint(FootR).y>.088001)++air;
        peak=std::max(peak,length(rig.accel));
        high=std::max(high,foot.y);
        reach=std::max(reach,rig.joint(HandR).y);
    }
    for(int i=0;i<Bones;++i)assert(length(first.joint(i)-rig.joint(i))<1.e-8);
    if(motion==1)assert(peak>.01 && peak<1.);
    if(motion==2)assert(air==0 && planted>steps*.55 && footSpeed>.8 && footSpeed<1.1 && high>.19);
    if(motion==3)assert(air>steps*.20 && planted>steps*.3 && footSpeed>2.3 && footSpeed<3 && high>.38);
    if(motion==4)assert(reach>1.45 && planted==steps);
    std::cout<<(male?"M":"F")<<" "<<motion<<" stance "<<planted/double(steps)
             <<" virtual m/s "<<footSpeed<<" peak head m/s^2 "<<peak<<"\n";
}

void transitions(){
    // Match a run pose halfway through its cycle to the corresponding
    // support leg. The first sample in the database has the opposite leg.
    movement::Database db;
    movement::Features query(movement::sample(3,.5),movement::sample(3,.5-1./64.),.72/64.);
    assert(db.match(3,query)==.5 && db.match(2,query)>.3 && db.match(2,query)<.85);
    Rig rig;
    rig.update(false,2,.39);
    double jump=0;
    for(int clip:{3,1,4,2,1,3,4,0}){
        for(int f=0;f<100;++f){
            auto old=rig;
            rig.update(false,clip,1./120.);
            check(rig,false);
            for(int i=0;i<Bones;++i)
                jump=std::max(jump,length(old.joint(i)-rig.joint(i)));
        }
    }
    assert(jump<.1);
    for(int k=0;k<Bones;++k)assert(length(rig.joint(k)-rig.bind(k,false))==0.);
    rig.update(true,3,.45);
    Vec3 head=rig.joint(Head);
    for(double bad:{0.,-1.,std::numeric_limits<double>::infinity()}){
        rig.update(true,3,bad);
        assert(length(head-rig.joint(Head))<1.e-9);
    }
    for(int i=0;i<600;++i){
        rig.update(true,(i/9)%5,1./60.);
        check(rig,true);
    }
    Rig a,b;
    for(int i=0;i<120;++i)a.update(true,3,1./120.);
    b.update(true,3,1.);
    for(int i=0;i<Bones;++i)assert(length(a.joint(i)-b.joint(i))<1.e-9);
    std::cout<<"Maximum transition step at 120 Hz "<<jump<<" m\n";
}
}

int main(){
    for(bool male:{false,true})for(int clip=0;clip<=4;++clip)cycle(clip,male);
    transitions();
}
