#pragma once
#include "catalog.hpp"
#include "physics.hpp"
#include "aggregate.hpp"
#include "binaries.hpp"
#include "envelope.hpp"
#include "entry.hpp"
#include "frontier.hpp"
#include "encounters.hpp"
#include "landscape.hpp"
#include "city_view.hpp"
#include "geography.hpp"
#include <memory>
#include <cmath>

struct Rotation {
    double w=1;
    Vec3 v{};
    static Rotation axis(Vec3 a,double r){return {cos(r*.5),a*sin(r*.5)};}
    Rotation operator*(Rotation q) const {
        Rotation r{w*q.w-dot(v,q.v),v*q.w+q.v*w+cross(v,q.v)};
        double k=1./std::sqrt(r.w*r.w+dot(r.v,r.v));
        return {r.w*k,r.v*k};
    }
    Vec3 apply(Vec3 a) const {return a+cross(v,cross(v,a)+a*w)*2.;}
};

namespace atelier {struct Studio;}
class World {
public:
    Catalog catalog;
    void load(Catalog::Reader readAsset);
    void scene(int id);
    void resetParticles(){reset=true;}
    void gesture(int kind,float x=0,float y=0);
    Frame step(double dtSeconds,int width,int height,int quality=2);
    Vec3 position() const {return eye;}
    int anchor() const {return locked;}
    int mode() const {return current;}
    double epoch() const {return days;}
private:
    std::shared_ptr<atelier::Studio> studio;
    Catalog::Reader studioAssets;
    struct Entity {Vec3 p,v; double radius,mass; int type,key; double kelvin=0; Vec3 light{}; double flux=0;};
    std::vector<Entity> bodies;
    physics::Sandbox sandbox;
    Binaries binaries;
    Aggregate aggregate;
    Envelope envelope;
    Entry entry;
    int giant=6;
    double approach=1., gaiaLimit=0.;
    bool collisionMode() const {return current==6||current==8||current==11||current==12;}
    bool multiple() const {return current>=14&&current<=18;}
    double solarRate=.6, ringTurn=0;
    Vec3 ringAxis{};
    Vec3 eye, pivot, drift, pan, anchorOffset, anchorVelocity;
    Rotation orientation;
    double animation=0,distance=1,goal=1,days=0,elapsed=0,rate=1,expo=1,aspect=.55,fov=.6;
    double yaw=0,pitch=0,roll=0, spin=0;
    double night=0,nightTarget=0,climate=0;
    bool solarCycle=false,lunarView=false;
    double lunarZoom=1.,lunarGoal=1.;
    bool grid=true, paused=false, reset=true;
    int current=0,locked=-1,tour=-1;
    uint32_t frameNumber=0, particles=0;
    Frontier frontier;
    uint64_t address=0;
    bool generated=false, weather=true, horizon=false,archive=false;
    int event=0,biosphere=0,impactMaterial=0;
    int region=0,skyStep=0;
    unsigned cloudIndex=0;
    double regionTime=0,azimuth=0,elevation=0,range=1;
    // The local observer has its own clock and orientation. Keep the
    // original orbital pose and ephemeris epoch intact during a visit.
    struct LocalSky {
        int profile=0, kind=0;
        bool paused=false;
        double rate=1.;
        double seed=0, time=0, orbit=0, flux=1., magnification=1., desired=1.;
        double yaw=0,pitch=0,roll=0;
        Vec3 position{}, pan{};
        Rotation view{};
    } sky;
    void openSky(int profile,int destination);
    Frame skyFrame(double dt,double sim,int width,int height,int quality);
    city::Gazetteer places;
    city::Airfields airfields;
    std::unordered_map<int,city::Community> visited;
    double civicTime=0;
    int landingSite(Vec3 direction);
    bool coastalLanding=false;
    Rotation coastalPose;
    void enterEarth(double zoom);
    void changeWeather(int mode);
    city::View district;
    void openCity(int key);
    Frame cityFrame(double dt,int width,int height,int quality);
    Landscape land;
    std::unique_ptr<WaterGrid> gridData;
    std::vector<uint8_t> weatherMap;
    bool hydraulic() const {return region>=1&&region<=4;}
    struct Bookmark {
        int mode=0,key=-1,tour=-1,event=0;
        Vec3 eye,pivot,drift,pan,offset,velocity;
        Rotation orientation;
        double distance,goal,days,animation,rate,spin;
        bool paused,generated;
        uint64_t address;
        bool horizon,archive;
        int biosphere,region,skyStep;
        double regionTime,azimuth,elevation,range;
    } saved;
    struct Site {
        Vec3 p{};
        double span=0;
        uint64_t seed=0;
        int model=2;
    };
    struct Window {
        Site site;
        int parent=-1;
        bool active=false;
        double unit=1, exit=1;
    } window;
    bool atlasFlight=false,trackingEarth=false;
    int fieldKey=-1;
    bool approaching=false;
    Site approachTarget;
    int approachField=0;
    std::unordered_map<uint64_t,Encounter> encounters;
    double fieldClock=0;
    void encounterDestination(int model);
    std::vector<Site> sites;
    void atlasDestination(int index);
    void populate(Frame& f);
    void approachSite(Site site,int parent,bool jump);
    bool selectSite(Vec3 ray,double tolerance);
    bool traverse();
    void settle();
    void refresh();
    void flyTo(int key,double d);
    void pick(double x,double y);
    void release();
    void convert(int mode);
    const Entity* find(int key) const;
};
