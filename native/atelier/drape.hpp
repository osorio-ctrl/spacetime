#pragma once
#include "ellen_pose.hpp"

namespace atelier {

// Reduced cloth dynamics in metres. A forced spring per attachment region
// gives trims and duplicate UV vertices the same displacement field.
struct Drape {
    void update(const EllenPose& pose,double time,double wind,double water,double wet,int outfit){
        const auto& j=pose.position;
        double dt=time-clock;
        bool reset=outfit!=style || dt<0. || dt>.24;
        clock=time;
        style=outfit;
        wet=unit(wet); water=unit(water);
        waterLevel=water;
        breeze=unit(wind)*(.76+.16*std::sin(3.1*time)+.08*std::sin(7.3*time))*(1.-.35*wet);
        hip=j[3];
        auto right=pose.rotation[3].apply({1,0,0});
        right.y=0.; right=normalized(right);
        auto fore=Vec3{-right.z,0,right.x};
        rightAxis=right;frontAxis=fore;
        // Shoulder, elbow, wrist and leg joints are skin-local indices.
        for(int s=0;s<2;++s){
            int a=s?80:125,e=s?81:130,h=s?82:136,k=s?223:239;
            arms[2*s]={j[a],j[e],.036,.029};
            arms[2*s+1]={j[e],j[h],.029,.021};
            thighs[s]={j[k]-fore*.014,j[k+1],.086,.050};
        }
        torso={j[5]+fore*.006,j[6]+fore*.016,.082,.103};
        waist={hip-fore*.014,j[5],.111,.076};
        // Cloth parameters are effective stiffness per unit mass and
        // aerodynamic coupling, not measured textile constants.
        Vec3 anchors[]={j[6],j[130],j[81],hip,j[5],hip};
        const double rate[]={325.,188.,188.,outfit==2?87.:122.,143.,450.};
        const double area[]={.08,.58,.58,outfit==4?.65:1.,.83,.05};
        for(int g=0;g<6;++g){
            auto& spring=springs[g];
            Vec3 delta=anchors[g]-spring.anchor;
            if(reset || dot(delta,delta)>.15*.15){
                spring={};spring.anchor=anchors[g];
                continue;
            }
            if(dt<1.e-6)continue;
            Vec3 velocity=delta/dt;
            Vec3 accel=spring.lastDt>0.?(velocity-spring.velocity)*(2./(dt+spring.lastDt)):Vec3{};
            spring.anchor=anchors[g];
            spring.lastDt=dt;
            spring.velocity=velocity;
            double inertia=std::min(1.,20./std::max(length(accel),.001));
            double scale=area[g],k=rate[g]/(1.+.32*wet);
            double damping=std::sqrt(k)*(1.19+.47*wet+.28*water);
            // Rest pattern already includes gravity. Apply only sag of
            // the compliant part plus the extra weight of absorbed water.
            Vec3 force=Vec3{4.6*breeze,-9.81*(.076+.057*wet)+1.01*breeze,
                            -.75*breeze+.52*breeze*std::sin(time*2.7+g)}
                        -accel*(.22*inertia);
            for(double left=dt;left>1.e-9;left-=1./180.){
                double h=std::min(left,1./180.);
                spring.v+=(force*scale-spring.offset*k-spring.v*damping)*h;
                spring.offset+=spring.v*h;
            }
        }
        if(outfit==1 || outfit==2 || outfit==4) legEnvelope(j);
    }

