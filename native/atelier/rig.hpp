#pragma once
#include "mesh.hpp"
#include <numbers>

namespace atelier {
namespace movement {
constexpr double tau=2.*std::numbers::pi;
constexpr int chain[2]={ClavL,ClavR};
constexpr double period[5]={1.,4.6,1.04,.72,6.4};
constexpr Vec3 x{1,0,0},y{0,1,0},z{0,0,1};

struct Q {
    double w=1;
    Vec3 v{};
    Vec3 apply(Vec3 p) const {return p+cross(v,cross(v,p)+p*w)*2.;}
    Q operator*(Q r)const{
        return {w*r.w-dot(v,r.v),r.v*w+v*r.w+cross(v,r.v)};
    }
    static Q axis(Vec3 n,double a){return {std::cos(.5*a),n*std::sin(.5*a)};}
    static Q rotate(Vec3 a){return axis(y,a.y)*axis(z,a.z)*axis(x,a.x);}
    static Q align(Vec3 from,Vec3 to){
        from=normalized(from);to=normalized(to);
        double w=1.+dot(from,to);
        if(w<1.e-10)return {0.,normalized(cross(from,std::abs(from.x)<.7?x:z))};
        double norm=1./std::sqrt(2*w);
        return {w*norm,cross(from,to)*norm};
    }
};
inline double fract(double u){return u-std::floor(u);}
inline double ease(double t){t=std::clamp(t,0.,1.);return t*t*t*(10+t*(-15+t*6));}

struct Plan {
    Vec3 pelvis{0,.88,0};
    std::array<Vec3,Bones> angles{};
    std::array<Vec3,2> feet{{{-.106,.088,0},{.106,.088,0}}};
};
inline Plan blend(Plan a,const Plan& b,double t){
    a.pelvis+=(b.pelvis-a.pelvis)*t;
    for(int j=0;j<Bones;++j)a.angles[j]+=(b.angles[j]-a.angles[j])*t;
    for(int i=0;i<2;++i)a.feet[i]+=(b.feet[i]-a.feet[i])*t;
    return a;
}

// Authoring space: local joint rotations in radians and two independent
// ankle constraints. Only the shoe rotations are relative to the floor.
inline Plan sample(int clip,double phase){
    Plan a;
    if(!clip)return a;
    auto& r=a.angles;
    double t=tau*phase;
    if(clip==1){
        double breath=std::sin(t),shift=std::sin(t-.51);
        a.pelvis+=Vec3{.016*shift,-.007+.003*breath,.003*breath};
        r[Pelvis]={.01,.031*shift,-.023*shift};
        r[Spine]={-.013*breath,-.022*shift,.036*shift};
        r[Chest]={-.021*breath,.016*std::cos(t),0};
        r[Neck]={.024*breath,0,0};
        r[Head]={.023*std::sin(2*t),.079*std::sin(t-.22),.028*std::sin(t+.1)};
        for(int i=0;i<2;++i){
            int b=chain[i];double s=i?1:-1;
            r[b].z=s*.026*breath;
            r[b+1]={.055+.035*s*shift,-s*.047,s*(-.044-.018*breath)};
            r[b+2].x=-.165-.033*s*shift;
            r[b+3].z=.035*s;
        }
    }else if(clip==2 || clip==3){
        bool run=clip==3;
        double duty=run?.37:.62;
        double span=run?.334:.282;
        double stride=t-tau*duty*.5;
        double weight=std::cos(stride),twist=-std::sin(stride);
        a.pelvis={(run?-.017:-.031)*weight,
                  run?.779-.036*std::cos(2*stride):.846+.026*std::cos(2*stride),
                  run?-.026:0.};
        r[Pelvis]={run?.045:.009,(run?.154:.109)*twist,-.038*weight};
        r[Spine]={run?.115:.031,-.156*twist,.037*weight};
        r[Chest]={run?.075:.009,(run?-.21:-.074)*twist,.049*weight};
        r[Neck]={run?-.118:-.036,.086*twist,-.025*weight};
        r[Head]={-.017*std::cos(2*stride)-(run?.067:0.),.023*twist,-.015*weight};
        for(int i=0;i<2;++i){
            int b=chain[i];double s=i?1:-1;
            double cycle=fract(phase+i*.5),q=std::max(0.,(cycle-duty)/(1.-duty));
            // Linear travel on the support interval. The Hermite return
            // has the same treadmill speed at lift-off and touchdown.
            double v=2.*span/duty;
            double travel=span-v*cycle+v*q*q*(3.-2.*q);
            double wave=std::sin(tau*.5*q),lift=wave*wave;
            a.feet[i]={s*(.088+.018*lift),
                       .088+(run?.315:.124)*lift*(1.+.53*std::cos(tau*.5*q)),travel};
            r[b+6]={lift*((run?.64:.24)+.38*std::cos(tau*.5*q)),0,0};
            r[b+7].x=-.21*lift;
            double swing=-s*std::cos(t-tau*(duty-.5)*.5-.12);
            r[b].z=s*.042*swing;
            r[b+1]={ (run?.58:.16)+(run?.79:.40)*swing,-s*(run?.18:.074),s*(run?.08:-.018)};
            r[b+2].x=-(run?1.43:.38)+.14*swing;
            r[b+3].x=-.055*swing;
        }
    }else{
        // Shift weight, dip, raise a hand and extend the other arm.
        double reach=.5-.5*std::cos(t),sway=std::sin(t);
        double dip=.5-.5*std::cos(2*t);
        a.pelvis+=Vec3{.066*sway,-.011-.143*dip,-.114*dip};
        r[Pelvis]={.125*dip,.165*sway,-.056*sway};
        r[Spine]={.094*dip,.16*sway,.092*sway};
        r[Chest]={-.072*reach,.085*sway,.03*sway};
        r[Neck]={-.121*dip,-.084*sway,-.052*sway};
        r[Head]={-.105*reach,.33*sway,.058*std::sin(t*2)};
        r[ClavL].z=-.28*reach;
        r[ArmL]={-.24-.43*dip,.08,-1.48*reach};
        r[ForeL].x=-.2-.72*reach;
        r[HandL].y=.17*std::sin(t*3);
        r[ClavR].z=.195*reach;
        r[ArmR]={-.09-.52*reach,-.23,.98*reach};
        r[ForeR].x=-.25-1.62*reach;
        r[HandR].z=.26*std::sin(5*t)*reach;
    }
    return a;
}

// A phase index over five cyclic clips. Compare positions, velocities,
// contacts and upper-body pose, not just the frame number of the old clip.
struct Features {
    std::array<Vec3,7> value{};
    unsigned contact=0;
    Features()=default;
    Features(const Plan& a,const Plan& prev,double dt){
        value[6]=a.pelvis;
        for(int i=0;i<2;++i){
            value[i]=a.feet[i];
            value[2+i]=(a.feet[i]-prev.feet[i])*(.058/dt);
            value[4+i]=a.angles[chain[i]+1]*.155;
            if(a.feet[i].y<.091)contact|=1u<<i;
        }
    }
    double score(const Features& b)const{
        double d=contact!=b.contact?.033:0.;
        for(int i=0;i<7;++i){
            auto v=value[i]-b.value[i];
            d+=dot(v,v);
        }
        return d;
    }
};
struct Database {
    static constexpr int frames=64;
    std::array<std::array<Features,frames>,5> clips;
    Database(){
        for(int c=0;c<5;++c)for(int j=0;j<frames;++j){
            double phase=double(j)/frames;
            clips[c][j]=Features(sample(c,phase),sample(c,phase-1./frames),period[c]/frames);
        }
    }
    double match(int clip,const Features& current)const{
        double best=1.e30;
        int at=0;
        for(int j=0;j<frames;++j){
            double cost=clips[clip][j].score(current);
            if(cost<best){best=cost;at=j;}
        }
        return double(at)/frames;
    }
};
} // namespace movement

struct Rig {
    Vec3 accel{};
    Rig(){initialize(false);}
    int parent(int bone)const{
        constexpr int parents[Bones]={-1,Pelvis,Spine,Chest,Neck,
            Chest,ClavL,ArmL,ForeL,Pelvis,ThighL,ShinL,FootL,
            Chest,ClavR,ArmR,ForeR,Pelvis,ThighR,ShinR,FootR};
        return bone>=0&&bone<Bones?parents[bone]:-1;
    }
    Vec3 bind(int bone,bool male)const{
        constexpr Vec3 body[]={{0,.88,0},{0,1.032,0},{0,1.222,0},{0,1.399,0},{0,1.477,0}};
        if(bone<0 || bone>=Bones)return {};
        if(bone<ClavL)return body[bone];
        double s=bone<ClavR?-1.:1.;
        switch((bone-ClavL)%8){
            case 0:return {s*.042,1.357,0};
            case 1:return {s*(male?.186:.165),1.358,0};
            case 2:return {s*.24,1.083,0};
            case 3:return {s*.282,.842,.024};
            case 4:return {s*.089,.880,0};
            case 5:return {s*.10,.478,.013};
            case 6:return {s*.106,.088,0};
            default:return {s*.106,.04,.112};
        }
    }
    Vec3 transform(int bone,Vec3 p) const {
        if(bone<0||bone>=Bones)return p;
        const auto& b=joints_[bone];
        return b.point+b.q.apply(p-b.rest);
    }
    Vec3 joint(int bone)const{return bone>=0&&bone<Bones?joints_[bone].point:Vec3{};}
    void update(bool male,int motion,double dt){
        using namespace movement;
        if(!(dt>=0.)||!std::isfinite(dt))dt=0.;
        if(motion<0||motion>=5)motion=0;
        if(male!=male_)initialize(male);
        bool first=clip_<0;
        if(first){
            clip_=motion;phase_=0;age_=fade;
        }else if(clip_!=motion){
            static const Database database;
            outgoing_=age_>=fade?clip_:-1;
            departure_=phase_;
            phase_=database.match(motion,features_);
            previous_=plan_;
            age_=0.;
            clip_=motion;
        }
        phase_=fract(phase_+dt/period[clip_]);
        age_=std::min(fade,age_+dt);
        auto next=sample(clip_,phase_);
        if(age_<fade){
            // Keep the outgoing stride moving while the new one gains
            // weight. During an interrupted transition retain its last pose.
            if(outgoing_>=0)previous_=sample(outgoing_,fract(departure_+age_/period[outgoing_]));
            next=blend(previous_,next,ease(age_/fade));
        }
        if(first || dt>.12)features_=Features(next,next,1.);
        else if(dt>0.)features_=Features(next,plan_,dt);
        plan_=next;
        Vec3 old=joint(Head);
        solve();
        if(first||dt>.12||dt<1.e-7||(!clip_ && age_>=fade)){
            accel=velocity_={};lastDt_=0.;
        }else{
            auto velocity=(joint(Head)-old)/dt;
            if(lastDt_>0.){
                auto raw=(velocity-velocity_)*(2./(lastDt_+dt));
                double norm=length(raw);
                if(norm>38.)raw*=38./norm;
                accel+=(raw-accel)*(-std::expm1(-38.*dt));
            }
            velocity_=velocity;lastDt_=dt;
        }
    }

private:
    struct Joint{Vec3 rest,point;movement::Q q;};
    static constexpr double fade=.28;
    std::array<Joint,Bones> joints_{};
    movement::Plan previous_,plan_;
    movement::Features features_;
    Vec3 velocity_{};
    double phase_=0,departure_=0,age_=0,lastDt_=0;
    int clip_=-1,outgoing_=-1;
    bool male_=false;
    void initialize(bool male){
        male_=male;clip_=-1;
        for(int i=0;i<Bones;++i){
            auto p=bind(i,male);
            joints_[i]={p,p,{}};
        }
    }
    void solve(){
        using namespace movement;
        if(!clip_ && age_>=fade){
            for(auto& j:joints_){j.point=j.rest;j.q={};}
            return;
        }
        auto& hip=joints_[Pelvis];
        hip.point=plan_.pelvis;
        hip.q=Q::rotate(plan_.angles[Pelvis]);
        // Ease into the reach limit to avoid a sudden knee extension and
        // the corresponding spike in the head acceleration signal.
        double permitted=1.e3;
        for(int s=0;s<2;++s){
            int k=chain[s]+4;
            Vec3 d=transform(Pelvis,joints_[k].rest)-plan_.feet[s];
            double reach=length(joints_[k+1].rest-joints_[k].rest)
                        +length(joints_[k+2].rest-joints_[k+1].rest)-.00015;
            permitted=std::min(permitted,std::sqrt(std::max(0.,reach*reach-d.x*d.x-d.z*d.z))-d.y);
        }
        double band=std::clamp(.55*(.88-hip.point.y),.0001,.034);
        double nearLimit=std::max(0.,band-std::abs(permitted));
        hip.point.y+=std::min(0.,permitted)-.25*nearLimit*nearLimit/band;
        auto fk=[&](int k){
            int p=parent(k);
            joints_[k].point=transform(p,joints_[k].rest);
            joints_[k].q=joints_[p].q*Q::rotate(plan_.angles[k]);
        };
        for(int k=Spine;k<=Head;++k)fk(k);
        for(int side=0;side<2;++side){
            int b=chain[side];
            for(int k=b;k<=b+3;++k)fk(k);
            // Two-link inverse kinematics. The bind knee defines a
            // character-specific forward bending plane, also at near rest.
            auto& thigh=joints_[b+4];
            auto& shin=joints_[b+5];
            auto& foot=joints_[b+6];
            thigh.point=transform(Pelvis,thigh.rest);
            foot.point=plan_.feet[side];
            Vec3 r=foot.point-thigh.point,axis=normalized(r);
            Vec3 upper=shin.rest-thigh.rest,lower=foot.rest-shin.rest;
            double len=length(r),u=(dot(upper,upper)-dot(lower,lower)+len*len)/(2.*len);
            auto line=normalized(upper+lower);
            auto pole=hip.q.apply(normalized(upper-line*dot(line,upper)));
            auto bend=normalized(pole-axis*dot(axis,pole));
            shin.point=thigh.point+axis*u+bend*std::sqrt(std::max(0.,dot(upper,upper)-u*u));
            thigh.q=Q::align(upper,shin.point-thigh.point);
            shin.q=Q::align(lower,foot.point-shin.point);
            foot.q=Q::rotate(plan_.angles[b+6]);
            fk(b+7);
        }
    }
};
} // namespace atelier
