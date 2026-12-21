#include "world.hpp"
#include "atelier/studio.hpp"
#include "rotation.hpp"
#include "nebula_catalog.hpp"
#include "cloud_population.hpp"
#include "shepherds.hpp"
#include "radiation.hpp"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace {
constexpr double tau=2.*std::numbers::pi;
double modelDay(int key,int kind,uint64_t system){
    // Synthetic rotation, stable per system and per body. No inferred measurements.
    uint64_t h=uint64_t(key)+system*0x9e3779b97f4a7c15ULL;
    h=(h^(h>>30))*0xbf58476d1ce4e5b9ULL;
    h^=h>>27;
    const double u=double(h%65536)/65536.;
    if(kind==1)return 4.+50.*u;
    return ((h>>19)%11==0?-1.:1.)*((kind>=6&&kind<=9)?.32+.52*u:.5+4.*u*u);
}
constexpr double AU=206264.80624709636;
constexpr int atlasId=1000, nebulaId=4000, exoId=5000, frontierId=20000, starId=100000;
constexpr Vec3 X{1,0,0},Y{0,1,0},Z{0,0,1};
Rotation toward(Vec3 n) {
    return Rotation::axis(Y,std::atan2(n.x,n.z))*Rotation::axis(X,-std::asin(std::clamp(n.y,-1.,1.)));
}
void put(float* dst,Vec3 v,double w=0) {
    dst[0]=float(v.x);dst[1]=float(v.y);dst[2]=float(v.z);dst[3]=float(w);
}
}
void World::load(Catalog::Reader reader) {
    catalog.load(reader);
    studioAssets=reader;
    places.load(reader);
    airfields.load(reader);
    // Conservative distance at which the entire Gaia prefix fails the
    // shader flux test. Triangle inequality covers every viewing direction.
    gaiaLimit=0.;
    for(size_t i=0;i<catalog.gaiaCount;++i){
        const Star& s=catalog.stars[i];
        double reach=length(Vec3{s.x,s.y,s.z})+sqrt(std::max(0.f,s.lum)/4.e-7);
        gaiaLimit=std::max(gaiaLimit,reach*1.001);
    }
    weatherMap=reader("weather.rgba");
    if(weatherMap.size()!=512*256*4)throw std::runtime_error("Invalid NOAA field");
    atlasDestination(0);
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
            auto all=catalog.solar(days);
            for(auto& d:all) add(d,i++,1.);
            for(auto& d:all) if(d.type>=6 && d.type<=9)
                for(auto& moon:shepherds(d,days))add(moon,i++,1.);
        } else {
            int i=atlasId;
            // Keep the legacy M42 slot reserved. Do not double-count Orion.
            for(auto& d:catalog.atlas){
                if(d.name!="M42")add(d,i,1.);
                ++i;
            }
            i=nebulaId;
            // Keep 4012 (generator) and 4013 (M87*) stable as the list grows.
            for(auto& d:nebulaCatalog){
                if(i==nebulaId+12)i+=2;
                add(d,i++,1.);
            }
            if(cloudIndex)add(cloudAt(cloudIndex),nebulaId+12,1.);
            // Persistent, spatially distributed gas complexes. Skip a duplicate
            // when its address is the one selected by the generator.
            static const auto population=[](){
                std::array<BodyData,32> clouds;
                for(unsigned j=0;j<clouds.size();++j)clouds[j]=cloudAt(7501+j);
                return clouds;
            }();
            for(unsigned j=0;j<population.size();++j)
                if(cloudIndex!=7501+j)add(population[j],nebulaId+20+int(j),1.);
            BodyData nucleus{};
            nucleus.p=catalog.atlas.at(7).p; // M87 centre, EHT 2019
            nucleus.type=0;
            nucleus.mass=6.5e9*1.98847e30;
            nucleus.radius=2.95325*6.5e9/3.0856775814913673e13;
            nucleus.origin=Provenance::Estimated;
            add(nucleus,nebulaId+13,1.);
            auto lightPlanet=[&](const BodyData& d,const BodyData& host){

                Vec3 toHost=host.p-d.p;
                double relRadius=host.radius*AU/.00465047;
                double luminosity=relRadius*relRadius*std::pow(host.kelvin/5772.,4);
                bodies.back().light=normalized(toHost);
                bodies.back().flux=radiation::flux(luminosity,toHost*AU);
            };
            i=exoId;
            for(auto& d:catalog.exoplanets(days)){
                add(d,i++,1.);
                lightPlanet(d,catalog.atlas[d.hostIndex]);
                auto& body=bodies.back();
                body.kelvin=radiation::equilibrium(body.flux,.25);
                // Radius-based material is an illustration, not a detection.
                if(body.radius*AU>.00017)body.type=body.kelvin>300.?6:8;
                else if(body.kelvin>330.||body.kelvin<175.)body.type=14;
            }
            if(generated){
                auto system=frontier.system(days);
                i=frontierId;
                for(auto& d:system){
                    add(d,i++,1.);
                    if(d.type!=1)lightPlanet(d,system[d.hostIndex]);
                }
            }
            bodies.push_back({{},{},.00465047/AU,1,1,0});
            if(window.active){
                for(auto& b:bodies)if(b.key<frontierId)b.p-=window.site.p;
            }
        }
        if(locked>=starId && size_t(locked-starId)<catalog.stars.size()){
            auto& s=catalog.stars[locked-starId];
            double scale=current==1?AU:1.;
            bodies.push_back({Vec3{s.x,s.y,s.z}*scale,{},std::max(double(s.size),1e-9)*scale,
                              1,s.size>=.9?20:1,locked});
        }
    }else if(current==21){
        const Vec3 sun=normalized(Vec3{.86,.40,.21});
        bodies.push_back({{}, {}, 1.,1.,giant,0,0,sun,.76});
        // Reserve slot 1 even after ablation so the GPU can advect the trail.
        bodies.push_back({entry.position,entry.velocity,entry.radius,2.e-9*entry.remaining,11,1,0,sun,1.5});
    }else if(current>=19){
        bodies.push_back({{}, {}, envelope.radius(),envelope.mass()/Envelope::solar,
                          current==20?1:6,0,envelope.kelvin(),normalized(Vec3{-.6,.55,.6}),1.6});
    }else if(current==13||multiple()){
        const auto& source=current==13?aggregate.bodies:binaries.bodies;
        for(size_t i=0;i<source.size();++i){
            auto& b=source[i];
            double parameter=current==13?aggregate.irregularity(b):binaries.temperature(int(i));
            bodies.push_back({b.p,b.v,b.radius,b.mass,b.type,b.id,parameter});
            if(current==13){
                bodies.back().light=normalized(Vec3{-.5,.68,.59});
                bodies.back().flux=1.9;
            }
        }
    }else{
        for(auto& b:sandbox.bodies){
            // The unbound gas of stellar explosions is drawn as a volume and
            // tracers. Do not turn the coarse mass samples into rocky planets.
            if((current==9||current==4)&&sandbox.eventTime>=0&&b.type==2)continue;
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
#include "journey.inl"

void World::scene(int id){
    if(window.active&&current!=2){
        auto slot=encounters.find(window.site.seed);
        if(slot!=encounters.end())slot->second.exchange(sandbox,binaries,aggregate,entry,envelope);
    }
    coastalLanding=false;
    trackingEarth=false;
    window={};approaching=false;sites.clear();fieldKey=-1;
    atlasFlight=false;
    lunarView=solarCycle=false;
    district={};
    sky={};
    int next=(id%22+22)%22;
    if((current==1||current==2)&&next!=1&&next!=2)
        saved={current,locked,tour,event,eye,pivot,drift,pan,anchorOffset,anchorVelocity,orientation,
               distance,goal,days,animation,rate,spin,paused,generated,address,horizon,archive,biosphere,region,skyStep,regionTime,azimuth,elevation,range};
    current=next;
    event=biosphere=impactMaterial=region=skyStep=0; generated=horizon=archive=false;
    regionTime=azimuth=elevation=0;range=1;
    climate=0;
    locked=-1; reset=true; particles=0; paused=false;rate=1;tour=-1;
    if(current==21)entry.reset(giant,approach);
    else if(current==13)aggregate.reset();
    else if(multiple())binaries.reset(current);
    else if(current>=19)envelope.reset(current==20);
    else if(current!=1&&current!=2)sandbox.reset(current);
    sandbox.continueAfterImpact=collisionMode();
    refresh();
    double angle=current==1?.58:current==2?.34:current==3?.54:.64;
    if(collisionMode()||current==10)angle=.24;
    orientation=Rotation::axis(X,-angle);
    distance=goal=current==1?5.5:current==2?36700:current==0?24.:current==3?23.:22.;
    locked=current==2?atlasId:(current<=1||current==3)?0:-1;
    if(collisionMode()||current==10){
        locked=1;distance=goal=current==10?5.2:(current==6?12.4:current==11?6.8:9.0);
    }
    if(current==9)locked=0;
    if(current>=13){
        distance=goal=current==13?16.:current>=19?11.5:current==17?18.:current==15?15.:12.5;
        if(current>=19)locked=0;
        orientation=Rotation::axis(X,current==15?-.32:current>=19?-.33:-.46);
    }
    if(current==21){distance=goal=3.85;orientation={};}
    pivot=find(locked)?find(locked)->p:Vec3{};
    pan=drift=anchorOffset=anchorVelocity={};
    yaw=pitch=roll=spin=ringTurn=0;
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
    ringTurn=0;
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
        if(current==21&&b.key==1&&(entry.remaining<.001||length(entry.position)<.97))continue;
        if(current==0&&b.key==1&&sandbox.disruption>.86)continue;
        Vec3 q=b.p-eye;
        if(current==2&&b.type<20&&b.radius<length(q)*1.e-5&&b.key!=locked&&!(window.active&&b.key>=frontierId))continue;
        double t=dot(q,dir);
        if(t<=0)continue;
        // Unresolved catalogue volumes must not win a tap across empty space.
        if(b.type>=20&&b.type<30&&length(q)<b.radius)continue;
        if(b.type>=30&&b.type<=43&&b.radius<t*1.e-6)continue;
        double miss=length(cross(q,dir));
        double tol=std::max(b.radius,.018*fov*t);
        if(miss<tol){
            double score=miss<=b.radius?t-std::sqrt(std::max(0.,b.radius*b.radius-miss*miss)):
                         1.e15*(1+miss/t);
            if(score<best){best=score;key=b.key;}
        }
    }
    if(locked>=0&&key==locked&&find(key)->type>=20&&length(find(key)->p-eye)<find(key)->radius)
        key=-1;
    // Keep the precise centre of an unresolved volume available for
    // re-anchoring. Its stars become selectable during the approach.
    bool volumeTap=key>=0&&find(key)->type>=20;
    bool central=volumeTap&&length(cross(normalized(find(key)->p-eye),dir))<.009*fov;
    if((key<0||(volumeTap&&!central))&&selectSite(dir,.033*fov))return;
    if(key<0&&(current==1||current==2)&&!window.active){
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
void World::settle(){
    const Entity* b=find(locked);
    if(!b)return;
    if(b->type!=1 && b->type<20 && b->type!=0){
        Vec3 light=current==1?normalized(-b->p):b->light;
        if(length(light)>.5)orientation=toward(light)*Rotation::axis(Y,.58)*Rotation::axis(X,-.21);
    }
    pivot=b->p;
    distance=goal;
    anchorOffset=anchorVelocity=pan=drift={};
    yaw=pitch=roll=ringTurn=0;
    eye=pivot+orientation.apply(Z)*distance;
    reset=true;
}
void World::openSky(int profile,int destination){
    sky={};
    reset=true;
    if(profile<=0)return;
    if(destination==-1)gesture(17,1);
    else if(destination>=3&&destination<=9)gesture(15,float(destination));
    const Entity* b=find(locked);
    // Worlds without an atmosphere keep their vacuum horizon. The menu
    // explains that the sky studies open on Earth in this case.
    bool solar=current==1&&b&&b->type>=3&&b->type<=9;
    bool extrasolar=current==2&&b&&locked>=exoId&&locked<starId&&b->type!=1&&b->type!=13;
    if(!solar&&!extrasolar){
        gesture(15,4);
        b=find(locked);
    }
    if(!b)return;
    if(horizon||region||event||archive){
        const int slot=current==1?b->type:0;
        if(slot)gesture(15,float(slot));
        else gesture(25);
        b=find(locked);
        if(!b)return;
    }
    sky.profile=std::clamp(profile,1,10);
    sky.kind=extrasolar && (b->type<6||b->type>9)?14:b->type;
    sky.flux=current==1?radiation::flux(1.,b->p):b->flux;
    sky.seed=sky.kind==4?0.:1.+double((uint64_t(locked)*2654435761ULL+
        (generated?address*2246822519ULL:0))%65521)/4096.;
    constexpr double elevation[]={0.,.126,.226,.365,.18,.348,.075,.49,.29,-.073,-.026};
    sky.view=Rotation::axis(X,elevation[sky.profile]);
}

Frame World::skyFrame(double dt,double sim,int width,int height,int quality){
    auto& s=sky;
    double k=1.-std::exp(-dt*16.);
    auto step=[k](double& v){double change=k*v;v-=change;return change;};
    s.view=s.view*Rotation::axis(Y,step(s.yaw))*Rotation::axis(X,step(s.pitch))*Rotation::axis(Z,step(s.roll));
    s.position+=s.pan*k;
    s.pan*=1.-k;
    s.magnification+=(s.desired-s.magnification)*k;
    s.time+=sim;
    // Equatorial reference for the preset local time. A model day is
    // accelerated. The body's spin changes the direction and rate of travel.
    constexpr double angle[]={0.,-2.,-6.,3.,24.,48.,-2.,5.,1.,-19.,-24.};
    constexpr double bearing[]={0.,0.,.42,-.349,.314,1.047,.9,-1.21,-.77,.5,.4};
    double day=current==1?rotation::solarDay(locked):modelDay(locked,s.kind,generated?address:0);
    double a=angle[s.profile]*.01745329251994;
    double az=bearing[s.profile];
    s.orbit+=sim*(solarCycle?std::copysign(tau/60.,day):.00066/day);
    double phase=std::remainder(s.orbit,tau);
    a+=s.profile==5?phase:-phase;
    Vec3 sun{sin(az)*cos(a),sin(a),-cos(az)*cos(a)};
    Frame f{};
    put(f.sky,{double(s.profile),double(s.kind),s.seed},s.time);
    put(f.skySun,sun,s.flux);
    // Illustrative sky, independent of the atlas date. The Moon crosses
    // the local sky a little slower than the Sun.
    Vec3 moon=Rotation::axis({cos(az),0.,sin(az)},-s.orbit*(1.-1./29.53059))
        .apply(normalized({.06,.49,-.87}));
    put(f.geoView,moon);
    put(f.eye,s.position,(.64/std::max(1.,aspect*.78))/s.magnification);
    put(f.right,s.view.apply(X));put(f.up,s.view.apply(Y));put(f.forward,s.view.apply(-Z));
    put(f.screen,{double(width),double(height),s.time},sim);
    put(f.params,{0.,0.,.81},elapsed);
    f.eventData[3]=float(night);
    f.state[0]=current;f.state[1]=reset;f.state[2]=frameNumber++;f.state[3]=quality;
    reset=false;
    return f;
}
#include "city_view.inl"
void World::gesture(int kind,float x,float y){
    if(kind==35){
        if(studio&&studio->active)studio->choose(8,0);
        if(!district.mesh||district.mesh->key<=0||district.mesh->key>=100000)openCity(5);
        if(district.atInterior&&district.walking&&!district.party.active){
            Vec3 back=(Rotation::axis(Y,district.bearing)*Rotation::axis(X,district.tilt)).apply(Z);
            Vec3 start=district.focus+back*district.distance;
            district.party.enter(*district.mesh,start);
            auto& partner=district.party.partner.feet;
            partner=start-back*1.4;
            partner.y=district.mesh->footHeight(partner.x,partner.z);
            district.tilt=-.14;
            return;
        }
        openCity(-1);
        if(district.walking){
            district.party.enter(*district.mesh,{3.65,0,15});
            district.tilt=-.18;
        }
        return;
    }
    if(kind==36||kind==37){
        auto& cast=district.party;
        if(!cast.active)return;
        if(kind==36){
            cast.dx=std::clamp(double(x),-1.,1.);
            cast.dz=std::clamp(double(y),-1.,1.);
        }else if(x==-1)cast.command(cast.luna.crouched?paper::up:paper::down,false);
        else if(x==-2)cast.command(cast.luna.crouched?paper::low:paper::high,false);
        else cast.command(int(x),y>0);
        return;
    }
    if(kind==34){
        if(!studio)studio=std::make_shared<atelier::Studio>();
        if(int(x)==1&&int(y)==2&&!studio->ellen){
            auto model=std::make_unique<atelier::Ellen>(studioAssets("ellen.bin"));
            model->dress(studioAssets("looks.bin"));
            studio->ellen=std::move(model);
        }
        if(int(x)==1&&(int(y)==3||int(y)==4)){
            auto figure=std::make_unique<atelier::LowPoly>();
            figure->load(studioAssets(int(y)==4?"sol.bin":"luna.bin"),int(y)==4);
            studio->low=std::move(figure);
        }
        studio->choose(int(x),int(y));
        if(!studio->active){atlasDestination(0);reset=true;}
        return;
    }
    if(studio&&studio->active){
        if(kind!=33){studio->control(kind,x,y);return;}
        studio->choose(8,0);
    }
    if(kind==2||kind==5||kind==22||(kind==3&&x<0))approaching=false;
    if(kind==33){atlasDestination(int(x));return;}
    if(kind==1||kind==2||kind==5||kind==11||kind==22)trackingEarth=false;
    if(kind==3&&coastalLanding&&x<0&&range*std::exp(-double(x))>1.32){
        const auto view=coastalPose;const double longitude=spin;const bool hold=paused;
        gesture(15,4);spin=longitude;orientation=view;paused=hold;
        const auto earth=find(3);
        pivot=earth->p;
        distance=earth->radius*1.001;
        goal=earth->radius*(1.+.012*std::exp(std::min(8.,-double(x))));
        eye=pivot+orientation.apply(Z)*distance;return;
    }
    if(kind==31){
        if(x==2){
            gesture(15,10);
            lunarView=true;
            lunarZoom=lunarGoal=1.;
        }else{
            solarCycle=x==1;
            if(district.mesh){district.paused=false;district.speed=1.;}
            else if(sky.profile){sky.paused=false;sky.rate=1.;}
            else {paused=false;rate=1.;}
        }
        return;
    }
    if(lunarView){
        if(kind==3){lunarGoal=std::clamp(lunarGoal*std::exp(double(x)),.5,8.);return;}
        if(kind==1||kind==2||kind==4||kind==5||kind==10||kind==11||kind==22||kind==25){
            lunarView=false;
            if(auto* moon=find(9))distance=goal=moon->radius*3.4/lunarZoom;
            reset=true;
        }
    }
    if(kind==30){openCity(int(x));return;}
    if(kind==32){changeWeather(int(x));return;}
    if(district.mesh){
        auto& v=district;
        if(v.party.active){
            if(kind==3){
                double next=v.party.range*std::exp(-double(x));
                if(next<6.8){v.party.range=std::max(2.05,next);return;}
                v.party={};
            }else if(kind==2||kind==4)return;
        }
        switch(kind){
        case 1:
            if(v.landing&&v.altitude>2000.){v.lateral-=x;return;}
            v.turn-=x;v.pitch-=y;return;
        case 2:{
            Vec3 delta=Rotation::axis(Y,v.bearing).apply({-x,0.,y})*std::max(7.,v.distance*1.5);
            v.offset+=delta;
            return;
        }
        case 3:
            if(v.landing){
                v.requested=std::clamp(v.requested*std::exp(-3.*double(x)),1.85,5.e7);
            }else if(v.orbit){
                v.desired=std::clamp(v.desired*std::exp(-double(x)),.4,5.e7);
                if(v.desired>v.mesh->radius*2.5&&v.location.located){
                    v.landing=true;v.altitude=v.distance;v.requested=v.desired;
                    v.lateral=v.bearing;v.turn=v.pitch=v.bank=0.;
                }
            }
            else if(x<0&&v.location.located){
                auto view=Rotation::axis(Y,v.bearing)*Rotation::axis(X,v.tilt)*Rotation::axis(Z,v.roll);
                auto pos=v.focus+view.apply(Z)*v.distance;
                v.altitude=std::max(1.85,pos.y-v.mesh->ground(pos.x,pos.z));
                v.requested=std::clamp(v.altitude*std::exp(-3.*x),1.85,5.e7);
                v.lateral=v.bearing-.085;v.zoomRate=3.4;
                v.landing=true;v.walking=false;
                v.turn=v.pitch=v.roll=v.bank=0;v.offset={};
            }else v.offset+=Rotation::axis(Y,v.bearing).apply(-Z)*(6.*x);
            return;
        case 4:v.bank-=x;return;
        case 5:case 22:case 25:openCity(0);return;
        case 8:v.paused=false;v.speed=std::clamp(v.speed*std::exp(double(x)),.02,256.);return;
        case 9:v.paused=!v.paused;return;
        case 11:v.turn+=x;return;
        case 13:break;
        default:district={};reset=true;break;
        }
    }
    if(kind==29){openSky(int(x),int(y));return;}
    if(sky.profile){
        switch(kind){
        case 1:sky.yaw-=x;sky.pitch-=y;return;
        case 2:{
            Vec3 shift=sky.view.apply({-x,0.,y})*.16;
            shift.y=0;sky.pan+=shift;return;
        }
        case 3:sky.desired=std::clamp(sky.desired*std::exp(double(x)),.62,7.);return;
        case 4:sky.roll-=x;return;
        case 11:sky.yaw+=x;return;
        case 5:case 22:case 25:sky={};reset=true;return;
        case 8:sky.paused=false;sky.rate=std::clamp(sky.rate*std::exp(double(x)),.01,1024.);return;
        case 9:sky.paused=!sky.paused;return;
        case 6:case 13:break;
        default:sky={};reset=true;break;
        }
    }
    if(region){
        if(kind==1||kind==2||kind==4||kind==11){
            azimuth+=kind==11?x:-x;
            elevation=std::clamp(elevation-y,-1.35,1.35);return;
        }
        if(kind==3&&hydraulic()){range=std::clamp(range*std::exp(-double(x)),.1,2.3);return;}
        if(kind==10){gesture(27,float(region));return;}
        if(kind==5||kind==22||kind==21||kind==24||kind==25||kind==26)gesture(15,4);
    }
    if(kind==1||kind==2||kind==4||kind==5||kind==10||kind==11||kind==22)event=0;
    if(kind==2||kind==5||kind==10||kind==21||kind==22||kind==24)horizon=false;
    if(kind==10||kind==20||kind==21||kind==24||kind==25)archive=false;
    if(skyStep==6&&(kind==2||kind==5||kind==10||kind==22))skyStep=0;
    switch(kind){
    case 1:yaw-=x;pitch-=y;break;
    case 2:
        if(locked>=0)release();
        pan+=orientation.apply({-x,y,0})*(distance*2*fov);break;
    case 3:
        if(atlasFlight&&locked<0&&skyStep!=6&&(!window.active||x>0)&&!region&&!approaching){
            // True free flight has no fixed pivot to run into. A pinch moves
            // along the sightline. Re-evaluate the step length on each input.
            Vec3 ray=orientation.apply(-Z);
            if(x>0&&selectSite(ray,.026*fov))break;
            // Retain a local scale while moving beyond the old focal point.
            double unit=std::max(distance,1.e-13);
            for(const auto& body:bodies){
                double d=length(body.p-eye);
                if(body.type<20)unit=std::min(unit,std::max(.025*body.radius,d-body.radius));
            }
            pan+=ray*(unit*std::clamp(double(x),-2.,.85));
            break;
        }
        if(window.active&&current==2&&locked==frontierId&&x>0&&goal*exp(-x)<1.8/AU){
            int planet=frontierId+frontier.firstPlanet();
            flyTo(planet,find(planet)->radius*4.5);break;
        }
        if(current==1&&locked==3&&!archive&&!region&&!event&&!horizon&&x>0&&
           goal*std::exp(-double(x))<find(3)->radius*1.025){
            enterEarth(x);break;
        }
        if(skyStep==6)goal=std::clamp(goal*std::exp(4.2*double(x)),5.e4,1.4e10);
        else goal=std::clamp(goal*std::exp(-double(x)),1e-15,1.5e10);
        break;
    case 4:roll-=x;break;
    case 5:pick(x,y);break;
    case 6:grid=!grid;break;
    case 7:{
        // Keep the original route to the first five experiments intact.
        constexpr int order[]={0,1,2,3,4,5,21,20,19,18,17,16,15,14,13,12,11,6,7,8,9,10};
        int j=0;
        while(order[j]!=current)++j;
        int next=order[(j+(x>0?1:21))%22];
        if(next==21){giant=6;approach=1.;}
        scene(next);
        break;
    }
    case 8:paused=false;rate=std::clamp(rate*std::exp(double(x)),.01,current==1||current==2?1024.:3.);break;
    case 9:paused=!paused;break;
    case 10:{
        if(current==21){
            approach=std::clamp(1.+double(x)*.35,.8,1.3);
            scene(21);
        }else if((current==0||current==19)&&x<-.37){
            giant=6;approach=1.;scene(21);
        }else if(current==1){
            // A right-side three-finger tap descends just above the near ring.
            const auto* host=find(locked);
            if(x<-.37&&host&&host->type>=6&&host->type<=9){
                giant=host->type;approach=1.;scene(21);break;
            }
            if(x>.37&&host&&host->type>=6&&host->type<=9){
                constexpr Vec3 poles[]={{-.01460214,.99925182,.03581310},{.08547883,.88251972,-.46244168},
                    {.21199958,-.13436320,-.96798900},{.35588326,.88273130,.30681030}};
                constexpr double band[]={1.81,1.88,1.79,2.17};
                Vec3 pole=normalized(poles[host->type-6]),old=orientation.apply(Z);
                Vec3 side=old-pole*dot(old,pole);
                if(length(side)<.001)side=cross(pole,X);
                Vec3 aim=normalized(normalized(side)+pole*std::copysign(.045,dot(old,pole)));
                ringAxis=normalized(cross(old,aim));
                ringTurn=std::acos(std::clamp(dot(old,aim),-1.,1.));
                pitch=yaw=roll=0;
                goal=host->radius*band[host->type-6];
                break;
            }
            const int order[]={4,10,5,6,7,8,9,2,3,0};
            int type=order[++tour%10];
            for(auto& b:bodies)if(b.type==type){int k=b.key;
                if(type==7)pitch-=.50;
                flyTo(k,type>=6&&type<=9?b.radius*8.4:0.);break;}
        }else if(current==2){
            const int order[]={0,5,6,1,2,3,4,7,8,9,10,11,12,13};
            int slot=++tour%16;
            if(slot<14){
                int i=order[slot];
                if(i<int(catalog.atlas.size())){
                    if(i==5){
                        flyTo(nebulaId+6,1.95*nebulaCatalog[6].radius);
                        orientation=toward(-normalized(nebulaCatalog[6].p));
                    }else flyTo(atlasId+i,i==0?catalog.atlas[i].radius*24.:0.);
                }
            }else{
                auto planets=catalog.exoplanets(days);
                for(size_t i=0;i<planets.size();++i){
                    if(planets[i].name==(slot==14?"TRAPPIST-1 e":"Proxima Cen b")){
                        flyTo(exoId+int(i),0.);
                        break;
                    }
                }
            }
        }else{
            scene(current);
            if(collisionMode()&&x!=0){
                sandbox.setImpactSpeed(std::clamp(1.+double(x)*.3,.8,1.3));
                refresh();
            }
        }
        break;
    }
    case 11:spin+=x;break;
    case 12:scene(x>0?3:0);break;
    case 13:nightTarget=x>.5?1.:0.;break;
    case 14:encounterDestination((int(x)%22+22)%22);break;
    case 15:{
        scene(1);atlasFlight=true;
        int slot=std::clamp(int(x),1,14);
        int key=slot==14?10:slot>=11?slot:slot-1;
        const Entity* b=find(key);
        if(b)flyTo(key,b->radius*(slot>=6&&slot<=9?8.4:4.2));
        settle();
        break;
    }
    case 16:
        scene(2);atlasFlight=true; tour=std::clamp(int(x),0,15)-1; gesture(10); settle();break;
    case 28:{
        scene(2);atlasFlight=true;
        int id=std::clamp(int(x),1,15)-1;
        if(id==12)cloudIndex=cloudIndex%9999+1;
        constexpr double framing[]={2.36,3.28,2.82,2.88,3.20,2.,1.95,1.95,1.95,1.95,1.95,1.95,1.95,24.,2.};
        refresh();
        const auto* object=find(nebulaId+id);
        if(!object)break;
        // Lock the initial sight line to the Solar System.
        orientation=toward(-normalized(object->p));
        flyTo(nebulaId+id,framing[id]*object->radius);
        settle();
        break;
    }
    case 17:{
        int previous=generated?locked-frontierId:-1;
        scene(2);
        generated=true;
        if(x>0)++address;
        if(x<0)--address;
        frontier.select(static_cast<int64_t>(address));
        auto system=frontier.system(days);
        int index=frontier.firstPlanet();
        if(x==0&&previous>=index&&previous+1<int(system.size()))index=previous+1;
        flyTo(frontierId+index,system[index].radius*4.2);
        settle();break;
    }
    case 18:{
        if(current!=1&&current!=2){scene(current);break;}
        auto* b=find(locked);
        int type=b?b->type:20;
        if(type>=6&&type<=9){giant=type;approach=1.;scene(21);}
        else {
            scene(type==0?0:type==1?14:type==20?7:type==32?0:type==33?4:type>=21?3:8);
            if(current==8)impactMaterial=type>=15?13:type;
        }
        break;
    }
    case 19:{
        if(!saved.mode){scene(2);break;}
        auto a=saved;
        scene(a.mode);
        days=a.days;animation=a.animation;rate=a.rate;paused=a.paused;spin=a.spin;
        region=a.region;skyStep=a.skyStep;regionTime=a.regionTime;
        azimuth=a.azimuth;elevation=a.elevation;range=a.range;
        generated=a.generated;horizon=a.horizon;archive=a.archive;biosphere=a.biosphere;address=a.address;frontier.select(static_cast<int64_t>(address));
        locked=a.key;tour=a.tour;event=a.event;orientation=a.orientation;
        distance=a.distance;goal=a.goal;eye=a.eye;pivot=a.pivot;
        drift=a.drift;pan=a.pan;anchorOffset=a.offset;anchorVelocity=a.velocity;
        refresh();break;
    }
    case 20:weather=!weather;break;
    case 21:{
        if(current!=1||locked!=3)gesture(15,4);
        event=event%4+1;biosphere=0;
        weather=true;paused=false;rate=1.;
        // Bring the selected longitude into daylight by advancing the
        // ephemeris by at most one rotation. Keep the camera body-fixed.
        constexpr double longitude[]={0.,-.94248,-1.0472,-1.70344,.2618};
        auto earth=find(3);
        if(!earth)break;
        auto sun=Rotation::axis(X,.4091).apply(-earth->p);
        double phase=std::atan2(-sun.z,sun.x)-longitude[event]-1.754-.46;
        days=std::clamp(days+std::remainder(phase*.99727/6.2831853-days,.99727),-9497.,9130.);
        constexpr double heights[]={0.,.23,.019,.005,.008};
        goal=earth->radius*(1.+heights[event]);settle();
        break;
    }
    case 22:release();break;
    case 23:{
        scene(2);skyStep=std::clamp(int(x),1,6);
        constexpr Vec3 axes[]={{},{-.77,.56,.29},{.11,.53,.84},{.34,.47,.82},{-.54,.19,.82},{-.54,.19,.82},{-.77,.56,.29}};
        constexpr double ranges[]={0,50000,1.48e6,5.2e7,2.1e9,1.40e10,50000};
        orientation=toward(normalized(axes[skyStep]));
        release();drift={};pivot={};
        if(skyStep==1||skyStep==6)pivot=catalog.atlas.at(0).p;
        if(skyStep==2)pivot=(catalog.atlas.at(0).p+catalog.atlas.at(1).p)*.5;
        if(skyStep==3)pivot=catalog.atlas.at(7).p;
        distance=goal=ranges[skyStep];
        eye=pivot+orientation.apply(Z)*distance;break;
    }
    case 24:
        if(current!=1||locked!=3||event||region)gesture(15,4);
        biosphere=biosphere==int(x)?0:int(x);reset=true;break;
    case 25:{
        const Entity* b=find(locked);
        if(!b||(current!=1&&current!=2)||b->type<2||b->type>=15||
           (b->type>=6&&b->type<=9)||(current==1&&locked>=12)){
            gesture(15,4);b=find(3);
        }
        if(!b)break;
        horizon=!horizon;event=biosphere=0;
        double altitude=b->type==4?.0013:b->type==5?.005:.004;
        goal=distance=b->radius*(horizon?1.+altitude:4.2);
        drift=anchorOffset=pan={};
        reset=true;
        break;
    }
    case 26:{
        if(archive){archive=false;paused=false;break;}
        days=-652.; // 2024-03-20 relative to the JPL epoch
        gesture(15,4);archive=true;weather=true;
        break;
    }
    case 27:{
        gesture(15,4);
        region=std::clamp(int(x),1,12);
        auto site=geography::sites[region];
        if(hydraulic()){
            if(!gridData)gridData=std::make_unique<WaterGrid>();
            land.reset(region);
            float m[4];geography::meteorology(weatherMap,site,m);
            land.wind(m[1],m[2]);break;
        }
        const Entity* earth=find(3);
        auto sun=Rotation::axis(X,.4091).apply(-earth->p);
        double lightAngle=region==6?1.47:region==11||region==12?.98:.56;
        double phase=std::atan2(-sun.z,sun.x)-site.lon*geography::radians-1.754-lightAngle;
        days=std::clamp(days+std::remainder(phase*.99727/6.2831853-days,.99727),-9497.,9130.);
        goal=earth->radius*(region==10?4.2:1.+site.height/6371000.);
        settle();break;
    }
    }
}
Frame World::step(double dt,int width,int height,int quality){
    dt=std::clamp(dt,0.,.1);
    aspect=double(std::max(width,1))/std::max(height,1);
    if(studio&&studio->active)return studio->step(dt,aspect);
    fov=.58/std::min(1.,aspect*1.8);
    elapsed+=dt;
    night+=(nightTarget-night)*(-std::expm1(-dt*11.));
    double sim=paused?0.:dt*rate;
    civicTime+=district.mesh?(district.paused?0.:dt*district.speed):sim;
    if(district.mesh)return cityFrame(dt,width,height,quality);
    if(sky.profile)return skyFrame(dt,sky.paused?0.:dt*sky.rate,width,height,quality);
    animation+=sim;
    if(region){
        double elapsedGeo=std::min(.1,sim)*(region==3||region==4?1.5:1.);
        if(!hydraulic())elapsedGeo=std::min(2.,sim);
        regionTime+=elapsedGeo;
        if(hydraulic())land.advance(elapsedGeo);
    }
    if(current==1||current==2){
        solarRate=current==1?.6:.06;
        if(current==1)for(auto& b:bodies)if(b.type>=6&&b.type<=9){
            double far=std::clamp((length(eye-b.p)/b.radius-15.)/25.,0.,1.);
            solarRate=std::min(solarRate,.6*far+(1.-far)*(180./86400.));
        }
        if(event||horizon||(atlasFlight&&current==1&&locked==3&&distance<.005))solarRate=.002;
        if(solarCycle&&current==1&&locked>=0&&locked<19)solarRate=std::abs(rotation::solarDay(locked))/60.;
        if(solarCycle&&current==2&&locked>=exoId&&locked<starId&&find(locked))
            solarRate=std::abs(modelDay(locked,find(locked)->type,generated?address:0))/60.;
        if(archive)solarRate=.1;
        if(region)solarRate=0.;
        double previousDay=days;
        days=std::clamp(days+sim*solarRate,-9497.,9130.);
        if(distance>.005)trackingEarth=false;
        if(trackingEarth&&current==1&&locked==3&&distance<.00045){
            const double turn=rotation::angle(3,days)-rotation::angle(3,previousDay);
            orientation=Rotation::axis(Rotation::axis(X,-.4091).apply(Y),turn)*orientation;
        }else if(horizon&&current==1&&locked>=0&&locked<19){
            double turn=tau*(days-previousDay)/rotation::period(locked);
            orientation=Rotation::axis(normalized(rotation::pole(locked)),turn)*orientation;
        }else if(horizon&&current==2&&locked>=exoId&&locked<starId&&find(locked)){
            double turn=tau*(days-previousDay)/modelDay(locked,find(locked)->type,generated?address:0);
            orientation=Rotation::axis(Y,turn)*orientation;
        }
        if(archive&&days>=-649.){days=-649.;paused=true;}
    }else if(current==13)aggregate.advance(sim);
    else if(multiple())binaries.advance(sim);
    else if(current==21){
        double old=entry.time;
        entry.advance(sim);
        if(old>entry.time)reset=true;
    }else if(current>=19){
        double old=envelope.time;
        envelope.advance(sim);
        if(old>envelope.time)reset=true;
    }
    else {
        double before=sandbox.time;
        sandbox.advance(sim);
        if(before>sandbox.time&&current!=10){reset=true;climate=0;}
    }
    refresh();
    const Vec3 oldBack=orientation.apply(Z);
    const double k=1.-std::exp(-dt*16.);
    auto ease=[k](double& angle){double a=k*angle;angle-=a;return a;};
    orientation=orientation*Rotation::axis(Y,ease(yaw))*Rotation::axis(X,ease(pitch))*Rotation::axis(Z,ease(roll));
    if(ringTurn>1.e-8)orientation=Rotation::axis(ringAxis,ease(ringTurn))*orientation;
    if(event&&current==1&&locked==3){
        constexpr Vec3 locations[]={{},{.555761875,.325568154,.764940596},{.499314767,-.052335956,.864838546},
                                     {-.10780586,.579281172,.807967338},{.763762155,.61223108,-.204549445}};
        orientation=Rotation::axis(X,-.4091)*Rotation::axis(Y,rotation::angle(3,days)+spin)*toward(locations[event]);
    }
    // Offset the observer south of the vent, then incline the optical
    // axis independently of the radial orbit to see the plume in profile.
    if(lunarView&&current==1&&locked==9){
        const auto& earth=bodies[3];
        const auto& moon=bodies[9];
        Vec3 line=earth.p-moon.p;
        orientation=toward(normalized(line));
        // Telescope above the limb haze, following the sublunar point.
        distance=goal=length(line)-1.10*earth.radius;
        anchorOffset={};
        lunarZoom+=(lunarGoal-lunarZoom)*k;
        fov=1.36*moon.radius/(distance*std::min(1.,aspect)*lunarZoom);
    }
    Rotation camera=orientation;
    if(event>=3&&current==1&&locked==3){
        const double r=distance/find(3)->radius;
        const double angle=.77*std::clamp((r-1.)/.001,0.,1.);
        const double offset=std::asin(std::clamp(r*std::sin(angle),0.,1.))-angle;
        orientation=orientation*Rotation::axis(X,offset);
        camera=orientation*Rotation::axis(X,angle);
    }
    if(horizon){
        if(const Entity* ground=find(locked)){
            double angle=std::asin(std::min(1.,ground->radius/distance));
            camera=orientation*Rotation::axis(X,std::max(0.,angle-.14));
        }
    }
    if(region&&current==1&&locked==3){
        auto site=geography::sites[region];
        auto axis=geography::point(site.lat,site.lon);
        orientation=Rotation::axis(X,-.4091)*Rotation::axis(Y,rotation::angle(3,days))*toward(axis);
        if(region==10)orientation=orientation*Rotation::axis(Y,azimuth)*Rotation::axis(X,elevation);
        camera=orientation;
        if(region!=10)camera=camera*Rotation::axis(Z,azimuth+(region==12?.27:0.))*
            Rotation::axis(X,std::clamp(site.tilt*geography::radians+elevation,0.,2.7));
    }
    Vec3 back=orientation.apply(Z);
    if(current==21&&locked==1&&(entry.remaining<.001||entry.radius<.003||length(entry.position)<.97))
        flyTo(0,3.85);
    auto* target=find(locked);
    if(!target&&locked>=0){
        // The followed projectile has become part of its remnant.
        if((current==14||current==15)&&locked==1&&find(0)){
            flyTo(0,std::max(goal,4.));target=find(0);
        }else if(collisionMode()&&locked>=2&&find(1)){
            flyTo(1,std::max(goal,4.));
            target=find(1);
        }else release();
    }
    if(target){
        anchorVelocity=target->v*((paused?0.:rate)*(current==1||current==2?solarRate:1.));
        if(dt>0.)anchorVelocity+=(back-oldBack)*(distance/dt);
        bool stone=(current==21&&target->key==1)||(collisionMode()&&target->key>1)||(current==13)||
                   (current==1&&(target->key==12||target->key==13||(target->type>=15&&target->type<20)));
        bool volume=current==2&&target->type>=20&&target->type<=43;
        goal=std::max(goal,target->radius*(volume?(atlasFlight?1.e-12:.025):stone?1.45:region==12?1.000018:1.0001));
    }
    double before=distance;
    // A log-space transition keeps details stable at both AU and parsec scales.
    double delta=std::clamp(std::log(goal/distance)*k,-dt*12.,dt*12.);
    distance*=std::exp(delta);
    if(target){
        anchorOffset*=std::exp(-dt*24.);
        pivot=target->p+anchorOffset;
        eye=pivot+back*distance;
    }else if(approaching){
        pivot=approachTarget.p*(current==1?AU:1.);
        anchorOffset*=std::exp(-dt*6.);
        eye=pivot+back*distance+anchorOffset;
    }else if(skyStep==6){
        // Keep the cosmic tour centred when looking around. Move the
        // pivot smoothly from the Galactic centre to the Solar System.
        pivot=catalog.atlas.at(0).p*(50000./distance);
        eye=pivot+back*distance;
    }else{
        eye+=pan*k+drift*dt+back*(distance-before);
        pan*=1-k;drift*=std::exp(-dt*3.);
        pivot=eye-back*distance;
    }
    if(traverse())return step(0,width,height,quality);
    if(current==1&&length(eye)>2000.)convert(2);
    else if(current==2&&!window.active&&!approaching&&length(eye)<1200./AU&&locked<atlasId)convert(1);
    Frame f{};
    put(f.environment,{animation*.03,archive?2.:weather?1.:0.,double(event)},skyStep);
    put(f.geo,{double(region),region?regionTime:animation,azimuth},elevation);
    f.geoView[0]=float(range);
    f.geoView[1]=horizon&&weather?1.f:0.f;
    if(region==10)geography::drift(regionTime,f);
    if(region||horizon){
        auto site=geography::sites[region];
        if(coastalLanding){
            auto local=Rotation::axis(Y,-rotation::angle(3,days)-spin).apply(
                Rotation::axis(X,.4091).apply(coastalPose.apply(Z)));
            site.lat=std::asin(std::clamp(local.y,-1.,1.))/geography::radians;
            site.lon=std::atan2(-local.z,local.x)/geography::radians;
        }else if(!region&&current==1&&locked==3){
            Vec3 local=Rotation::axis(Y,-rotation::angle(3,days)-spin).apply(Rotation::axis(X,.4091).apply(back));
            site.lat=asin(std::clamp(local.y,-1.,1.))/geography::radians;
            site.lon=atan2(-local.z,local.x)/geography::radians;
        }
        geography::meteorology(weatherMap,site,f.meteo);
        if(hydraulic()){
            land.pack(gridData->cells);land.packExtra(gridData->extra);
            f.water=gridData.get();
            put(f.right,X);put(f.up,Y);put(f.forward,-Z);put(f.eye,{},.50);
            put(f.screen,{double(width),double(height),regionTime},sim);
            put(f.params,{0.,1.,.94},elapsed);
            f.state[0]=1;f.state[1]=reset;f.state[2]=frameNumber++;f.state[3]=quality;
            f.eventData[3]=float(night);
            reset=false;return f;
        }
    }
    put(f.eye,eye,fov);put(f.right,camera.apply(X));put(f.up,camera.apply(Y));put(f.forward,-camera.apply(Z));
    put(f.focus,-back*distance,distance);
    double clock=current==21?entry.time:current==13?aggregate.time:multiple()?binaries.time:current>=19?envelope.time:sandbox.time;
    put(f.screen,{double(width),double(height),current==1?days:current==2?animation:clock},
        current==1?sim*solarRate:sim);
    if(!particles||reset||current==1||current==2)particles=quality==0?10000:quality==1?16384:32768;
    f.counts[0]=(current==10||(current>=13&&current<=18&&current!=14&&current!=15)||current==20)?0:particles;
    f.counts[1]=current==1?std::min<size_t>(catalog.gaiaCount,16000):current==2?
        (length(eye)>1.e5?catalog.stars.size():catalog.gaiaCount):0;
    if(current==2){
        if(window.active)put(f.eye,window.site.p+eye,fov);
        const double pc=length(window.active?window.site.p+eye:eye);
        if(pc>gaiaLimit){
            f.counts[1]-=uint32_t(catalog.gaiaCount);
            f.geoView[3]=float(catalog.gaiaCount);
            if(pc>=1.311e10)f.counts[1]=0; // SDSS fade has completed.
        }
        if(pc>1.391e10)f.counts[0]=0;
    }
    f.counts[2]=grid&&!region&&!lunarView;
    f.state[0]=current;f.state[1]=reset;f.state[2]=frameNumber++;f.state[3]=quality;
    reset=false;
    const bool collision=collisionMode();
    const bool eventMode=collision||current==4||current==9;
    double age=eventMode&&sandbox.eventTime>=0 ? sandbox.time-sandbox.eventTime : -1.;
    put(f.eventData,{age,eventMode?sandbox.eventEnergy:0.,collision?1.:0.},night);
    put(f.impact,eventMode?sandbox.eventNormal:Vec3{},collision?1.:0.);
    if(collision){
        put(f.damage,{sandbox.localHeat,sandbox.globalHeat,sandbox.craterSize},sandbox.historyCount);
        put(f.gas,sandbox.impactOffset,sandbox.impactorRadius);
        put(f.wake[0],sandbox.impactVelocity,sandbox.impactorMass);
        put(f.wake[1],sandbox.targetOffset,sandbox.targetRadius);
        for(int i=0;i<8;i++)put(f.wake[i+2],sandbox.fallback[i].normal,
            sandbox.fallback[i].time<0?-1.:sandbox.time-sandbox.fallback[i].time);
        for(int i=0;i<sandbox.historyCount;i++){
            auto& impact=sandbox.history[i];
            put(f.scars[i],impact.normal,impact.craterSize);
            put(f.scarAge[i],{clock-impact.time,impact.localHeat,0});
        }
        if(current==11&&age>=0&&age<sim+1.e-7)f.state[1]=1;
    }
    if(multiple())put(f.eventData,{binaries.eventTime<0?-1.:clock-binaries.eventTime,binaries.energy,binaries.absorption()},night);
    if(current==21){
        put(f.gas,{entry.heat,entry.power,entry.remaining},entry.trailCount);
        for(int i=0;i<entry.trailCount;i++)put(f.wake[i],entry.trail[i],entry.heatTrail[i]);
    }
    if(current==19||current==20)put(f.damage,{envelope.gas/envelope.mass(),envelope.ignition,
        envelope.supply/envelope.initial},envelope.mass());
    // Each sandbox uses its own length unit and stellar luminosity.
    // The atlas uses host radius and effective temperature, with no arbitrary
    // directional fill for unlit worlds. Solar distance is measured in AU.
    if(current<13&&current!=2&&!bodies.empty()&&bodies[0].type==1){
        double luminosity=current==1?1.:current==10?120.:collision?680.:16.;
        for(size_t j=1;j<bodies.size();j++){
            auto& b=bodies[j];
            Vec3 delta=bodies[0].p-b.p;
            b.light=normalized(delta);
            b.flux=radiation::flux(luminosity,delta);
            if(current==10){
                double frosted=std::clamp((270.-climate)/32.,0.,1.);
                double eq=radiation::equilibrium(b.flux,.14+.42*frosted);
                // Exponential relaxation models thermal lag, in sandbox seconds.
                if(climate==0)climate=eq;
                climate+=(eq-climate)*-std::expm1(-sim/.42);
                b.kelvin=climate;
            } else if(collision){
                b.kelvin=radiation::equilibrium(b.flux,.22);
                if(age>=0){
                    if(j==1)b.kelvin+=1450.*sandbox.globalHeat;
                    else if(current!=11)b.kelvin+=2600.*sandbox.localHeat*std::exp(-age/(1.4+6*b.radius));
                }
            }
        }
    }
    double apparent=0;
    auto append=[&](const Entity& b){
        if(f.counts[3]>=32)return;
        // Avoid cancelling two large parsec coordinates on a small moon.
        Vec3 q=b.key==locked?-anchorOffset-back*distance:b.p-eye;
        unsigned slot=f.counts[3]++;
        Object& o=f.obj[slot];
        put(f.primary[slot],b.light,b.flux);
        const int material=(current==8&&b.key==1)?impactMaterial:0;
        int terrainKey=material?saved.key:b.key;
        uint64_t seed=uint64_t(terrainKey)+1;
        if(terrainKey>=frontierId&&terrainKey<starId){
            seed^=address*0x9e3779b97f4a7c15ULL;
            seed=(seed^(seed>>30))*0xbf58476d1ce4e5b9ULL;
            seed^=seed>>32;
        }
        put(f.surface[slot],{double(seed%1048576)/1024.,b.kelvin,double(biosphere)},material);
        if(current==1&&b.type>=6&&b.type<=9){
            double gain=std::clamp((18.-length(q)/b.radius)/10.,0.,1.);
            if(gain>0.)put(f.rings,{double(slot),days*86400.,sim*solarRate*86400.},gain);
        }
        if(b.flux>0.&&current!=2){
            double strongest=0;
            for(const auto& other:bodies){
                if(other.key==b.key||other.flux<=0.)continue;
                Vec3 view=b.p-other.p;
                double gain=radiation::reflected(other.flux,radiation::geometricAlbedo(other.type),
                                                  other.light,view,other.radius);
                if(gain>strongest){
                    strongest=gain;
                    put(f.bounce[slot],normalized(-view),gain);
                }
            }
        }
        put(o.pos,q,b.radius);
        if(collision&&slot==1&&age>=0&&age<.32&&sandbox.targetRadius>0){
            double h=age/.32,tail=1.-h*h*(3.-2.*h);
            put(o.pos,q+sandbox.targetOffset*tail,b.radius+(sandbox.targetRadius-b.radius)*tail);
        }
        if(collision&&slot>=2&&current!=11&&age>=0&&age<.28){
            double h=age/.28,blend=h*h*(3.-2.*h);
            Vec3 origin=bodies[1].p-eye+sandbox.eventNormal*bodies[1].radius;
            put(o.pos,origin*(1.-blend)+q*blend,b.radius*(.025+.975*blend));
        }
        double angle=0;
        if(current==1) {
            const Vec3 pole=rotation::pole(b.key);
            put(f.poles[slot],pole,rotation::period(b.key));
            angle=rotation::angle(b.key,days);
            if(b.key>=14&&b.key<=18){
                constexpr int host[]={5,6,6,7,8};
                Vec3 toParent=bodies[host[b.key-14]].p-b.p;
                Vec3 east=normalized(cross(pole,Z));
                angle=std::atan2(dot(toParent,cross(pole,east)),dot(toParent,east));
            }
        }
        if(current==2&&b.key>=exoId&&b.key<starId)
            angle=std::remainder(tau*days/modelDay(b.key,b.type,generated?address:0),tau);
        if(current>=13)angle=clock*(.32+.075*b.key);
        if(current==21)angle=clock*(b.key==0?.036:1.8);
        if(current==10)angle=sandbox.time*(6.28318530718/10.);
        if(collision&&b.key>1)angle=sandbox.time*(.36+.035*b.key);
        if(current==3)angle=std::remainder(sandbox.time*(b.key==0?.19:.67),6.2831853);
        if(material){
            if(saved.mode==1){
                angle=rotation::angle(terrainKey,days);
                put(f.poles[slot],rotation::pole(terrainKey),rotation::period(terrainKey));
            }
            if(saved.mode==2)angle=std::remainder(tau*days/modelDay(terrainKey,material,saved.generated?saved.address:0),tau);
            angle+=saved.spin;
        }
        put(o.info,{double(b.type),b.mass,angle+(b.key==locked?spin:0.)});
        if(current==2&&b.type==42)o.info[3]=float(b.key==nebulaId+12?cloudIndex:7501+b.key-nebulaId-20);
        if(current==2&&b.key==atlasId+1){o.info[2]+=.66f;o.info[3]=.22f;}
        if((current==2&&b.type==1)||collision||current==10||current>=13)o.info[3]=float(b.kelvin);
        // Stable rock identifier, independent of compaction after mergers.
        bool stone=collision&&b.key>1&&(current!=6||b.key>=3);
        put(o.vel,b.v,stone||current==13?1.+b.key+current*37.:0.);
        if(collision&&sandbox.candidateMoon(slot))f.bound[slot/4][slot%4]=1.;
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
            if(b.radius<d*1e-5&&b.type<20&&!(window.active&&b.key>=frontierId))continue;
            if(b.type==42&&b.radius*height<.45*fov*d)continue;
            if(std::abs(dot(q,orientation.apply(X)))>fov*aspect*d+b.radius*1.5 ||
               std::abs(dot(q,orientation.apply(Y)))>fov*d+b.radius*1.5)continue;
            visible.emplace_back(b.radius/std::max(1.e-20,d),&b);
        }
        std::sort(visible.begin(),visible.end(),[](auto a,auto b){return a.first>b.first;});
        for(auto& [size,b]:visible)append(*b);
        // At most one resolved deep-sky volume can fill this view. Smaller
        // candidates retain a fading catalogue kernel. Work in relative pc.
        double largest=0;
        for(unsigned i=0;i<f.counts[3];++i){
            const Object& o=f.obj[i];
            if(o.info[0]<30||o.info[0]>43)continue;
            Vec3 center{o.pos[0],o.pos[1],o.pos[2]};
            double size=o.pos[3]/std::max(1.e-15,length(center));
            if(size<=largest)continue;
            if(dot(-back,center)<-o.pos[3])continue;
            double pixels=size*height/(2.*fov);
            auto smooth=[](double v){v=std::clamp(v,0.,1.);return v*v*(3.-2.*v);};
            if(pixels<=1.)continue;
            largest=size;
            double alignment=dot(-back,normalized(center));
            put(f.nebula,{double(i+1),smooth((pixels-1.)/4.),
                          smooth((size-.034)/.16)*std::max(smooth((alignment-.52)/.38),smooth(size-.8))});
        }
    }
    double exposure=1.16/(1.+std::min(.75,apparent*1.3));
    if(current==2&&locked>=exoId&&locked<starId){
        if(const auto* planet=find(locked);planet&&planet->flux>2.){
            double coverage=std::clamp(planet->radius*6./distance,0.,1.);
            exposure*=std::pow(2./planet->flux,.82*coverage);
            if(f.state[1])expo=exposure;
        }
    }
    expo+=(exposure-expo)*(1.-exp(-dt*2.2));
    put(f.params,{current==1||current==2||current>=13?0.:sandbox.disruption,distance*(current==3?.044:.066),expo},elapsed);
    populate(f);
    return f;
}
