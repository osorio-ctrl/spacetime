#include "world.hpp"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace {
constexpr double AU=206264.80624709636;
constexpr int atlasId=1000, exoId=5000, starId=100000;
constexpr Vec3 X{1,0,0},Y{0,1,0},Z{0,0,1};
void put(float* dst,Vec3 v,double w=0) {
    dst[0]=float(v.x);dst[1]=float(v.y);dst[2]=float(v.z);dst[3]=float(w);
}
}
void World::load(Catalog::Reader reader) {
    catalog.load(reader);
    scene(0);
}
const World::Entity* World::find(int key) const {
    for(auto& b:bodies) if(b.key==key)return &b;
    return nullptr;
}
void World::refresh(){
    bodies.clear();
    if(current==1||current==2){
        auto add=[&](const BodyData& d,int key,double factor){
            bodies.push_back({d.p*factor,d.velocity*factor,d.radius*factor,d.mass/1.98847e30,d.type,key,d.kelvin});
        };
        if(current==1) {
            int i=0;
            for(auto& d:catalog.solar(days)) add(d,i++,1.);
        } else {
            int i=atlasId;
            for(auto& d:catalog.atlas)add(d,i++,1.);
            i=exoId;
            for(auto& d:catalog.exoplanets(days)){
                add(d,i++,1.);
                bodies.back().light=normalized(catalog.atlas[d.hostIndex].p-d.p);
            }
            bodies.push_back({{},{},.00465047/AU,1,1,0});
        }
        if(locked>=starId && size_t(locked-starId)<catalog.stars.size()){
            auto& s=catalog.stars[locked-starId];
            double scale=current==1?AU:1.;
            bodies.push_back({Vec3{s.x,s.y,s.z}*scale,{},std::max(double(s.size),1e-9)*scale,
                              1,s.size>=.9?20:1,locked});
        }
    }else{
        for(auto& b:sandbox.bodies){
            double size=b.radius;
            int material=b.type;
            if(current==3&&b.id>0){
                // The cloud obscures embryos until the gas clears. Only show the
                // dominant eight seeds as solids. Collisions use physical radii.
                if(b.id>8) continue;
                constexpr int surfaces[]={1,2,5,2,5,6,7,8,9};
                material=surfaces[b.id];
                double first=b.id>=5 ? 12.+(b.id-5)*1.53 : 23.6-(b.id-1)*1.35;
                double clear=std::clamp((sandbox.time-first)/3.4,0.,1.);
                size*=clear*clear*(3.-2.*clear);
                if(size<.002) continue;
            }
            bodies.push_back({b.p,b.v,size,b.mass,material,int(b.id)});
        }
    }
}
void World::scene(int id){
    current=(id%8+8)%8;
    locked=-1; reset=true; particles=0; paused=false;rate=1;tour=-1;
    if(current!=1&&current!=2)sandbox.reset(current);
    refresh();
    double angle=current==1?.58:current==2?.34:current==3?.54:.64;
    orientation=Rotation::axis(X,-angle);
    distance=goal=current==1?5.5:current==2?36700:current==0?24.:current==3?23.:22.;
    locked=current==2?atlasId:(current<=1||current==3)?0:-1;
    pivot=find(locked)?find(locked)->p:Vec3{};
    pan=drift=anchorOffset=anchorVelocity={};
    yaw=pitch=roll=spin=0;
    eye=pivot+orientation.apply(Z)*distance;
}
void World::convert(int mode){
    double factor=mode==1?AU:1./AU;
    eye*=factor; pivot*=factor; pan*=factor; drift*=factor;
    anchorOffset*=factor; anchorVelocity*=factor; distance*=factor; goal*=factor;
    current=mode;reset=true;
    if(locked>=0&&locked<atlasId) locked=0;
    refresh();
}
void World::release(){
    if(locked>=0)drift+=anchorVelocity;
    locked=-1;anchorVelocity=anchorOffset={};
}
void World::flyTo(int key,double d){
    locked=key;
    refresh();
    const Entity* target=find(key);
    if(!target){release();return;}
    // Preserve the current pose at the start of an exponential dolly.
    distance=std::max(length(target->p-eye),target->radius*1.001);
    anchorOffset=eye-orientation.apply(Z)*distance-target->p;
    goal=d>0?d:std::max(target->radius*6.,1.e-14);
    drift=pan=anchorVelocity={};
    spin=0;
}
void World::pick(double x,double y){
    Vec3 dir=normalized(orientation.apply({(2*x-1)*aspect*fov,(1-2*y)*fov,-1}));
    int key=-1;
    double best=1e100;
    for(auto& b:bodies){
        if(current==0&&b.key==1&&sandbox.disruption>.86)continue;
        Vec3 q=b.p-eye;
        if(current==2&&b.type<20&&b.radius<length(q)*1.e-5&&b.key!=locked)continue;
        double t=dot(q,dir);
        if(t<=0)continue;
        double miss=length(cross(q,dir));
        double tol=std::max(b.radius,.018*fov*t);
        if(miss<tol){
            double score=miss<=b.radius?t-std::sqrt(std::max(0.,b.radius*b.radius-miss*miss)):
                         1.e15*(1+miss/t);
            if(score<best){best=score;key=b.key;}
        }
    }
    if(key<0&&(current==1||current==2)){
        int i=catalog.pickStar(eye/(current==1?AU:1.),dir,.003*fov,current==2&&length(eye)>1.e5);
        if(i>=0&&(current!=1||i<16000)){
            const auto& star=catalog.stars[i];
            Vec3 offset=Vec3{star.x,star.y,star.z}-eye/(current==1?AU:1.);
            if(star.size>=1.f || star.lum>=4.e-7*dot(offset,offset)) key=i+starId;
        }
    }
    if(key<0)release();
    else if(key==locked)goal=std::max(find(key)->radius*5.,1e-14);
    else flyTo(key,0);
}
void World::gesture(int kind,float x,float y){
    switch(kind){
    case 1:yaw-=x;pitch-=y;break;
    case 2:
        if(locked>=0)release();
        pan+=orientation.apply({-x,y,0})*(distance*2*fov);break;
    case 3:goal=std::clamp(goal*std::exp(-double(x)),1e-15,1.5e10);break;
    case 4:roll-=x;break;
    case 5:pick(x,y);break;
    case 6:grid=!grid;break;
    case 7:scene(current+int(x));break;
    case 8:paused=false;rate=std::clamp(rate*std::exp(double(x)),.01,current==1||current==2?1024.:3.);break;
    case 9:paused=!paused;break;
    case 10:{
        if(current==1){
            const int order[]={4,10,5,6,7,8,9,2,3,0};
            int type=order[++tour%10];
            for(auto& b:bodies)if(b.type==type){int k=b.key;flyTo(k,0);break;}
        }else if(current==2){
            const int order[]={0,5,6,1,2,3,4,7,8,9,10,11,12,13};
            int slot=++tour%16;
            if(slot<14){
                int i=order[slot];
                if(i<int(catalog.atlas.size()))flyTo(atlasId+i,i==0?catalog.atlas[i].radius*24.:0.);
            }else{
                auto planets=catalog.exoplanets(days);
                for(size_t i=0;i<planets.size();++i){
                    if(planets[i].name==(slot==14?"TRAPPIST-1 e":"Proxima Cen b")){
                        flyTo(exoId+int(i),0.);
                        break;
                    }
                }
            }
        }else scene(current);
        break;
    }
    case 11:spin+=x;break;
    case 12:scene(x>0?3:0);break;
    }
}
Frame World::step(double dt,int width,int height,int quality){
    dt=std::clamp(dt,0.,.1);
    aspect=double(std::max(width,1))/std::max(height,1);
    fov=.58/std::min(1.,aspect*1.8);
    elapsed+=dt;
    double sim=paused?0.:dt*rate;
    animation+=sim;
    if(current==1||current==2){
        days=std::clamp(days+sim*(current==1?.6:.06),-9497.,9130.);
    }else {
        double before=sandbox.time;
        sandbox.advance(sim);
        if(before>sandbox.time) reset=true;
    }
    refresh();
    const Vec3 oldBack=orientation.apply(Z);
    const double k=1.-std::exp(-dt*16.);
    auto ease=[k](double& angle){double a=k*angle;angle-=a;return a;};
    orientation=orientation*Rotation::axis(Y,ease(yaw))*Rotation::axis(X,ease(pitch))*Rotation::axis(Z,ease(roll));
    Vec3 back=orientation.apply(Z);
    auto* target=find(locked);
    if(!target&&locked>=0)release();
    if(target){
        anchorVelocity=target->v*((paused?0.:rate)*(current==1?.6:current==2?.06:1.));
        if(dt>0.)anchorVelocity+=(back-oldBack)*(distance/dt);
        goal=std::max(goal,target->radius*1.0001);
    }
    double before=distance;
    // A log-space transition keeps details stable at both AU and parsec scales.
    double delta=std::clamp(std::log(goal/distance)*k,-dt*12.,dt*12.);
    distance*=std::exp(delta);
    if(target){
        anchorOffset*=std::exp(-dt*24.);
        pivot=target->p+anchorOffset;
        eye=pivot+back*distance;
    }else{
        eye+=pan*k+drift*dt+back*(distance-before);
        pan*=1-k;drift*=std::exp(-dt*3.);
        pivot=eye-back*distance;
    }
    if(current==1&&length(eye)>2000.)convert(2);
    else if(current==2&&length(eye)<1200./AU&&locked<atlasId)convert(1);
    Frame f{};
    put(f.eye,eye,fov);put(f.right,orientation.apply(X));put(f.up,orientation.apply(Y));put(f.forward,-back);
    put(f.focus,pivot-eye,distance);
    put(f.screen,{double(width),double(height),current==1?days:current==2?animation:sandbox.time},
        current==1?sim*.6:sim);
    if(!particles||reset||current==1||current==2)particles=quality==0?10000:quality==1?16384:32768;
    f.counts[0]=particles;
    f.counts[1]=current==1?std::min<size_t>(catalog.gaiaCount,16000):current==2?
        (length(eye)>1.e5?catalog.stars.size():catalog.gaiaCount):0;
    f.counts[2]=grid;
    f.state[0]=current;f.state[1]=reset;f.state[2]=frameNumber++;f.state[3]=quality;
    reset=false;
    double apparent=0;
    auto append=[&](const Entity& b){
        if(f.counts[3]>=32)return;
        Vec3 q=b.p-eye;
        Object& o=f.obj[f.counts[3]++];
        put(o.pos,q,b.radius);
        double angle=0;
        if(current==1) {
            constexpr double period[]={1,25.38,58.65,-243.02,.99727,1.02596,.41354,.444,-.718,.671,27.32};
            angle=std::remainder(6.2831853*days/(b.type<=10?period[b.type]:1.)+(b.type==4?1.754:0.),6.2831853);
        }
        if(current==3)angle=std::remainder(sandbox.time*(b.key==0?.19:.67),6.2831853);
        if(current==1&&b.type==10){
            Vec3 earth=bodies[3].p-b.p;
            angle=std::atan2(-earth.z,earth.x);
        }
        put(o.info,{double(b.type),b.mass,angle+(b.key==locked?spin:0.)});
        if(current==2&&b.key==atlasId+1){o.info[2]+=.66f;o.info[3]=.22f;}
        if(current==2&&b.type==1)o.info[3]=float(b.kelvin);
        if(b.type==12 && length(b.light)>0.)put(o.vel,b.light,1.);
        else put(o.vel,b.v);
        if(b.type==1)apparent=std::max(apparent,b.radius/std::max(length(q),1e-20));
    };
    if(current!=2)for(auto& b:bodies)append(b);
    else {
        std::vector<std::pair<double,const Entity*>> visible;
        for(auto& b:bodies){
            Vec3 q=b.p-eye;
            double d=length(q);
            if(b.key==locked){append(b); continue;}
            if(dot(-back,q)<-b.radius)continue;
            if(b.radius<d*1e-5&&b.type<20)continue;
            if(std::abs(dot(q,orientation.apply(X)))>fov*aspect*d+b.radius*1.5 ||
               std::abs(dot(q,orientation.apply(Y)))>fov*d+b.radius*1.5)continue;
            visible.emplace_back(b.radius/std::max(1.e-20,d),&b);
        }
        std::sort(visible.begin(),visible.end(),[](auto a,auto b){return a.first>b.first;});
        for(auto& [size,b]:visible)append(*b);
    }
    expo+=(1.16/(1.+std::min(.75,apparent*1.3))-expo)*(1.-exp(-dt*2.2));
    put(f.params,{current==1||current==2?0.:sandbox.disruption,distance*(current==3?.044:.066),expo},elapsed);
    return f;
}
