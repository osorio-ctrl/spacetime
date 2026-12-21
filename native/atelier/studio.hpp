#pragma once
#include "../frame.hpp"
#include "draw.hpp"
#include "lowpoly.hpp"
#include "rig.hpp"
#include "face.hpp"
#include "ellen.hpp"
#include <memory>
#include "onizaki.hpp"
#include "onizaki_body.hpp"
#include "hair.hpp"
#include "body.hpp"
#include "wardrobe.hpp"

namespace atelier {
struct Studio {
    bool active=false,male=false,paused=false,dirty=true;
    int fashion=0;
    int outfit=0,style=0,motion=1,env=0,view=0,framing=0;
    std::unique_ptr<Ellen> ellen;
    std::unique_ptr<LowPoly> low;
    Mesh model;
    Draw draw;
    Rig rig;
    HairMotion locks;
    std::vector<Vec3> points,normals;
    double clock=0,wet=0,water=0,wind=0;
    double yaw=.735,pitch=-.086,zoom=1,xoff=0,yoff=0;
    double blink=0;
    struct Spring {
        double x=0,v=0;
        void step(double target,double dt,double stiffness,double damping){
            for(;dt>1.e-9;dt-=1./120.){
                double h=std::min(dt,1./120.);
                v+=((target-x)*stiffness-v*damping)*h;
                x+=v*h;
            }
        }
    } sway,lift;
    void frame(int index){
        framing=std::clamp(index,0,3);
        yaw=framing==0?.735:framing==1?.16:framing==2?.88:1.57079633;
        if(low&&framing==1)yaw=0.;
        pitch=framing==2?.13:framing==0?-.086:0.;
        zoom=1.;xoff=yoff=0;
    }
    void choose(int k,int y){
        active=k!=8;
        switch(k){
        case 1:
            if(y!=2)ellen.reset();
            if(y<3)low.reset();
            if(low){frame(1);view=0;}
            male=y==1;dirty=true;locks={};break;
        case 2:style=std::clamp(y,0,2);dirty=true;locks={};break;
        case 3:outfit=std::clamp(y,0,21);dirty=true;frame(1);break;
        case 4:motion=std::clamp(y,0,4);paused=false;if(motion>=2)frame(1);break;
        case 5:env=std::clamp(y,0,3);if(env==3)frame(1);break;
        case 6:view=std::clamp(y,0,low?1:3);dirty=true;break;
        case 7:frame(y);break;
        case 9:fashion=std::clamp(y,0,5);frame(1);break;
        case 8:draw={};model={};points={};normals={};dirty=true;break;
        }
    }
    double height()const{return (framing==1?.988:framing==2?.135:.203)/zoom;}
    void control(int kind,double x,double y){
        switch(kind){
        case 1:yaw-=x;pitch=std::clamp(pitch+y,-1.36,1.36);break;
        case 2:xoff-=x*height()*2.;yoff+=y*height()*2.;break;
        case 3:zoom=std::clamp(zoom*std::exp(x),.15,framing==1?13.:3.);break;
        case 5:frame(framing);break;
        case 9:paused=!paused;break;
        }
    }
    void build(double closed){
        model.vertices.clear();model.indices.clear();model.quads.clear();
        if(male)face(model,true,closed);else importedHead(model);
        hair(model,male,style);
        if(male)body(model,true,outfit);else importedBody(model,outfit);
        auto clothing=model.vertices.size();
        wardrobe(model,male,outfit);
        // Ease the cloth at the base of the neck before applying the rig.
        for(size_t i=clothing;i<model.vertices.size();++i){
            auto& p=model.vertices[i].p;
            if(p.y<=1.325)continue;
            double t=std::clamp((p.y-1.325)/.115,0.,1.);
            p.y-=(male?.014:.025)*t*t;
        }
        blink=closed;dirty=false;
    }
    void simulate(double dt){
        if(low){
            if(dirty){low->show(draw,view==1);dirty=false;}
            return;
        }
        if(paused)dt=0.;
        clock+=dt;
        rig.update(male,motion,dt);
        double s=std::fmod(clock,4.85)-3.5;
        double closed=male&&motion?std::clamp(1.-std::abs(s)/.106,0.,1.):0.;
        if(!ellen&&(dirty||closed!=blink))build(closed);
        water+=((env==3?1.:0.)-water)*(-std::expm1(-dt*3.));
        wind+=((env==1?1.:env==2?.56:.04)-wind)*(-std::expm1(-dt*2.8));
        wet+=((env>=2?1.:0.)-wet)*(-std::expm1(-dt*(env>=2?1.2:.19)));
        if(ellen){
            ellen->evaluate(draw,rig,motion,view,clock,wind,water,fashion,wet);
            return;
        }
        draw.ellen=false;
        locks.advance(dt,wind,wet,water,rig.accel);
        double gust=wind*(.73+.19*std::sin(clock*3.)+.13*std::cos(clock*6.33));
        sway.step(std::clamp(.048*gust-.0013*rig.accel.x,-.045,.062),dt,65.,8.+6.*wet);
        lift.step(std::clamp(.021*gust-.0006*rig.accel.y-.004*wet,-.018,.045),dt,94.,10.+4.*wet);
        points.resize(model.vertices.size());
        normals.assign(points.size(),Vec3{});
        for(size_t i=0;i<points.size();i++){
            const auto& a=model.vertices[i];
            Vec3 p=a.mat==Hair?locks.move(a):a.p;
            auto w=a.w;
            Vec3 pos=rig.transform(w.a,p);
            if(w.mix>0)pos+=(rig.transform(w.b,p)-pos)*w.mix;
            if(a.flex>0.&&(a.mat==Cloth||a.mat==Trim)){
                double floated=water*std::clamp((.94-pos.y)*8.,0.,1.);
                double def=a.flex*(1.-.24*wet);
                double wave=std::sin(4.2*clock+23.*p.x+15.*p.z);
                pos.x+=def*sway.x*(.77+.23*wave);
                pos.y+=def*(lift.x+.068*floated*(1.+.19*wave));
                pos.z+=def*(.27*sway.x*wave+floated*.044*std::tanh(p.z*34.));
            }
            points[i]=pos;
        }
        const auto& idx=model.indices;
        for(size_t j=0;j<idx.size();j+=3){
            auto a=idx[j],b=idx[j+1],c=idx[j+2];
            Vec3 n=cross(points[b]-points[a],points[c]-points[a]);
            normals[a]+=n;normals[b]+=n;normals[c]+=n;
        }
        draw.samples.clear();
        for(size_t j=0;j<points.size();++j){
            auto& v=model.vertices[j];
            auto p=points[j],n=normalized(normals[j]);
            auto w=v.w;
            draw.samples.push_back({float(p.x),float(p.y),float(p.z),float(v.u),float(v.v),
                 uint32_t(v.mat)<<24|(v.rgb&0xffffff),float(n.x),float(n.y),float(n.z),
                 float(w.a+(w.b-w.a)*w.mix)});
        }
        draw.order=idx;draw.solid=uint32_t(idx.size());
        if(view==1){
            for(auto q:model.quads)draw.order.insert(draw.order.end(),{q[0],q[1],q[1],q[2],q[2],q[3],q[3],q[0]});
        }
        if(view==2){
            auto first=uint32_t(draw.samples.size());
            for(int k=0;k<Bones;++k){
                Vec3 p=rig.joint(k);
                draw.samples.push_back({float(p.x),float(p.y),float(p.z),0,0,0,0,0,1,0});
                if(rig.parent(k)>=0)draw.order.insert(draw.order.end(),{first+k,first+uint32_t(rig.parent(k))});
            }
        }
    }
    Frame step(double dt,double aspect){
        simulate(dt);
        Frame f{};
        auto put=[](float* a,Vec3 v,double w=0){
            a[0]=float(v.x);a[1]=float(v.y);a[2]=float(v.z);a[3]=float(w);
        };
        Vec3 back={sin(yaw)*cos(pitch),sin(pitch),cos(yaw)*cos(pitch)};
        Vec3 right={cos(yaw),0,-sin(yaw)},up=cross(back,right);
        Vec3 target=framing==1?Vec3{0,.857,0}:framing==2?
             rig.transform(HandR,{.294,.757,.029}):rig.transform(Head,{0,1.557,.008});
        if(ellen){
            const auto& pose=ellen->pose;
            if(framing==2)target=pose.position[82]+pose.rotation[82].apply({.055,-.052,0.});
            else if(framing!=1)target=pose.position[8]+pose.rotation[8].apply({0,.076,.036});
        }
        if(low){
            bool m=low->man;
            target=framing==1?Vec3{0,m?.884:.827,0}:framing==2?
                (m?Vec3{.239,.896,.043}:Vec3{.257,.738,.046}):Vec3{0,m?1.641:1.438,m?0.:-.044};
        }
        target+=right*xoff+up*yoff;
        double h=height()*std::max(1.,(framing==1?.52:.745)/aspect);
        double d=(framing==1?4.7:framing==2?.65:1.53)/std::sqrt(zoom);
        if(ellen){
            if(framing==1){
                d=5.8/std::sqrt(zoom);
                h=std::max(.96*h,.54/(zoom*aspect));
            }
            else if(framing!=2)h*=1.10;
        }
        if(low){
            if(framing==1)h=std::max(low->man?.968:.902,.358/aspect)/zoom;
            if(framing==0||framing==3)h*=(low->man?.97:1.32);
            d=(framing==1?10.:2.5)/std::sqrt(zoom);
        }
        put(f.eye,target+back*d,h/d);
        put(f.forward,-back);put(f.right,right);put(f.up,up);
        put(f.focus,-back*d,d);put(f.primary[0],rig.joint(FootL));put(f.primary[1],rig.joint(FootR));
        if(ellen){
            put(f.primary[0],ellen->pose.position[225]);put(f.primary[1],ellen->pose.position[241]);
        }
        if(low){
            double feet=low->man?.121:.222;
            put(f.primary[0],{-feet,0,0});put(f.primary[1],{feet,0,0});
        }
        Vec3 origin=rig.transform(Head,{0,1.555,0});
        put(f.energy[0],origin);
        put(f.energy[1],rig.transform(Head,{1,1.555,0})-origin);
        put(f.energy[2],rig.transform(Head,{0,2.555,0})-origin);
        f.geo[0]=float(view);f.geo[1]=low?0.f:float(env);f.geo[2]=low?0.f:float(wet);f.geo[3]=float(framing);
        f.screen[2]=float(clock);f.state[0]=34;f.portrait=&draw;
        return f;
    }
};
}
