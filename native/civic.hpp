#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace city {

// One persistent, copyable district simulation per visited location. No
// shared PRNG or per-frame allocation. All residents are synthetic.
struct Civic {
    static constexpr int districts=16, population=192, homes=80;
    enum Activity : uint8_t { Sleep, Home, Commute, Work, Study, Search, Leisure, Visit };
    enum Job : uint8_t { Student, Seeking, Shop, Office, Workshop, Clinic };
    enum Hobby : uint8_t { Sport, Music, Reading, Gardening };
    enum Goal : uint8_t { Career, Diploma, Project, Community, Family };
    struct Resident {
        uint8_t household=0, destination=0, start=0, shift=0;
        Activity activity=Home;
        Job job=Seeking;
        Hobby hobby=Sport;
        Goal goal=Project;
        float energy=.8f, anger=0, performance=.8f, training=0;
        float progress=0;
        uint32_t completed=0;
        int venue=-1; // household, workplace, school or local club
        std::array<int,3> friends{-1,-1,-1};
        int searchDays=0;
    };
    struct Feeder {
        // kW except battery/capacity (kJ) and repair time (simulation s).
        double demand=0, solar=0, imported=0, charge=0, discharge=0, served=0;
        double battery=0, capacity=0, repair=0;
        bool isolated=false;
    };
    struct Events {
        uint64_t conversations=0, arguments=0, friendships=0, estrangements=0;
        uint64_t dismissals=0, hires=0, trips=0, repairs=0, milestones=0;
    } events;
    std::array<Resident,population> people{};
    std::array<Feeder,districts> network{};
    double generation=0; // dispatched central plant, kW

    explicit Civic(uint32_t seed):seed_(seed){
        for(int i=0;i<population;++i){
            Resident& r=people[i];
            // Five households (3, 2, 4, 1 and 2 residents) per district.
            constexpr int family[]={0,0,0,1,1,2,2,2,2,3,4,4};
            r.household=5*(i/12)+family[i%12];
            r.destination=draw(0,i,1)%districts;
            r.hobby=Hobby(draw(0,i,2)%4);
            r.job=(i%12==2||i%12==8)?Student:(draw(0,i,3)%8==0?Seeking:Job(Shop+draw(0,i,4)%4));
            r.start=30+draw(0,i,5)%8; // 07:30 to 09:15
            r.shift=draw(0,i,6)%6==0?24:0;
            r.energy=.42f+.43f*uniform(0,i,7);
            r.anger=.20f*uniform(0,i,8);
            r.performance=.55f+.43f*uniform(0,i,9);
            r.goal=aspiration(r,i);
        }
        for(int i=0;i<districts;++i){
            auto& f=network[i];
            f.capacity=12.+25.*uniform(0,i,10);
            f.battery=.72*f.capacity;
        }
        schedule(false);
        electricity(.73,0.,0.);
    }

    float power(int i) const {
        if(i<0||i>=districts)return 0;
        auto& f=network[i];
        return f.demand>0?float(std::clamp(f.served/f.demand,0.,1.)):1.f;
    }
    float traffic() const {return traffic_;}
    double hour() const {return (double(slot_%96)+fraction_)/4.;}
    uint64_t day() const {return slot_/96;}

    // Manual fault downstream of all inverters. Isolate the districts,
    // then reconnect independently as the protection circuits are reset.
    void trip(){
        generation=0;
        for(int i=0;i<districts;++i){
            auto& line=network[i];
            if(line.repair==0)++events.trips;
            line.isolated=true;
            line.repair=6.+12.*uniform(ticks_,i,61);
            line.imported=line.served=line.charge=line.discharge=0;
        }
    }

