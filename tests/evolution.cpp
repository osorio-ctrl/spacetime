#include "world.hpp"
#include "shepherds.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
static void check(bool good,const char* reason){
    if(!good)throw std::runtime_error(reason);
}
int main(){
    World w;
    w.load([](const char* name){
        std::ifstream stream(std::string("app/src/main/assets/")+name,std::ios::binary);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(stream),{});
    });
    check(w.mode()==1&&w.anchor()==3,"initial globe in Atlas");
    w.scene(0); // walk the legacy gesture ring starting at the tidal encounter
    int order[]={10,9,8,7,6,11,12,13,14,15,16,17,18,19,20,21,5,4,3,2,1,0};
    for(int n:order){
        w.gesture(7,-1);
        Frame f=w.step(.05,360,640);
        check(int(f.state[0])==n && f.counts[3]>0 && f.counts[3]<=32,"navigation");
    }
    w.scene(1);
    for(int i=0;i<7;i++){
        w.gesture(10);
        Frame f{};
        for(int j=0;j<60;j++)f=w.step(.05,360,640);
        if(i<3)continue;
        int k=int(f.rings[0]);
        check(f.rings[3]>.9&&int(f.obj[k].info[0])==i+3,"giant planet and ring host");
        check(f.counts[3]==19&&f.rings[2]>8.99&&f.rings[2]<9.01,"shepherds and orbital rate");
        w.gesture(10,.65);
        for(int j=0;j<45;j++)f=w.step(.05,360,640);
        double zoom=f.focus[3]/f.obj[k].pos[3];
        check(zoom>1.7&&zoom<2.2,"near plane descent");
        w.gesture(9);
        check(w.step(.05,360,640).rings[2]==0,"ring pause");
        w.gesture(9);
        std::cout<<"giant "<<i+3<<" host slot "<<k<<" camera in radii "<<zoom<<"\n";
    }
    w.scene(11);
    Frame rain{};
    for(int i=0;i<300;i++)rain=w.step(.05,360,640);
    check(rain.damage[3]==8&&rain.damage[1]==0&&rain.obj[1].info[3]<360,"rain scars or global heat");
    for(bool stellar:{false,true}){
        Envelope model;
        model.reset(stellar);
        double total=model.mass()+model.supply;
        for(int i=0;i<440;i++){
            model.advance(.05);
            check(std::abs(model.mass()+model.supply+model.lost-total)<total*1.e-11,"mass balance");
            check(model.supply>=0&&model.ignition>=0&&model.ignition<=1,"reservoir");
            if(model.mass()<Envelope::hydrogenLimit)check(model.ignition==0,"early fusion");
        }
        std::cout<<"stellar "<<stellar<<" mass in Earth masses "<<model.mass()<<" ignition "<<model.ignition<<'\n';
        check(stellar ? model.ignition>.9 : model.mass()>100&&model.ignition==0,"envelope growth");
        model.advance(2.1);
        check(model.time<.11,"growth cycle");
    }
}
