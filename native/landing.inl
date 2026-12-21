#include "coast.hpp"

// Surface resolution in the same Earth-fixed frame as the albedo and DEM.
// Sites without surveyed coordinates may only be visited explicitly.
int World::landingSite(Vec3 direction){
    int pick=-6;
    double best=1.e9;
    auto consider=[&](int id,Vec3 centre,double range){
        double d=length(centre-direction)*6371000.;
        if(d<range&&d<best){pick=id;best=d;}
    };
    int i=places.closest(direction);
    if(i>0){
        const auto& town=places.towns[i-1];
        consider(i,town.direction(),std::clamp(7.*std::sqrt(double(town.population)),700.,18000.));
    }
    for(unsigned j=0;j<places.flights.size();++j)if(places.flights[j].located)
        consider(100001+j,places.flights[j].direction(),100.);
    for(unsigned j=0;j<places.surveys.size();++j)if(places.surveys[j].located)
        consider(150001+j,places.surveys[j].direction(),60.);
    for(unsigned j=0;j<places.blocks.size();++j)
        consider(200001+j,places.blocks[j].direction(),360.);
    int runway=airfields.nearest(asin(std::clamp(direction.y,-1.,1.))/geography::radians,
        atan2(-direction.z,direction.x)/geography::radians);
    if(runway>=0){
        const auto& r=airfields.sites[runway];
        consider(300001+runway,r.direction(),std::max(500.,r.length*.52));
    }
    return pick;
}
void World::enterEarth(double zoom){
    auto earth=find(3);
    const double alt=std::max(1.85,(distance/earth->radius-1.)*6371000.);
    const double dest=(goal*exp(-zoom)/earth->radius-1.)*6371000.;
    Vec3 local=Rotation::axis(Y,-rotation::angle(3,days)-spin).apply(
        Rotation::axis(X,.4091).apply(orientation.apply(Z)));
    const int key=landingSite(local);
    // A surveyed destination or town takes priority over the coarse shoreline.
    if(key==-6){
        const double lat=std::asin(std::clamp(local.y,-1.,1.))/geography::radians;
        const double lon=std::atan2(-local.z,local.x)/geography::radians;
        if(geography::coast::nearShore(places.read,lat,lon)){
            const Rotation pose=orientation;
            const double originalSpin=spin;
            const bool frozen=paused;
            gesture(27,1);
            coastalPose=pose;
            coastalLanding=true;
            spin=originalSpin;
            paused=frozen;
            // The existing beach terrain is illustrative. Drive its wind from
            // the visited coast rather than from the menu's default location.
            float meteo[4];
            geography::meteorology(weatherMap,{lat,lon,0.,0.},meteo);
            land.wind(meteo[1],meteo[2]);
            return;
        }
    }
    openCity(key);
    auto& v=district;
    if(!v.mesh)return;
    v.altitude=alt;
    v.zoomRate=std::clamp(2.*zoom,2.1,8.5);
    v.requested=std::clamp(dest,1.85,alt);
    v.landing=true;v.orbit=false;
    v.paused=paused;
    v.turn=v.pitch=v.bank=v.roll=0;
    v.offset={};
    // Rotate the same Earth-to-Sun vector into east, up, south.
    const auto point=v.location.direction();
    Rotation frame=Rotation::axis(X,-.4091)*Rotation::axis(Y,rotation::angle(3,days)+spin)*toward(point);
    const auto light=normalized(-find(3)->p);
    v.sun={dot(light,frame.apply(X)),dot(light,frame.apply(Z)),-dot(light,frame.apply(Y))};
}
void World::changeWeather(int mode){
    if(mode<0||mode>4)return;
    if(!district.mesh||!district.community)openCity(-4);
    auto* c=district.community;
    if(!c)return;
    auto& weather=c->weather;
    if(mode==4){
        c->residents.trip();
        if(district.mesh->key<100000)weather.fault();
    }else{
        weather.mode=mode;
        weather.clock=0;weather.tripped=false;
    }
}