    void advance(double dt,double sunY,double storm,double daysDelta){
        // The civil clock and electricity have different time bases. Process
        // their fixed ticks chronologically, civil first when simultaneous.
        if(!std::isfinite(dt)||!std::isfinite(daysDelta)||
           !std::isfinite(sunY)||!std::isfinite(storm))return;
        const double a=std::clamp(daysDelta,0.,36525.)*96., b=std::clamp(dt,0.,1.e10)*4.;
        if(a==0. && b==0.)return;
        storm=std::clamp(storm,0.,1.);
        sunY=std::clamp(sunY,-1.,1.);
        double s=1.-fraction_, g=1.-gridFraction_;
        auto count=[](double total){return uint64_t(std::floor(total+1.e-9));};
        uint64_t ns=count(fraction_+a),ng=count(gridFraction_+b);
        fraction_=std::max(0.,fraction_+a-double(ns));
        gridFraction_=std::max(0.,gridFraction_+b-double(ng));
        // Bounded catch-up. Never loop over all missed frames on resuming.
        if(ns>192){slot_+=ns-192;s+=double(ns-192);ns=192;}
        if(ng>128){
            double gap=.25*double(ng-128);
            for(auto& line:network)if(line.repair>0){
                line.repair=std::max(0.,line.repair-gap);
                events.repairs+=line.repair==0.;
                if(line.repair==0.)line.isolated=false;
            }
            ticks_+=ng-128;g+=double(ng-128);ng=128;
            // Reassess availability before replaying civil ticks. A repaired
            // line must not penalise jobs for an entire skipped interval.
            electricity(sunY,storm,0.);
        }
        while(ns||ng){
            if(ns && (!ng || s*b<=g*a+1.e-9)){
                ++slot_;schedule(true);s+=1.;--ns;
            }else{
                ++ticks_;electricity(sunY,storm,.25);g+=1.;--ng;
            }
        }
    }

private:
    uint32_t seed_;
    std::array<double,districts> occupancyLoad{};
    uint64_t slot_=60,ticks_=0; // Monday 15:00 local
    double fraction_=0.,gridFraction_=0.;
    float traffic_=0.;
    uint32_t draw(uint64_t tick,int id,int stream) const {
        uint32_t x=seed_+uint32_t(tick)*0x9e3779b9u+uint32_t(id)*0x85ebca6bu+
                   uint32_t(stream)*0x27d4eb2du;
        x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;
        return x^(x>>16);
    }
    float uniform(uint64_t t,int id,int stream) const {
        return float(draw(t,id,stream)>>8)*(1.f/16777216.f);
    }
    static float unit(float value){return std::clamp(value,0.f,1.f);}

    Goal aspiration(const Resident& r,int i) const {
        auto choice=draw(r.completed,i,37)%4;
        if(choice==0)return r.job==Student?Diploma:Career;
        if(choice==1)return Project;
        if(choice==2)return Community;
        return Family;
    }
    void pursue(Resident& r,int i,float outage){
        float effort=0;
        switch(r.goal){
        case Career:
            if(r.activity==Work)effort=r.performance;
            if(r.activity==Search)effort=.25f+r.training*.5f;
            break;
        case Diploma:if(r.activity==Study)effort=r.energy;break;
        case Project:if(r.activity==Leisure)effort=1.6f;break;
        case Community:
            if(r.activity==Visit)effort=2.f;
            if(r.activity==Leisure)effort=.9f;
            break;
        case Family:if(r.activity==Home)effort=1.f;break;
        }
        float target=55.f+130.f*uniform(r.completed,i,38);
        r.progress+=effort*(1.f-.6f*r.anger)*(1.f-.45f*outage)/target;
        if(r.progress>=1.f){
            ++r.completed;++events.milestones;
            r.anger*=.35f;
            if(r.goal==Career || r.goal==Diploma)r.training=unit(r.training+.10f);
            r.progress=0;
            r.goal=aspiration(r,i);
        }
    }

