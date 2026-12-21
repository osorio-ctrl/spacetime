// Atlas frames. Site.p is absolute (pc), never packed as float. The same
// positions drive the distant light, picking and the local origin change.
void World::atlasDestination(int index){
    switch(index){
    case 0:case 1:{
        gesture(15,4);
        // Start above a mapped settlement on its daylight side. Following a
        // ground track until the first drag avoids missing it during a pinch.
        const Vec3 site=places.towns.at(4).direction();
        auto pose=[&](){return Rotation::axis(X,-.4091)*Rotation::axis(Y,rotation::angle(3,days))*toward(site);};
        const Vec3 light=normalized(-find(3)->p);
        double best=-2.,epoch=days,offset=0.;
        for(int j=0;j<48;++j){
            days=std::clamp(epoch+j/48.,-9497.,9130.);
            double score=dot(pose().apply(Z),light);
            if(score>best){best=score;offset=j/48.;}
        }
        days=std::clamp(epoch+offset,-9497.,9130.);
        spin=0.;refresh();orientation=pose();pivot=find(3)->p;
        distance=goal=find(3)->radius*4.45;
        eye=pivot+orientation.apply(Z)*distance;
        trackingEarth=true;break;
    }
    case 2:gesture(15,7);break;
    case 3:{
        gesture(16,3);
        const auto* galaxy=find(locked);
        orientation=toward(-normalized(galaxy->p));
        distance=goal=galaxy->radius*2.95;
        eye=pivot+orientation.apply(Z)*distance;
        break;
    }
    case 4:gesture(28,7);break;
    default:encounterDestination(8);break;
    }
    grid=false;atlasFlight=true;
}

void World::encounterDestination(int model){
    if(model==1||model==2){
        scene(model);atlasFlight=true;grid=false;return;
    }
    // Shortcuts choose one of the positions already accessible by flight.
    if(!atlasFlight||window.active||sites.empty()||region||district.mesh||sky.profile){
        gesture(28,7);
        Frame scratch{};populate(scratch);
    }
    for(auto site:sites)if(site.model==model){
        approachSite(site,fieldKey,true);return;
    }
}
void World::populate(Frame& f){
    if(!atlasFlight||region||archive||lunarView||skyStep==6)return;
    const bool inner=window.active;
    const bool solar=current==1;
    if(!inner&&!solar&&current!=2)return;
    // Pick an enclosing region, rather than generating a new sky for every
    // camera rotation. Sites stay fixed when releasing an anchor or orbiting.
    Vec3 origin{};
    double radius=9.;
    int key=0;
    if(!inner&&!solar){
        double closest=3.;
        for(const auto& b:bodies){
            if(b.type<20||b.radius<=0.)continue;
            double s=length(b.p-eye)/b.radius;
            if(b.key==locked)s=-1.;
            if(s<closest){key=b.key;closest=s;origin=b.p;radius=b.radius;}
        }
        if(!key&&length(eye)>12.){
            // Local, reproducible stellar neighbourhood on the galactic disk.
            double cell=length(eye)>5.e4?12000.:14.;
            auto snap=[&](double x){return cell*std::round(x/cell);};
            origin={snap(eye.x),snap(eye.y),snap(eye.z)};
            radius=cell*1.6;
        }
    }
    if(!inner&&!approaching){
        sites.clear();fieldKey=key;
        uint64_t state=uint64_t(key+13939)*0xd1b54a32d192ed03ULL;
        if(!key)for(double a:{origin.x,origin.y,origin.z})state=state*6364136223846793005ULL+uint64_t(int64_t(a));
        if(key==4012)state+=cloudIndex;
        auto random=[&](){
            state=state*6364136223846793005ULL+1442695040888963407ULL;
            return double(state>>11)*0x1p-53;
        };
        constexpr int modes[]={8,10,0,15,16,21,6,13,3,4,7,9,11,12,14,17,18,19,20,5};
        for(int i=0;i<128;++i){
            double phi=tau*random(),h=2.*random()-1.,r=std::sqrt(1.-h*h);
            // A diffuse population and a dense core at progressively smaller
            // scales. These lights represent synthetic systems, not Gaia data.
            double u=random();
            double radial=radius*std::pow(10.,-(i%3==1?1.05:3.9)*u);
            Vec3 p=origin+Vec3{r*cos(phi),h,r*sin(phi)}*radial;
            if(!i&&key)p=origin;
            if(!key&&length(origin)==0.&&length(p)<.035)p=normalized(p)*(.035+u*.3);
            const int mode=i%3==1?modes[(i/3)%20]:2;
            sites.push_back({p,radius,state,mode});
        }
    }
    Vec3 pc=inner?window.site.p+eye*window.unit:solar?eye/AU:eye;
    const double scale=inner?1./window.unit:solar?AU:1.;
    double delta=std::clamp(civicTime-fieldClock,0.,.12);
    fieldClock=civicTime;
    if(encounters.size()>256){
        // Keep the active neighbourhood during cache eviction.
        for(auto i=encounters.begin();i!=encounters.end();){
            if(std::none_of(sites.begin(),sites.end(),[&](auto& s){return i->first==s.seed;}))
                i=encounters.erase(i);
            else ++i;
        }
    }
    unsigned n=0;
    for(const auto& site:sites){
        if(inner&&site.seed==window.site.seed)continue;
        double flare=0.;
        if(site.model!=2){
            auto& e=encounters.try_emplace(site.seed,site.model).first->second;
            if(delta>0)e.tick(delta*.12);
            flare=.45*std::clamp(e.heat,0.,1.);
        }
        Vec3 q=(site.p-pc)*scale;
        if(dot(q,orientation.apply(-Z))<=0.)continue;
        if(length(q)<1.e-16)continue;
        put(f.shifts[n++],q,site.model+1+flare);
    }
    f.transit[0]=float(n);
    // Position and instantaneous tangent of resolved planetary orbits.
    // Separate splats conserve visibility at sub-pixel angular diameters.
    if((inner&&current==2)||solar){
        unsigned j=0;
        for(auto& b:bodies){
            if(b.type<2||b.type>=15||j>=24)continue;
            if(solar?b.key>9:b.key<frontierId)continue;
            Vec3 q=b.p-eye;
            double d=length(q),au=solar?d:d*AU;
            if(au>126.||au<.02||dot(q,orientation.apply(-Z))<=0)continue;
            double gain=std::min(1.,(.008*d)/b.radius)*std::min(1.,75./au);
            put(f.centres[2*j],q,gain);
            put(f.centres[2*j+1],b.v,solar?b.type:b.kelvin);
            ++j;
        }
        f.transit[1]=float(j);
    }
}

