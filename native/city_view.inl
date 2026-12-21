// Included once from world.cpp so the CLI and Android use identical controls.
#include "urban.hpp"
#include "paper_survey.hpp"
#include "street.hpp"
#include "wild.hpp"
#include "transit.hpp"
#include "landing.inl"

void World::openCity(int key){
    auto& v=district;
    if(key < -28)return;
    v.party={};
    if(key==-12||key==-14){
        if(!v.mesh)openCity(-4);
        if(!v.mesh||!v.location.located)return;
        v.landing=v.orbit=true;v.zoomRate=2.1;
        v.requested=key==-12?1.85e7:1.85;
        v.altitude=1.85e7;
        v.turn=v.pitch=v.bank=v.roll=v.lateral=0.;
        v.focus=v.offset={};
        return;
    }
    if(((key<=-7&&key>=-11)||key<=-15)&&(!v.mesh||v.mesh->key<1||v.mesh->key>100000))openCity(-4);
    if(key==-13&&(!v.mesh||v.mesh->key<300001)){
        auto point=v.mesh?v.location:places.towns.at(0);
        int a=airfields.nearest(point.lat,point.lon);
        if(a<0)return;
        openCity(300001+a);
    }
    reset=true;
    if(key==0){
        v={};
        if(current!=1||locked!=3)gesture(15,4);
        else if(const auto* earth=find(3)){
            distance=goal=4.2*earth->radius;
            pivot=earth->p;eye=pivot+orientation.apply(Z)*distance;
            drift=pan=anchorOffset={};
        }
        return;
    }
    if(key==-3&&v.mesh){
        v.orbit=!v.orbit;
        return;
    }
    if(key==-4||key==-6){
        Vec3 local=Rotation::axis(Y,-rotation::angle(3,days)-spin).apply(Rotation::axis(X,.4091).apply(orientation.apply(Z)));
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
        if(key>300000&&size_t(key-300001)<airfields.sites.size()){
            const auto& a=airfields.sites[key-300001];
            location={};location.lat=a.lat;location.lon=a.lon;
        }else if(key>200000&&size_t(key-200001)<places.blocks.size())location=places.blocks[key-200001];
        else if(key>150000&&size_t(key-150001)<places.surveys.size())location=places.surveys[key-150001];
        else if(key>100000&&size_t(key-100001)<places.flights.size())location=places.flights[key-100001];
        else if(key>0&&size_t(key)<=places.towns.size())location=places.towns[key-1];
        else if(key!=-6)return;
        if(current!=1||locked!=3||region||horizon||archive||event)gesture(15,4);
        sky={};
        if(location.located){
            settle();
            orientation=Rotation::axis(X,-.4091)*Rotation::axis(Y,rotation::angle(3,days)+spin)*toward(location.direction());
            eye=pivot+orientation.apply(Z)*distance;
        }
        v={};
        v.location=location;
        auto m=std::make_unique<city::Mesh>();
        m->key=key;
        if(key>300000){
            const auto& a=airfields.sites[key-300001];
            city::airport(*m,a.heading,a.length,a.width,uint32_t(key)*2654435761u,a.runway,a.surface,a.lighted);
        }else if(key>200000){
            city::mappedDistrict(*m,places.read(location.file.c_str()));
        }else if(key>150000){
            city::survey(*m,places.read(location.file.c_str()));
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
            city::transport(*m,seed);
            city::rail::build(*m);
            // Two rotating exhibits from the same catalog as the full-size studies.
            for(unsigned i=0;i<2&&i<places.surveys.size();i++){
                auto& exhibit=places.surveys[(seed%places.surveys.size()+i)%places.surveys.size()];
                city::survey(*m,places.read(exhibit.file.c_str()),
                    {-45.f+(i?3.14f:-3.14f),m->ground(-45,90)+1.52f,93.5f},1.25f);
            }
            v.walls.build(*m);
        }
        if((key>0&&key<100000)||key>300000){
            auto [it,created]=visited.try_emplace(key,uint32_t(key));
            v.community=&it->second;
            auto& c=*v.community;
            if(!created){
                double away=std::max(0.,civicTime-c.lastVisit);
                double phase=away*(solarCycle?tau/60.:.00066);
                c.residents.advance(away,.5,0.,phase/tau);
                c.trafficClock+=away;
                c.solarPhase=std::remainder(c.solarPhase+phase,tau);
            }
            c.lastVisit=civicTime;
            v.solarPhase=c.solarPhase;
            if(key<100000)c.weather.build(*m);
        }
        v.mesh=std::move(m);
    }
    if(!v.mesh)return;
    v.atInterior=key==-15||(key<=-17&&key!=-25&&key!=-27);
    auto& m=*v.mesh;
    bool drone=m.key>100000&&m.key<200000;
    v.landing=false;
    v.walking=m.key>0&&m.key<100000&&(key==-1||key==-7||key==-8||key==-9||key==-11||key==-15||(key<=-17&&key!=-25&&key!=-27));
    v.turn=v.pitch=v.bank=v.roll=0;
    v.offset={};
    v.orbit=true;
    v.focus={0,m.target,0};
    v.bearing=.51;
    v.tilt=-.58;
    v.distance=m.radius;
    if(m.key>150000&&m.key<200000){v.distance*=1.14;v.tilt=-.49;v.bearing=.31;}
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
    if((key==-1||key==-5)&&drone&&(m.key<=100006||m.key>150000)){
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
        double x=drone?0:near?7.3:3.65,z=drone?0:near?9.:15.;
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
    if(m.key>300000){
        double a=m.runwayHeading*geography::radians;
        Vec3 along{sin(a),0,-cos(a)},right{cos(a),0,sin(a)};
        double s=-std::min(100.,.18*m.runwayLength);
        bool near=key==-13||key==-1||key==-5;
        Vec3 from=near?right*42+along*(s-91)+Y*14:right*(-190)+along*(-360)+Y*164;
        const auto& aSite=airfields.sites[m.key-300001];
        if(near&&(m.runwayLength<1200||aSite.width<21)){
            from=right*16+along*(s-44)+Y*5;
            v.focus=along*(s+15)+Y*3;
        }else v.focus=near?along*(s+28)+Y*6:right*115;
        Vec3 back=from-v.focus;
        v.distance=length(back);v.bearing=atan2(back.x,back.z);v.tilt=-asin(back.y/v.distance);
    }else if(key<=-7&&key>=-11){
        constexpr double poses[][4]={{-45,31,0,.20},{-45,99.8,0,-.106},{45,96.4,.60,-.13},{215,31,-.173,-.11},{3.65,15,.085,.095}};
        auto p=poses[-key-7];
        v.bearing=p[2];v.tilt=p[3];v.orbit=false;v.distance=1.;
        Vec3 back=(Rotation::axis(Y,v.bearing)*Rotation::axis(X,v.tilt)).apply(Z);
        v.focus=Vec3{p[0],m.ground(p[0],p[1])+(key==-10?7.:2.2),p[1]}-back;
    }
    if(key<=-15){
        v.orbit=false;
        v.distance=1.;
        Vec3 eyeAt;
        if(key==-15){
            eyeAt={-45,m.footHeight(-45,190)+1.83,190};
            v.bearing=.0;v.tilt=.208;
        }else if(key==-16){
            eyeAt={-94.7,city::rail::grade(m)+2.46,-293.5};
            v.bearing=-.225;v.tilt=-.108;
        }else if(key==-27){
            eyeAt={51,m.ground(45,180)+13.,216};v.bearing=.18;v.tilt=-.31;
        }else if(key==-28){
            double z=m.loftZ-.7;
            eyeAt={45,m.footHeight(45,z)+1.62,z};v.bearing=.08;v.tilt=.10;
        }else{
            int kind=-key-17;
            if(key==-25){
                eyeAt={-35,m.ground(-45,24)+31.,46};
                v.bearing=.20;v.tilt=-.425;
            }else{
                if(key==-26)kind=v.nextShop++%8;
                const city::Mesh::Shop* chosen=nullptr;
                size_t matches=0;
                for(const auto& shop:m.shops)if(shop.kind==kind)++matches;
                auto& cursor=v.visit[kind];
                if(matches){
                    // Start with the more detailed city-centre plots, then visit every address.
                    if(!cursor){
                        for(auto& shop:m.shops)if(shop.kind==kind){
                            if(shop.rich)break;
                            ++cursor;
                        }
                    }
                    size_t pick=cursor++%matches;
                    for(const auto& shop:m.shops)if(shop.kind==kind&&pick--==0){chosen=&shop;break;}
                }
                if(!chosen){openCity(-9);return;}
                auto& s=*chosen;
                eyeAt={s.centre.x+.88*s.dx,s.centre.y+1.60,s.centre.z+.88*s.dz};
                double u=s.display*(kind==1?-.84:.91),z=s.split*.64-.88;
                v.bearing=atan2(-z*s.dx-u*s.dz,-z*s.dz+u*s.dx);v.tilt=-.101;
            }
        }
        v.focus=eyeAt-(Rotation::axis(Y,v.bearing)*Rotation::axis(X,v.tilt)).apply(Z);
    }
    v.desired=v.distance;
}
Frame World::cityFrame(double dt,int width,int height,int quality){
    auto& v=district;
    double k=-std::expm1(-dt*14);
    auto ease=[&](double& a){double b=a*k;a-=b;return b;};
    auto basis=[&](){return Rotation::axis(Y,v.bearing)*Rotation::axis(X,v.tilt)*Rotation::axis(Z,v.roll);};
    if(v.landing){
        // Camera movement remains available when simulation time is paused.
        double rateLimit=dt*v.zoomRate;
        v.altitude*=std::exp(std::clamp(std::log(v.requested/v.altitude),-rateLimit,rateLimit));
        if(v.altitude>3.2e7&&v.requested>=v.altitude){
            double finalAltitude=v.altitude;
            openCity(0);
            distance=goal=find(3)->radius*(1.+finalAltitude/6371000.);
            return step(0.,width,height,quality);
        }
        double height=v.altitude;
        auto blend=[](double x){x=std::clamp(x,0.,1.);return x*x*(3.-2.*x);};
        double close=blend(std::log(400./height)/std::log(400./1.85));
        v.bearing=v.lateral+.085*close;
        v.tilt=-tau*.25+close*(tau*.25+.095);
        double x=3.65*close,z=15.*close;
        if(v.mesh->key>=300001){x=66.*close;z=18.*close;}
        v.focus={x,height+v.mesh->ground(float(x),float(z)),z};
        v.distance=v.desired=1.;v.orbit=false;
        v.focus-=basis().apply(Z);
        if(height<=1.851){
            v.landing=false;v.walking=v.mesh->key>0&&v.mesh->key<100000;
            if(v.walking){v.party.enter(*v.mesh,{x,0,z});v.tilt=-.18;}
        }
    }
    Vec3 old=basis().apply(Z);
    v.bearing+=ease(v.turn);v.tilt=std::clamp(v.tilt+ease(v.pitch),-1.56,1.56);v.roll+=ease(v.bank);
    if(v.party.active)v.tilt=std::clamp(v.tilt,-.53,.06);
    auto view=basis();
    Vec3 back=view.apply(Z);
    if(!v.orbit)v.focus+=(old-back)*v.distance;
    Vec3 movement=v.offset*k;
    if(v.walking&&!v.orbit&&length(movement)>1.e-7){
        Vec3 from=v.focus+back*v.distance;
        Vec3 allowed=v.walls.sweep(*v.mesh,from,movement);
        if(length(allowed)+1.e-6<length(movement))v.offset={};
        Vec3 to=from+allowed;
        allowed.y=v.mesh->footHeight(float(to.x),float(to.z))-v.mesh->footHeight(float(from.x),float(from.z));
        movement=allowed;
    }
    v.focus+=movement;v.offset*=1.-k;
    v.distance+=(v.desired-v.distance)*k;
    Vec3 pos=v.focus+back*v.distance;
    auto& m=*v.mesh;
    auto& cast=v.party;
    auto right=Rotation::axis(Y,v.bearing).apply(X);
    auto ahead=Rotation::axis(Y,v.bearing).apply(-Z);
    if(cast.active){
        cast.update(m,v.walls,right,ahead,v.paused?0.:dt);
        Vec3 to=cast.partner.feet-cast.luna.feet;
        double separation=length(to);
        // Frame the conversation while close. Let the camera follow Luna alone
        // when her companion is out of range.
        double weight=.44*std::clamp(3.-separation,0.,1.);
        v.focus=cast.luna.feet+to*weight+Y*.93;
        double boom=cast.range*std::clamp(.56/aspect,1.,1.8);
        auto allowed=v.walls.sweep(m,v.focus+Y*.65,back*boom);
        v.distance=v.desired=std::max(.44,length(allowed));
        pos=v.focus+back*v.distance;
    }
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
    Vec3 light=Rotation::axis(north,-v.solarPhase).apply(v.sun);
    put(f.skySun,light,1.);
    double altitude=pos.y-m.ground(0,0);
    put(f.transit,{std::clamp((altitude-750.)/1900.,0.,1.),altitude,0});
    f.eventData[0]=-1.f;
    if(auto* c=v.community){
        c->lastVisit=civicTime;
        c->solarPhase=v.solarPhase;
        auto& weather=c->weather;
        bool beforeFault=weather.tripped;
        if(m.key<100000)weather.advance(m,sim);
        if(!beforeFault&&weather.tripped)c->residents.trip();
        c->residents.advance(sim,light.y,weather.mode>=2?1.:0.,sim*(solarCycle?1./60.:.00066/tau));
        for(int i=0;i<16;++i)f.energy[i/4][i%4]=c->residents.power(i);
        c->trafficClock+=sim;
        city::moveTraffic(m,c->trafficClock,c->residents.traffic(),f.shifts);
        // Nearby lamps use the same coordinates as the pendants on the mesh.
        // Never transmit an interior light through the neighbouring exterior.
        if(m.key<100000){
            f.gas[0]=m.ground(-45,180)+.64f;
            if(std::abs(pos.x-45)<5.3&&pos.z<m.loftZ+.5&&pos.z>m.loftZ-14){
                double y=m.footHeight(45,m.loftZ-1);
                put(f.shifts[59],{42.7,y+3.44,m.loftZ-4.84},1.9);
                put(f.shifts[60],{46.74,y+3.44,m.loftZ-4.84},1.9);
                put(f.shifts[61],{45,y+5.95,m.loftZ-10.7},1.);
            }
            for(auto& s:m.shops){
                double dx=pos.x-s.centre.x,dz=pos.z-s.centre.z;
                double u=dx*s.dz-dz*s.dx,v=dx*s.dx+dz*s.dz;
                if(std::abs(u)>s.r||v<-.5||v>s.depth||pos.y>s.centre.y+3.4f)continue;
                auto lamp=[&](int id,float x,float y,float z){
                    put(f.shifts[id],{s.centre.x+x*s.dz+z*s.dx,s.centre.y+y,s.centre.z-x*s.dx+z*s.dz},1.);
                };
                lamp(59,0,2.5f,s.split*.54f);
                lamp(60,0,2.5f,(s.depth+s.split)*.5f);
                if(s.rich)lamp(61,s.display,2.21f,s.split*.5f);
                break;
            }
        }
        Vec3 centre=weather.core();
        put(f.storm,{weather.wet,weather.wind,centre.x},centre.z);
        f.transit[2]=weather.mode==3;
        f.transit[3]=float(c->residents.hour()/24.);
        f.eventData[0]=float(weather.age);
        put(f.impact,weather.transformer);
        for(unsigned i=0;i<64;++i){
            const auto& b=weather.pieces[i];
            put(f.shifts[i+64],b.delta,b.angle);
            put(f.centres[i],b.origin);
        }
    }else for(auto& row:f.energy)for(float& x:row)x=1.f;
    if(v.location.located){
        auto* earth=find(3);
        if(earth){
            Rotation tilt=Rotation::axis(X,-.4091)*Rotation::axis(Y,rotation::angle(3,days)+spin)*toward(v.location.direction());
            orientation=tilt;
            pivot=earth->p;
            distance=goal=earth->radius*(1.+std::max(0.,altitude)/6371000.);
            eye=pivot+tilt.apply(Vec3{pos.x,-pos.z,6371000.+altitude})*(earth->radius/6371000.);
        }
    }
    v.paperMotion.update(sim,std::max(f.storm[1],f.transit[2]),f.storm[0],f.wake);
    put(f.geo,{30,v.location.lat,v.location.lon},m.key);
    f.geoView[0]=v.location.pixel;
    if(m.key>0&&m.key<100000)f.geoView[2]=m.ground(45,90)+.54f;
    if(cast.active){
        f.geoView[3]=1+(cast.luna.crouched?2:0)+(length(cast.partner.feet-cast.luna.feet)<2.3&&cast.partner.action==paper::feint&&cast.partner.clock>=.22&&cast.partner.clock<.58?4:0);
        auto actor=[&](int index,const paper::Actor& a,const paper::Actor& other){
            auto& o=f.obj[index];
            int key=a.tile(right,ahead);
            bool faceLeft=dot(other.feet-a.feet,right)<0;
            bool mirror=(a.moving||std::abs(key)==120)&&a.action<0?key<0:faceLeft;
            put(o.pos,a.feet,index?1.96:1.9);
            put(o.info,{double(index*paper::cells+std::abs(key)),mirror?-1.:1.,a.flash*3.},a.lift());
        };
        actor(0,cast.luna,cast.partner);
        actor(1,cast.partner,cast.luna);
        f.geoView[1]=dot(back,cast.luna.feet-cast.partner.feet)>0?1.f:0.f;
    }
    put(f.params,{0,0,m.key>100000&&m.key<200000?.68:.76},elapsed);
    f.eventData[3]=float(night);
    f.state[0]=1;f.state[1]=reset;f.state[2]=frameNumber++;f.state[3]=quality;
    reset=false;
    return f;
}