    void interact(int i,int j){
        auto& a=people[i];auto& b=people[j];
        auto find=[](Resident& r,int who){
            return std::find(r.friends.begin(),r.friends.end(),who);
        };
        auto ab=find(a,j),ba=find(b,i);
        bool known=ab!=a.friends.end(),common=a.hobby==b.hobby;
        ++events.conversations;
        float chance=.012f+.14f*(a.anger+b.anger);
        if(uniform(slot_,i,25)<chance){
            ++events.arguments;
            a.anger=unit(a.anger+.19f);b.anger=unit(b.anger+.15f);
            if(known && ba!=b.friends.end() && a.anger+b.anger>.8f){
                *ab=*ba=-1;
                ++events.estrangements;
            }
        }else{
            float relief=known?.08f:common?.05f:.02f;
            a.anger=unit(a.anger-relief);b.anger=unit(b.anger-relief);
            if(!known && uniform(slot_,j,26)<(common?.16f:.018f)){
                auto left=find(a,-1),right=find(b,-1);
                if(left!=a.friends.end() && right!=b.friends.end()){
                    *left=j;*right=i;++events.friendships;
                }
            }
        }
    }

    void schedule(bool update){
        int now=int(slot_%96);
        bool weekday=day()%7<5;
        std::array<int,homes+9*districts> waiting;
        waiting.fill(-1);
        occupancyLoad.fill(0.);
        // Group residents by venue, then pair in linear time. Rotating the
        // initial index avoids pairing the same colleagues every meeting.
        int first=int(draw(slot_,0,24)%population);
        int moving=0,active=0,visits=0;
        for(int n=0;n<population;++n){
            auto& r=people[n];
            bool student=r.job==Student,seeking=r.job==Seeking;
            int start=student?32:seeking?r.start:r.start+r.shift;
            int end=start+(student?26:seeking?16:32);
            int since=(now-start+96)%96;
            r.venue=r.household;
            if(since>=58 && since<90){
                r.activity=Sleep;
            }else if(weekday && (now==start-2||now==start-1||now==end||now==end+1)){
                r.activity=Commute;r.venue=-1;++moving;
            }else if(weekday && now>=start && now<end){
                r.activity=student?Study:seeking?Search:Work;
                r.venue=homes+r.destination+districts*(student?4:seeking?1:int(r.job)-int(Shop));
            }else if((now>=end+3 && now<end+14)||(!weekday && now>=42 && now<61)){
                r.activity=Leisure;
                r.venue=homes+5*districts+4*(r.household/5)+int(r.hobby);
            }else r.activity=Home;
        }
        // Resolve invitations after planning everyone, so the host must be
        // free on this tick and the visit cannot displace school or work.
        for(int n=0;n<population;++n){
            int i=(first+n)%population;
            auto& guest=people[i];
            if(guest.activity!=Leisure || guest.anger>=.5f)continue;
            int chosen=guest.friends[draw(day(),i,28)%guest.friends.size()];
            if(chosen<0 || uniform(day(),i,29)>=.46f)continue;
            auto& host=people[chosen];
            if(host.household==guest.household || (host.activity!=Home && host.activity!=Leisure))continue;
            host.activity=Home;
            guest.activity=Visit;
            guest.venue=host.venue=host.household;
            ++visits;
        }

        for(int n=0;n<population;++n){
            int i=(first+n)%population;
            auto& r=people[i];
            int area=r.household/5;
            if(r.activity==Visit)area=r.venue/5;
            if(r.activity==Study||r.activity==Work||r.activity==Search)area=r.destination;
            constexpr double load[]={.055,.41,0.,.79,.23,.16,.13,.24};
            occupancyLoad[area]+=load[r.activity];
            active+=r.activity!=Sleep;
            if(!update)continue;
            float outage=1.f-power(area);
            if(r.activity==Sleep){
                r.energy=unit(r.energy+.035f-.012f*outage);
                r.anger=unit(r.anger-.018f);
            }else{
                float effort=r.activity==Work?.017f:r.activity==Leisure?.008f:.012f;
                r.energy=unit(r.energy-effort);
                r.anger=unit(r.anger+.09f*outage+.025f*(r.energy<.12f)-.008f);
            }
            if(r.activity==Work){
                float quality=.6f+.4f*r.energy-.5f*r.anger-.7f*outage;
                r.performance=unit(.97f*r.performance+.03f*quality);
            }
            if(r.activity==Study||r.activity==Search){
                r.training=unit(r.training+.0025f*r.energy*(1.f-outage));
            }
            pursue(r,i,outage);
            // Job changes take effect on the following schedule, so a
            // successful applicant never works a second shift that day.
            if(weekday && now==95){
                if(r.job==Seeking){
                    ++r.searchDays;
                    float odds=.12f+.035f*std::min(r.searchDays,10)-.06f*r.anger+.08f*r.training;
                    if(uniform(slot_,i,30)<odds){
                        r.job=Job(Shop+draw(slot_,i,31)%4);
                        r.destination=draw(slot_,i,32)%districts;
                        r.performance=.65f;r.searchDays=0;++events.hires;
                    }
                }else if(r.job!=Student){
                    float risk=.009f+.24f*std::max(0.f,.69f-r.performance)+.04f*r.anger;
                    if(uniform(slot_,i,33)<risk){
                        r.job=Seeking;r.anger=unit(r.anger+.46f);
                        ++events.dismissals;
                    }
                }
            }
            if(r.venue>=0 && r.activity!=Sleep && uniform(slot_,i,34)<.48f){
                int& partner=waiting[r.venue];
                if(partner<0)partner=i;
                else{interact(i,partner);partner=-1;}
            }
        }
        traffic_=unit(.028f+(.32f*active+2.8f*moving+1.1f*visits)/population);
    }