void World::approachSite(Site site,int parent,bool jump){
    double incoming=distance/(current==1?AU:1.);
    auto field=std::move(sites);
    auto view=orientation;
    const bool wasPaused=paused;
    const double speed=rate;
    scene(site.model);
    atlasFlight=true;grid=false;
    sites=std::move(field);fieldKey=parent;
    window={site,parent,true,1.,0.};
    if(site.model==2){
        // Integrate well-resolved systems near the origin, even at Gpc.
        generated=true;address=site.seed;
        frontier.select(static_cast<int64_t>(address));frontier.rebase({});
        window.exit=std::max(std::min(.035,site.span*.18),incoming*1.15);
        refresh();
        int host=frontierId;
        locked=host;
        pivot=find(host)->p;
        distance=jump?5./AU:incoming;
        goal=5./AU;
        orientation=view;
        eye=pivot+orientation.apply(Z)*distance;
    }else{
        auto& e=encounters.try_emplace(site.seed,site.model).first->second;
        e.exchange(sandbox,binaries,aggregate,entry,envelope);
        if(collisionMode())sandbox.continueAfterImpact=true;
        refresh();
        if(auto* target=find(locked))pivot=target->p;
        eye=pivot+orientation.apply(Z)*distance;
        // Each bounded solver has its own length unit. The switch occurs
        // while the source is still an unresolved point of light.
        window.unit=(site.model==15?1.e-6:site.model==7?2.e4:.00465)/AU;
        window.exit=std::max(200.,distance*14.);
        if(!jump){orientation=view;distance=window.exit*.46;eye=pivot+orientation.apply(Z)*distance;}
    }
    paused=wasPaused;rate=std::min(speed,3.);
}

bool World::selectSite(Vec3 ray,double tolerance){
    if(!atlasFlight||window.active||sites.empty()||region||current>2)return false;
    const Vec3 origin=current==1?eye/AU:eye;
    const Site* picked=nullptr;
    double best=tolerance;
    for(const auto& s:sites){
        Vec3 delta=s.p-origin;
        double d=dot(delta,ray);
        if(d<=0.)continue;
        double angle=length(cross(delta,ray))/d;
        if(angle<best){best=angle;picked=&s;}
    }
    if(!picked)return false;
    approachTarget=*picked;approachField=fieldKey;
    approaching=true;
    double scale=current==1?AU:1.;
    locked=-1;pan=drift=anchorVelocity={};
    pivot=approachTarget.p*scale;
    distance=std::max(1.e-12,length(eye-pivot));
    anchorOffset=eye-pivot-orientation.apply(Z)*distance;
    goal=std::min(distance*.065,scale*.00001);
    return true;
}

bool World::traverse(){
    if(!atlasFlight)return false;
    if(approaching){
        double pc=distance/(current==1?AU:1.);
        if(pc>std::min(.002,approachTarget.span*.025))return false;
        approachSite(approachTarget,approachField,false);return true;
    }
    if(window.active){
        if(distance<window.exit||goal<distance*.999)return false;
        auto parent=window.parent;
        auto p=window.site.p;
        const double windowReturn=window.site.span*.32;
        auto view=orientation;
        auto freePause=paused;
        auto ratio=std::clamp(goal/distance,1.,1.e6);
        double out=distance*window.unit;
        scene(2);atlasFlight=true;grid=false;paused=freePause;
        orientation=view;
        locked=parent>0?parent:-1;
        auto* b=find(locked);
        if(!b)locked=-1;
        pivot=p;anchorOffset=b?p-b->p:Vec3{};
        distance=out;goal=std::max(out*ratio,std::min(1.e8,windowReturn));
        eye=p+orientation.apply(Z)*distance;
        return true;
    }
    if(current!=2||locked<0||generated)return false;
    auto* b=find(locked);
    if(!b)return false;
    if(b->type>=20&&distance<b->radius*.09&&goal<=distance&&fieldKey==locked&&!sites.empty()){
        approachSite(sites.front(),locked,false);return true;
    }
    if(b->type==1&&locked>=starId&&distance<.008&&goal<=distance){
        approachSite({b->p,1.,catalog.ids.at(locked-starId),2},-1,false);
        return true;
    }
    return false;
}
