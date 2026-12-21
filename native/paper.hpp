#pragma once
#include "walking.hpp"
#include <array>
#include <initializer_list>

namespace paper {
// Each actor has 126 tiles. Front and rear phases are authored separately.
// Only the profile reverses when moving left.
struct Clip {
    const char* label;
    double fps;
    std::array<int,12> frames;
    int count=0;
    constexpr Clip(const char* name,double hz,std::initializer_list<int> keys):label(name),fps(hz),frames{}{
        for(int key:keys)frames[count++]=key;
    }
    int at(double t) const {return frames[std::clamp(int(t*fps),0,count-1)];}
    double duration() const {return count/fps;}
};
inline constexpr Clip actions[]={
    {"En guardia",5,{24,12,20,20,20,20,12}},
    {"Conversar",5,{24,25,26,25,25,26,26,25,24}},
    {"Enfado · brazos cruzados",4,{24,27,27,27,27,27,24}},
    {"Enfado · manos en la cintura",4,{24,26,28,28,28,28,28,24}},
    {"Disgusto",4,{24,30,29,29,29,29,24}},
    {"Sorpresa",5,{24,30,30,30,30,24}},
    {"Buena sorpresa",5,{24,30,31,31,31,31,25,24}},
    {"Gran alegría",6,{24,30,31,32,32,32,31,32,32,31,24}},
    {"Mala sorpresa",5,{24,30,33,33,33,29,24}},
    {"Susto",6,{24,30,33,34,34,34,33,30,24}},
    {"Derrumbe",4,{24,36,37,35,35,35,35,35,37,36,24}},
    {"Tristeza",3,{24,36,36,36,36,36,24}},
    {"Desánimo",3,{24,36,37,37,37,37,37,36,24}},
    {"Llanto",4,{24,36,38,38,37,38,38,38,36,24}},
    {"Picardía",4,{24,39,39,39,39,24}},
    {"Coquetear",4,{24,39,40,40,40,25,24}},
    {"Sarcasmo",5,{24,25,41,41,41,41,25,24}},
    {"Fastidio",4,{24,29,42,42,42,42,24}},
    {"Quejarse",6,{24,25,43,43,26,43,43,25,24}},
    {"Burlarse",5,{24,39,44,44,39,44,44,24}},
    {"Acusar",6,{24,28,43,45,45,45,43,45,45,28,24}},
    {"Saludar",5,{24,25,46,46,46,46,25,24}},
    {"Saludo militar",6,{24,47,47,47,47,47,47,24}},
    {"Subir al auto",4,{12,48,48,49,49,50,50,50,49,48,12}},
    {"Conducir",3,{48,49,50,50,50,50,50,50,50,49,48}},
    {"Pilotar",3,{12,49,51,51,51,51,51,51,51,49,12}},
    {"Sentarse",3,{12,52,53,53,53,53,53,53,52,12}},
    {"Tomar café",4,{24,54,54,55,55,55,55,54,54,24}},
    {"Comer",4,{24,56,57,57,56,56,57,57,56,24}},
    {"Ver el móvil",3,{24,58,58,58,58,58,24}},
    {"Llamar",3,{24,58,59,59,59,59,59,59,58,24}},
    {"Agacharse",9,{12,13,14,15}},
    {"Levantarse",9,{15,14,13,12}},
    {"Parry alto",11,{20,21,21,21,20,20,12}},
    {"Parry bajo",11,{22,23,23,23,22,22,15}},
    {"Saltar",9,{13,122,122,122,122,123,13,12}},
    {"Amago",8,{20,20,20,20,43,45,45,20,12}}
};
constexpr int count=sizeof(actions)/sizeof(actions[0]);
constexpr int down=31,up=32,high=33,low=34,jump=35,feint=36;
// The same limb supports weight at any viewing angle. Contact on 0 / 6,
// loading on 1 / 7. Choose a phase by distance rather than wall clock.
inline constexpr int stride[][12]={
    {0,1,2,3,4,5,6,7,8,9,10,11},
    {60,61,62,63,64,65,66,67,68,69,70,71},
    {72,73,74,75,76,77,78,79,80,81,82,83},
    {84,85,86,87,88,89,90,91,92,93,94,95},
    {96,97,98,99,100,101,102,103,104,105,106,107},
    {108,109,110,111,112,113,114,115,116,117,118,119},
    {16,16,17,124,18,18,19,125,125,18,18,16}
};
constexpr int cells=126;
struct Actor {
    Vec3 feet{}, heading{};
    double phase=0, clock=0, flash=0;
    int action=-1;
    bool crouched=false, running=false, moving=false;
    void play(int id){
        if(id<0||id>=count)return;
        action=id;clock=0;heading={};moving=false;
        crouched=id==down||id==low;
    }
    void advance(double dt){
        flash=std::max(0.,flash-dt);
        if(action<0)return;
        clock+=dt;
        if(clock>=actions[action].duration())action=-1;
    }
    double lift() const {
        if(action==jump){
            double t=std::clamp((clock-.09)/.47,0.,1.);
            return 2.2*t*(1.-t);
        }
        return 0;
    }
    int tile(Vec3 right,Vec3 ahead) const {
        if(action>=0)return actions[action].at(clock);
        if(!moving){
            if(crouched)return 15;
            if(length(heading)<.1)return 24;
            if(std::abs(dot(heading,right))>.71)return dot(heading,right)<0?-120:120;
            return dot(heading,ahead)>.1?121:24;
        }
        const double x=dot(heading,right),z=dot(heading,ahead);
        bool side=std::abs(x)>.71;
        int track=crouched?6:((side?4:z<0?2:0)+int(running));
        int key=stride[track][int(phase*12)%12];
        return (side||crouched)&&x<0?-key:key;
    }
    void move(const city::Mesh& m,const city::Walls& walls,Vec3 delta,bool sprint,double scale){
        moving=false;
        if(length(delta)<1.e-6)return;
        if(action>=down)return;
        action=-1;
        Vec3 allowed=walls.sweep(m,feet+Vec3{0,1.68,0},delta);
        const double travelled=length(allowed);
        if(travelled<1.e-5)return;
        Vec3 end=feet+allowed;
        if(std::abs(end.x)>395||std::abs(end.z)>395)return;
        end.y=m.footHeight(float(end.x),float(end.z));
        if(std::abs(end.y-feet.y)>.48)return;
        moving=true;running=sprint&&!crouched;

        const double strideLength=crouched?1.05:scale*12.*(running?30.:19.)/320.;
        phase=std::fmod(phase+travelled/strideLength,1.);
        feet=end;heading=normalized(allowed);
    }
};
struct Street {
    Actor luna,partner;
    bool active=false;
    double dx=0,dz=0,range=3.28,delay=0,flank=1;
    int response=-1;
    void enter(const city::Mesh& m,Vec3 floor){
        *this={};active=true;
        floor.y=m.footHeight(floor.x,floor.z);
        luna.feet=floor;
        partner.feet=floor+Vec3{.97,0,-.65};
        auto& b=partner.feet;
        b.y=m.footHeight(b.x,b.z);
    }
    void command(int id,bool npc){
        if(id<0||id>=count)return;
        if(npc){partner.play(id);response=-1;return;}
        response=-1;
        if(id==feint){partner.play(feint);return;}
        luna.play(id);
        if(id<23){
            constexpr int replies[]={0,1,16,18,2,5,6,7,9,8,11,11,11,11,14,6,17,16,2,3,18,21,22};
            response=replies[id];delay=.43;
        }
    }
    void update(const city::Mesh& m,const city::Walls& walls,Vec3 right,Vec3 ahead,double dt){
        if(dt<=0)return;
        double strength=std::min(1.,std::hypot(dx,dz));
        bool sprint=strength>.76;
        auto wish=normalized(right*dx+ahead*dz);
        luna.move(m,walls,wish*(dt*(luna.crouched?.88:sprint?4.7:1.55)*std::min(1.,strength*2)),sprint,1.90);
        auto to=luna.feet-partner.feet;to.y=0;
        double distance=length(to);
        if(response>=0&&(delay-=dt)<=0){
            if(distance<3.6)partner.play(response);
            response=-1;
        }
        if(partner.action==feint&&partner.clock<.66&&partner.clock+dt>=.66&&distance<2.3){
            if((luna.action==high||luna.action==low)&&luna.clock>=.07&&luna.clock<=.44){
                partner.play(8);luna.flash=.34;
            }else luna.play(9);
        }
        partner.moving=false;
        // Follow beside Luna. Hysteresis avoids crossing behind her when
        // the camera turns or the two actors meet at a street corner.
        double lateral=dot(to,right);
        if(flank*lateral>.32)flank=-flank;
        Vec3 path=to+right*(1.06*flank)+ahead*.44;
        double gap=length(path);
        if(partner.action<0&&gap>.26){
            bool run=luna.running&&luna.moving;
            run=run||gap>2.2;
            partner.move(m,walls,normalized(path)*std::min(gap-.26,dt*(run?5.4:1.8)),run,1.96);
        }
        luna.advance(dt);partner.advance(dt);
    }
};
}
