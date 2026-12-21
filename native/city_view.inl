// Included once from world.cpp so the CLI and Android use identical controls.
#include "urban.hpp"
#include "street.hpp"
#include "wild.hpp"

void World::openCity(int key){
    auto& v=district;
    if(key < -6)return;
    reset=true;
    if(key==0){
        v={};
        if(current!=1||locked!=3)gesture(15,4);
        return;
    }
    if(key==-3&&v.mesh){
        v.orbit=!v.orbit;
        return;
    }
    if(key==-4||key==-6){
        Vec3 local=Rotation::axis(Y,-6.2831853*days/.99727-1.754-spin).apply(Rotation::axis(X,.4091).apply(orientation.apply(Z)));
        if(current!=1||locked!=3)local=places.towns.at(0).direction();
        if(key==-4)key=places.closest(local);
        else{
            v={};
            v.location.lat=asin(std::clamp(local.y,-1.,1.))/geography::radians;
            v.location.lon=atan2(-local.z,local.x)/geography::radians;
        }
    }
    if(!v.mesh&&key!=-6&&key<0)openCity(-4);
    if(key>0||key==-6){
        city::Place location=v.location;
        if(key>200000&&size_t(key-200001)<places.blocks.size())location=places.blocks[key-200001];
        else if(key>100000&&size_t(key-100001)<places.flights.size())location=places.flights[key-100001];
        else if(key>0&&size_t(key)<=places.towns.size())location=places.towns[key-1];
        else if(key!=-6)return;
        if(current!=1||locked!=3||region||horizon||archive||event)gesture(15,4);
        sky={};
        if(location.located){
            settle();
            orientation=Rotation::axis(X,-.4091)*Rotation::axis(Y,6.2831853*days/.99727+1.754+spin)*toward(location.direction());
            eye=pivot+orientation.apply(Z)*distance;
        }
        v={};
        v.location=location;
        auto m=std::make_unique<city::Mesh>();
        m->key=key;
        if(key>200000){
            city::mappedDistrict(*m,places.read(location.file.c_str()));
        }else if(key>100000){
            auto bytes=places.read(location.file.c_str());
            if(location.pixel>0)city::surfaceModel(*m,bytes,location.pixel);
            else city::readModel(*m,bytes);
            if(key==100007||key==100008){
                m->wall=places.read(key==100007?"wall2.rgba":"wall3.rgba");
                if(m->wall.size()!=1024*512*4)throw std::runtime_error("Bad wall atlas");
            }
        }else if(key==-6){
            city::countryside(*m,location.lat,location.lon,places.read);
        }else{
            uint32_t seed=uint32_t((location.lat+90)*100000)*2654435761u ^ uint32_t((location.lon+180)*100000);
            city::town(*m,location.lat,location.lon,location.population,seed);
            city::streets(*m,seed);
        }
        v.mesh=std::move(m);
    }
    if(!v.mesh)return;
    auto& m=*v.mesh;
    bool drone=m.key>100000&&m.key<200000;
    v.turn=v.pitch=v.bank=v.roll=0;
    v.offset={};
    v.orbit=true;
    v.focus={0,m.target,0};
    v.bearing=.51;
    v.tilt=-.58;
    v.distance=m.radius;
    if(drone&&v.location.pixel>0){v.tilt=-.94;v.bearing=.19;}
    if(drone&&v.location.pixel==0){
        // Survey extents differ considerably. Start each visit looking
        // into the photographed portion of the site rather than its edge.
        auto preset=[&](Vec3 from,double y){
            v.focus={0,y,0};
            Vec3 delta=from-v.focus;
            v.distance=length(delta);
            v.bearing=atan2(delta.x,delta.z);
            v.tilt=-asin(delta.y/v.distance);
        };
        if(m.key==100003)preset({65.8,82.1,-78.4},10.36);
        if(m.key==100004)preset({134.15,204.35,129.54},30.41);
        if(m.key==100005)preset({7.32,10.72,13.76},7.12);
        if(m.key==100006)preset({-74.08,111.33,-7.79},15.97);
    }
    if((key==-1||key==-5)&&drone&&m.key<=100006){
        // Top-down surveys and isolated monument meshes do not necessarily
        // include the ground or a safe road. Inspect them from above.
        bool near=key==-5;
        v.distance*=near?.51:.76;
        if(m.key==100005){
            v.focus.y=near?11.3:7.2;v.tilt=near?.10:.02;
        }
        if(m.key==100002){v.focus.x=-10;v.focus.z=-28;v.tilt=-.68;}
        if(m.key==100001){v.focus.z=-20;v.tilt=-.72;}
    }else if(key==-1||key==-5){
        bool near=key==-5;
        v.orbit=false;
        double x=drone?0:near?7.3:2.1,z=drone?0:near?9.:15.;
        v.bearing=near?-.59:.085;
        v.tilt=near?-.72:drone?-.27:.095;
        if(m.key==200001){x=57.7;z=57.3;v.bearing=-.524;v.tilt=near?-.72:.17;}
        if(m.key==200002){x=-76.5;z=8.4;v.bearing=.164;v.tilt=near?-.72:.23;}
        if(m.key==200003){x=-5.8;z=-1.2;v.bearing=.997;v.tilt=near?-.72:.09;}
        if(m.key==100007||m.key==100008){
            x=m.key==100007?-14.:-16.;z=m.key==100007?-17.32:-15.98;
            v.bearing=near?-2.23321:-1.39;v.tilt=near?-.76:.325;
            if(!near){x=m.key==100007?-6:-5;z=m.key==100007?-11:-7.4;}
        }
        v.distance=1.;
        Vec3 back=(Rotation::axis(Y,v.bearing)*Rotation::axis(X,v.tilt)).apply(Z);
        v.focus=Vec3{x,m.ground(float(x),float(z))+(near?.96:1.93),z}-back;
    }
    v.desired=v.distance;
}
Frame World::cityFrame(double dt,int width,int height,int quality){
    auto& v=district;
    double k=-std::expm1(-dt*14);
    auto ease=[&](double& a){double b=a*k;a-=b;return b;};
    auto basis=[&](){return Rotation::axis(Y,v.bearing)*Rotation::axis(X,v.tilt)*Rotation::axis(Z,v.roll);};
    Vec3 old=basis().apply(Z);
    v.bearing+=ease(v.turn);v.tilt=std::clamp(v.tilt+ease(v.pitch),-1.56,1.56);v.roll+=ease(v.bank);
    auto view=basis();
    Vec3 back=view.apply(Z);
    if(!v.orbit)v.focus+=(old-back)*v.distance;
    v.focus+=v.offset*k;v.offset*=1.-k;
    v.distance+=(v.desired-v.distance)*k;
    Vec3 pos=v.focus+back*v.distance;
    auto& m=*v.mesh;
    double floor=m.ground(float(pos.x),float(pos.z))+.33;
    if(pos.y<floor){v.focus.y+=floor-pos.y;pos.y=floor;}
    double sim=v.paused?0:dt*v.speed;
    v.time+=sim;
    Frame f{};
    f.cityMesh=&m;
    put(f.eye,pos,.60/std::max(1.,aspect*.75));
    put(f.right,view.apply(X));put(f.up,view.apply(Y));put(f.forward,-back);
    put(f.screen,{double(width),double(height),v.time},sim);
    put(f.focus,v.focus,v.distance);
    put(f.sky,{5,4,.5},v.time);
    const double lat=v.location.lat*geography::radians;
    v.solarPhase=std::remainder(v.solarPhase+sim*(solarCycle?tau/60.:.00066),tau);
    // Rotate around the local celestial pole. Preserve initial survey lighting.
    Vec3 north{0,sin(lat),-cos(lat)};
    put(f.skySun,Rotation::axis(north,-v.solarPhase).apply(normalized({-.53,.73,.43})),1.);
    put(f.geo,{30,v.location.lat,v.location.lon},m.key);
    f.geoView[0]=v.location.pixel;
    put(f.params,{0,0,m.key>100000&&m.key<200000?.68:.76},elapsed);
    f.eventData[3]=float(night);
    f.state[0]=1;f.state[1]=reset;f.state[2]=frameNumber++;f.state[3]=quality;
    reset=false;
    return f;
}
