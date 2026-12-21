#include "civic.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <numbers>

using City=city::Civic;
namespace {
bool near(double a,double b){return std::abs(a-b)<1.e-7;}

void coherent(const City& c){
    assert(c.traffic()>=0 && c.traffic()<=1 && c.hour()>=0 && c.hour()<24);
    uint64_t links=0,milestones=0;
    for(int i=0;i<City::population;++i){
        const auto& r=c.people[i];
        for(float v:{r.energy,r.anger,r.performance,r.progress,r.training})assert(v>=0&&v<=1);
        assert(r.household<City::homes && r.destination<City::districts);
        milestones+=r.completed;
        for(int j:r.friends)if(j!=-1){
            ++links;
            assert(j>=0 && j<City::population && j!=i);
            auto& other=c.people[j].friends;
            assert(std::count(other.begin(),other.end(),i)==1);
        }
        if(r.activity==City::Visit){
            assert(r.venue!=r.household);
            assert(std::any_of(c.people.begin(),c.people.end(),[&](const auto& host){
                return host.household==r.venue && host.activity==City::Home;
            }));
        }
    }
    assert(milestones==c.events.milestones);
    assert(links==2*(c.events.friendships-c.events.estrangements));
}

void month(){
    City city(123);
    assert(city.hour()==15 && city.day()==0);
    int students=0;
    for(auto r:city.people)students+=r.job==City::Student;
    bool actions[8]{},goals[5]{},learned=false;
    float night=1,peak=0;
    int seekers=0;
    for(auto r:city.people)seekers+=r.job==City::Seeking;
    for(int step=0;step<30*96;++step){
        double sun=std::cos((city.hour()-12.)*std::numbers::pi/12.);
        city.advance(60./96.,sun,0.,1./96.);
        coherent(city);
        if(city.hour()>=1&&city.hour()<5)night=std::min(night,city.traffic());
        if(city.hour()>=7&&city.hour()<10)peak=std::max(peak,city.traffic());
        for(auto& r:city.people){
            actions[r.activity]=true;
            goals[r.goal]|=r.progress>0;
            if(r.job==City::Student && r.training>.4f)learned=true;
            if(city.day()%7>=5)assert(r.activity!=City::Work && r.activity!=City::Study);
        }
    }
    for(bool seen:actions)assert(seen);
    for(bool progress:goals)assert(progress);
    auto e=city.events;
    assert(city.day()==30 && city.hour()==15);
    assert(e.arguments && e.conversations>e.arguments && e.friendships);
    assert(e.milestones>0 && learned && e.hires && e.dismissals);
    int after=0;
    for(auto r:city.people){
        after+=r.job==City::Seeking;
        students-=r.job==City::Student;
    }
    assert(students==0 && after==seekers+int(e.dismissals)-int(e.hires));
    assert(peak>.7 && night<.15 && e.trips==0);
    std::cout<<"30 days, hiring/dismissal "<<e.hires<<"/"<<e.dismissals
             <<", friendships "<<e.friendships<<", milestones "<<e.milestones
             <<", night/rush "<<night<<"/"<<peak<<"\n";
}

void electricity(){
    City city(4321);
    bool discharge=false,charge=false,partition=false;
    for(int k=0;k<300;++k){
        auto before=city.network;
        double sun=k<200?-.3:.9;
        city.advance(.25,sun,k<160?1.:0.,0.);
        double plant=0,branch=0;
        bool blackout=false,powered=false;
        for(int i=0;i<16;++i){
            auto& f=city.network[i];
            assert(city.power(i)>=0 && city.power(i)<=1);
            blackout|=city.power(i)<.02f;
            powered|=city.power(i)>.99f;
            assert(f.demand>0 && f.served>=0 && f.served<=f.demand+1.e-8);
            assert(f.charge*f.discharge==0.);
            assert(!f.repair || !f.imported);
            assert(f.battery>=0 && f.battery<=f.capacity);
            assert(near(f.battery-before[i].battery,.25*(.94*f.charge-f.discharge/.94)));
            // Unused solar production can be curtailed, never created.
            assert(f.served+f.charge<=f.solar+f.imported+f.discharge+1.e-8);
            assert(sun>0 || f.solar==0.);
            charge|=f.charge>0;discharge|=f.discharge>0;
            plant+=f.imported;
            branch+=f.imported;
            if(i%4==3){assert(branch<=64.+1.e-8);branch=0;}
        }
        assert(near(city.generation,plant) && plant<=210.+1.e-8);
        partition|=blackout&&powered;
    }
    assert(city.hour()==15 && partition && charge && discharge);
    assert(city.events.trips && city.events.trips==city.events.repairs);
    std::cout<<"Storm faults and repairs "<<city.events.repairs<<"\n";

    City baseline=city;
    city.trip();
    for(int i=0;i<16;++i)assert(city.power(i)==0);
    assert(city.generation==0);
    city.advance(0.,1.,1.,0.);
    assert(city.generation==0);
    city.advance(5.,.9,0.,5./60.);
    baseline.advance(5.,.9,0.,5./60.);
    double stress=0;
    for(int i=0;i<City::population;++i)stress+=city.people[i].anger-baseline.people[i].anger;
    assert(stress>0.);
    city.advance(16.,.9,0.,16./60.);
    assert(city.events.trips==city.events.repairs);
    for(int i=0;i<16;++i)assert(city.power(i)>.99f);
}

void clocks(){
    City whole(123),frames(123),other(456);
    whole.advance(30.,.7,1.,.5);
    for(int i=0;i<1800;++i)frames.advance(1./60.,.7,1.,1./3600.);
    other.advance(30.,.7,1.,.5);
    assert(near(whole.hour(),frames.hour()) && whole.day()==frames.day());
    assert(whole.events.trips==frames.events.trips && whole.traffic()==frames.traffic());
    assert(whole.events.conversations==frames.events.conversations);
    int different=0;
    for(int i=0;i<City::population;++i){
        auto& a=whole.people[i];auto& b=frames.people[i];
        assert(a.friends==b.friends && a.activity==b.activity && a.anger==b.anger);
        assert(a.job==b.job && a.goal==b.goal && a.progress==b.progress);
        different+=a.hobby!=other.people[i].hobby;
    }
    assert(different>0);
    for(int i=0;i<16;++i){
        assert(whole.network[i].battery==frames.network[i].battery);
        assert(whole.power(i)==frames.power(i));
    }
    // Resume after a long absence without replaying every missed tick.
    auto t=std::chrono::steady_clock::now();
    frames.advance(31536000.,.7,0.,365.);
    auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t);
    coherent(frames);
    assert(frames.day()==366 && near(frames.hour(),3.));
    assert(frames.events.repairs==frames.events.trips);
    std::cout<<"One-year catch-up "<<ms.count()<<" ms, state "<<sizeof(City)<<" bytes\n";
}
} // namespace
int main(){month();electricity();clocks();}