    void electricity(double sun,double storm,double dt){
        // Radial distribution. Four trunks each feed four protected branches.
        // Allocate shared trunk and plant capacity in proportion to requests.
        std::array<double,4> trunk{};
        constexpr double efficiency=.94;
        double dark=std::clamp(.55-4.*sun,0.,1.);
        double stress=std::max(0.,(storm-.48)/.52);
        double step=dt>0?dt:.25;
        for(int i=0;i<districts;++i){
            auto& line=network[i];
            if(line.repair>0.){
                line.repair=std::max(0.,line.repair-dt);
                events.repairs+=line.repair==0.;
                if(line.repair==0.)line.isolated=false;
            }else if(uniform(ticks_,i,50)<.020*stress*stress*dt){
                line.repair=5.+9.*uniform(ticks_,i,51);
                ++events.trips;
            }
            // Five homes with always-on appliances plus street lighting.
            line.demand=1.85+uniform(0,i,52)+2.4*dark+occupancyLoad[i];
            line.solar=std::max(0.,sun)*(1.-.91*storm)*(3.2+4.*uniform(0,i,53));
            double recharge=std::min(2.,(line.capacity-line.battery)/(efficiency*step));
            double rating=(18.+4.*uniform(0,i,54))*(1.-.18*storm);
            line.imported=line.repair>0?0.:std::clamp(line.demand+recharge-line.solar,0.,rating);
            trunk[i/4]+=line.imported;
        }
        double available=210.-24.*storm,total=0.;
        for(double flow:trunk)total+=std::min(flow,64.);
        double dispatch=total>available?available/total:1.;
        generation=0.;
        for(int i=0;i<districts;++i){
            auto& f=network[i];
            if(f.isolated)continue;
            double flow=trunk[i/4];
            f.imported*=dispatch*(flow>64.?64./flow:1.);
            generation+=f.imported;
            double balance=f.imported+f.solar-f.demand;
            f.charge=std::max(0.,std::min({balance,3.,(f.capacity-f.battery)/(efficiency*step)}));
            f.discharge=std::max(0.,std::min({-balance,11.,f.battery*efficiency/step}));
            f.battery=std::clamp(f.battery+dt*(f.charge*efficiency-f.discharge/efficiency),0.,f.capacity);
            f.served=std::min(f.demand,f.imported+f.solar+f.discharge-f.charge);
        }
    }
};
} // namespace city