    Vec3 constrain(Vec3 p,Vec3 bind,int group,double flex)const{
        if(!(flex>0.) || group<0 || group>5)return p;
        double f=unit(flex);
        double wave=std::sin(clock*4.15+bind.x*13.+bind.z*11.+bind.y*8.);
        double flow=waterLevel*unit((.95-p.y)*9.);
        double scale=group==3?1.:group==4?.65:group==1||group==2?.32:.028;
        Vec3 flutter{.009*breeze*wave+.014*flow*std::sin(clock*2.1+bind.z*6.),
                     flow*(.049+.009*wave)+.005*breeze*wave,
                     flow*.039*std::clamp(bind.z*9.,-1.,1.)+.008*breeze*wave};
        p+=(springs[group].offset+flutter*scale)*f;
        // Fade constraints only at the attachments. Near the hem a
        // collision is a geometric limit independent of fabric stiffness.
        const double gain=ramp(f*4.);
        if(group==3 && (style==1 || style==2 || style==4)){
            // Look up the support plane on the authored side of the
            // panel. Never let an advancing knee flip front cloth behind it.
            double angle=std::atan2(bind.x,bind.z-.004);
            double u=angle*(sectors/movement::tau)+sectors;
            int i=int(u),a=i%sectors,b=(i+1)%sectors;
            auto n=normalized(normals[a]*(1.-(u-i))+normals[b]*(u-i));
            double support=dot(p-hip,n);
            // Offset successive petticoats by their distance from the
            // lining pattern. Even under pressure, sewn-on piping must
            // remain visible above the constrained base panel.
            double radius=std::sqrt(bind.x*bind.x+bind.z*bind.z);
            double lining=.111+.32*(1.05-bind.y);
            double thickness=std::clamp(.57*(radius-lining),0.,.052);
            auto gapAt=[&](double height){
                double y=std::clamp(height/dy,0.,rows-1.00001);
                int v=int(y);
                double da=lerp(hull[v][a],hull[v][b],u-i);
                double db=lerp(hull[v+1][a],hull[v+1][b],u-i);
                return lerp(da,db,y-v)+thickness-support;
            };
            // A rising knee lifts the fabric as well as pushing it out.
            // This shortens the stretched path from the waist to the hem.
            const double free=ramp(f*11.);
            double gap=gapAt(p.y);
            if(gap>.03 && bind.z>0.){
                double lift=free*ramp(bind.z*8.)*std::min(.10,.45*(gap-.03));
                p.y+=lift;
                gap=gapAt(p.y);
            }
            double push=gap>.014?gap:gap<-.014?0.:(gap+.014)*(gap+.014)/.056;
            p+=n*(free*push);
        }else if(group==1 || group==2){
            int i=2*(group-1);
            // A compliant torso contact lets the gathered inside of the
            // sleeve flatten. Arm clearance has priority under the arm.
            torso.project(p,gain*.67,.021);
            waist.project(p,gain*.52,.016);
            arms[i].project(p,gain,.019);
            arms[i+1].project(p,gain,.019);
        }else if(group==5){
            thighs[bind.x>0.].project(p,gain*ramp(std::abs(bind.x)*38.),.012);
        }else if(group==4){
            torso.project(p,gain,.011);
            waist.project(p,gain,.011);
        }
        return p;
    }

private:
    struct Spring { Vec3 anchor{},velocity{},offset{},v{}; double lastDt=0.; };
    struct Capsule {
        Vec3 a{},b{};
        double ra=0.,rb=0.;
        void project(Vec3& p,double gain,double limit)const{
            Vec3 axis=b-a;
            double t=unit(dot(p-a,axis)/std::max(1.e-10,dot(axis,axis)));
            Vec3 d=p-(a+axis*t);
            double r=lerp(ra,rb,t),q=dot(d,d);
            if(q>=r*r || q<1.e-14)return;
            double len=std::sqrt(q);
            p+=d*(gain*std::min(limit,r-len)/len);
        }
    };
    static double unit(double t){return std::clamp(t,0.,1.);}
    static double ramp(double t){t=unit(t);return t*t*(3.-2.*t);}
    static double lerp(double a,double b,double t){return a+(b-a)*t;}
    Spring springs[6]{};
    Capsule waist{},torso{},arms[4]{},thighs[2]{};
    Vec3 hip{},rightAxis{},frontAxis{};
    double breeze=0.,waterLevel=0.,clock=0.;
    int style=-1;
    static constexpr int sectors=48,rows=80;
    static constexpr double dy=.015;
    float hull[rows][sectors]{};
    Vec3 normals[sectors]{};

    // Rasterize both moving legs as swept spheres. Each horizontal slice
    // stores the convex support function of the pair, so the skirt bridges
    // the gap, including when the two knees move in opposite directions.
    void legEnvelope(const std::array<Vec3,263>& j){
        for(auto& row:hull)std::fill_n(row,sectors,0.f);
        for(int i=0;i<sectors;++i){
            double a=movement::tau*i/sectors;
            normals[i]=rightAxis*std::sin(a)+frontAxis*std::cos(a);
        }
        auto sphere=[&](Vec3 c,double r){
            Vec3 v=c-hip;
            float centre[sectors];
            for(int i=0;i<sectors;++i)centre[i]=float(dot(v,normals[i]));
            int lo=std::max(0,int((c.y-r)/dy)),hi=std::min(rows-1,int((c.y+r)/dy));
            for(int y=lo;y<=hi;++y){
                double d=c.y-y*dy;
                if(std::abs(d)>r)continue;
                float radius=float(std::sqrt(r*r-d*d));
                for(int i=0;i<sectors;++i)
                    hull[y][i]=std::max(hull[y][i],centre[i]+radius);
            }
        };
        for(int s=0;s<2;++s){
            const auto& leg=thighs[s];
            for(int n=0;n<=14;++n){
                double t=n/14.;
                sphere(leg.a+(leg.b-leg.a)*t,.092-.036*ramp((t-.28)/.66));
            }
            int k=s?224:240;
            // The long back panels also follow the heel and raised toe.
            // Sweep along the sole in the foot frame, including its heel.
            if(style==2){
                Vec3 toe=j[k+2],ankle=j[k+1];
                Vec3 sole=normalized(toe-ankle);
                for(int a=0;a<=8;++a)
                    sphere(ankle+sole*(.020*a)-frontAxis*.022,.067);
                sphere(ankle-frontAxis*.038,.075);
            }
            for(int n=1;n<=14;++n){
                double t=n/14.;
                sphere(j[k]+(j[k+1]-j[k])*t-frontAxis*(.021*std::sin(t*movement::tau*.5)),
                       .056-.024*ramp((t-.46)/.54));
            }
        }
        // Bound the vertical gradient of the contact envelope. The panels
        // can hang free below a knee rather than folding around its underside.
        for(int y=rows-2;y>=0;--y)for(int i=0;i<sectors;++i)
            hull[y][i]=std::max(hull[y][i],hull[y+1][i]-float(.74*dy));
        for(int y=1;y<rows;++y)for(int i=0;i<sectors;++i)
            hull[y][i]=std::max(hull[y][i],hull[y-1][i]-float(1.55*dy));
    }
};
} // namespace atelier
