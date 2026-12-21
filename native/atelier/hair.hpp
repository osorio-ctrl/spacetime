#pragma once
#include "mesh.hpp"
#include <initializer_list>
#include <numbers>

namespace atelier {
namespace coiffure {
// Control points use millimetres, measured from (0, 1.600, 0). Radius is
// half the width across a lock. Sections are flattened, closed ovals.
struct Knot {
    double x,y,z,r;
    Vec3 point() const { return {x,y,z}; }
};
constexpr double pi=std::numbers::pi;
inline double sat(double x){return std::clamp(x,0.,1.);}
inline double fade(double x){x=sat(x);return x*x*(3-2*x);}
inline Vec3 metres(Vec3 p){return p*.001+Vec3{0,1.6,0};}
struct Cut {
    Mesh& m;
    bool male;
    int style;
    uint32_t root,low,mid,silk,light;
    Cut(Mesh& mesh,bool man,int option):m(mesh),male(man),style(option){
        if(man){
            root=0x40353a;low=0x53444a;mid=0x625156;silk=0x6c5859;light=0x796263;
        }else{
            root=0xaf9b91;low=0xb9a599;mid=0xc3b1a7;silk=0xcdbbb3;light=0xd5c5bb;
        }
    }
    // Longitudinal cross-sections of the hairline. The fourth value is
    // the posterior Z coordinate. The final rows taper into the nape.
    Vec3 scalp(double angle,double t,double lift=0)const{
        constexpr Knot form[]={
            {0,113,-17,-17},{43,105,32,-64},{67,90,62,-90},
            {89,65,85,-110},{104,34,101,-121},{110,3,110,-125},
            {108,-30,109,-123},{105,-64,102,-116},{94,-95,85,-99},
            {74,-120,69,-83},{57,-142,54,-66}};
        int k=std::clamp(int(t),0,9);
        double f=sat(t-k);
        Vec3 p=form[k].point()*(1-f)+form[k+1].point()*f;
        double back=form[k].r*(1-f)+form[k+1].r*f;
        double sn=std::sin(angle),cs=std::cos(angle);
        double z=(p.z+back)*.5+(p.z-back)*.5*cs;
        Vec3 pos{p.x*sn,p.y,z+7*sn*sn*std::max(0.,cs)};
        if(male&&style==1)pos=pos*.965;
        return pos+normalized(Vec3{pos.x,pos.y,pos.z+11})*lift;
    }
    double hem(double angle)const{
        double a=std::abs(std::remainder(angle,2*pi));
        double forehead=(male&&style==2)?4.13:4.36;
        double swept=(male?.45:1.02)*(1.-fade(a/.56));
        double arc=.23*std::exp(-std::pow((a-1.59)/.24,2));
        return forehead-swept+1.67*fade((a-.47)/.88)-arc+2.76*fade((a-1.61)/.98);
    }
    void foundation(){
        constexpr int columns=72,rows=19;
        uint32_t top=m.add(metres(scalp(0,0)),.5,0,low,Hair,Head);
        uint32_t prev=0;
        for(int j=1;j<=rows;j++){
            double v=double(j)/rows;
            uint32_t line=uint32_t(m.vertices.size());
            for(int i=0;i<=columns;i++){
                double angle=i*(2*pi/columns);
                m.add(metres(scalp(angle,v*hem(angle))),.5+.5*std::cos(i*pi/3),v,root,Hair,Head);
                if(i){
                    if(j==1)m.tri(top,line+i-1,line+i);
                    else m.quad(prev+i-1,line+i-1,line+i,prev+i);
                }
            }
            prev=line;
        }
    }
    // Nonuniform locks are drawn from sculpted paths. Parallel-transport
    // the width direction to keep the flat side on the outside of curves.
    void lock(double side,uint32_t color,double flex,double depth,
              std::initializer_list<Knot> path,Vec3 face={},Mat material=Hair){
        const int edges=depth>.51?10:8;
        auto knot=[&](int j){return path.begin()[std::clamp(j,0,int(path.size())-1)];};
        int last=int(path.size())-1;
        Vec3 right{};
        uint32_t prev=0;
        int steps=last*3;
        for(int k=0;k<=steps;k++){
            int i=std::min(k/3,last-1);
            double t=k/3.-i,v=double(k)/steps;
            Knot a=knot(i-1),b=knot(i),c=knot(i+1),d=knot(i+2);
            Vec3 p=b.point(),q=c.point(),s=(q-a.point())*.5,u=(d.point()-p)*.5;
            Vec3 e=(q-p)*3-s*2-u,f=(p-q)*2+s+u;
            Vec3 pos=p+(s+(e+f*t)*t)*t;
            Vec3 dir=normalized(s+(e*2+f*(3*t))*t);
            Vec3 normal=length(face)>.1?face:Vec3{pos.x,pos.y+4,pos.z+12};
            Vec3 goal=normalized(cross(dir,normal));
            if(k==0)right=goal;
            else{
                Vec3 flat=right-dir*dot(right,dir);
                if(dot(flat,goal)<0)goal=-goal;
                right=normalized(flat*.67+goal*.33);
            }
            Vec3 front=normalized(cross(right,dir));
            double width=std::max(.11,b.r+(c.r-b.r)*t+
                          .5*t*(1-t)*((2*b.r-a.r-c.r)*(1-t)+(2*c.r-b.r-d.r)*t));
            uint32_t row=uint32_t(m.vertices.size());
            for(int j=0;j<edges;j++){
                double angle=2*pi*j/edges;
                double x=std::sin(angle),z=std::cos(angle);
                Vec3 pt=pos+(right*x+front*(z*depth))*width;
                pt.x*=side;
                m.add(metres(pt),.5+.5*x,v,color,material,Head,flex*fade(v));
            }
            if(k){
                for(int j=0;j<edges;j++){
                    int h=(j+1)%edges;
                    if(side>0)m.quad(prev+j,prev+h,row+h,row+j);
                    else m.quad(prev+j,row+j,row+h,prev+h);
                }
            }
            if(!k||k==steps)for(int j=1;j<edges-1;j++){
                if((k>0)==(side>0))m.tri(row,row+j+1,row+j);
                else m.tri(row,row+j,row+j+1);
            }
            prev=row;
        }
    }
    void comb(){
        // Shingled broad panels run from the whorl over the skull to the
        // temple and taper behind the ears. Roots and ends stay confined.
        bool tied=male&&style==2;
        for(int i=-12;i<12;i++){
            double a=(i+.5)*pi/12,h=hem(a);
            double bend=.055*std::sin(2*a)+.018*std::cos(5*a);
            auto p=[&](double v,double w,double air){
                Vec3 point=scalp(a+bend*std::sin(v*pi),h*v,air);
                return Knot{point.x,point.y,point.z,w};
            };
            lock(1,(i%4==0?low:i%3==0?silk:mid),0,.26,
                 {p(.013,1,0),p(.19,6,1),p(.39,12,2),p(.61,16,2.4),p(.8,15,1.6),
                  p(.9,13,-.84),p((tied?.99:1.)-.009*std::cos(i*3.7),4,-3.)});
        }
    }
    void curtains(){
        // Arc from centre part to the top of the ear, overlapping the
        // darker layer. The two curtains part at slightly different heights.
        for(double s:{-1.,1.}){
            double k=s<0?-3:1;
            lock(s,mid,.08,.42,{{75,69,35,6},{104,34,33,17},{114,1,10,16},
                   {111,-26,-21,11},{99,-52,-62,5},{80,-82,-87,.1}});
            lock(s,silk,.12,.43,{{87,59,40,4},{105,27,39,10},{113,-2,22,8},
                   {113,-22,0,6},{108,-31,-29,2},{105,-45,-44,.1}});
            lock(s,low,.04,.35,{{7,92,12,4},{42,77,54,22},{73,54,74,27},
                    {93,23,59,22},{104,-14,37,10},{108,-27,0,4},{103,-33,-18,.17}});
            lock(s,mid,.05,.32,{{4,102,29,3},{22,91,66,18},{53,62,86,24},
                    {81,24,81,23},{100,-8,55,11},{109,-24,23,6},{111,-29,-7,.17}});
            lock(s,silk,.08,.29,{{3,99,42,3},{13,81,83,14},{34,48,105,21},
                    {65,14+k,101,18},{89,-8+k,74,11},{106,-30+k,34,.2}});
            lock(s,light,.07,.26,{{4,92,60,1},{24,72,94,6},{55,45,104,9},
                    {83,11,86,7},{98,-17,61,.1}});
            lock(s,mid,.13,.29,{{1,93,58,2},{9,72,95,11},{24,43,111,11},
                    {47,15+k,112,10},{72,-7+k,96,6},{92,-28+k,66,.1}});
            // Narrow floating edge ribbons break the hairline.
            lock(s,silk,.19,.51,{{2,82,72,.4},{10,54,109,2.6},{23,26,118,2.7},
                    {47,2+k,113,1.8},{69,-13+k,101,.1}});
            lock(s,silk,.08,.39,{{5,107,28,1},{41,96,55,6},{79,67,60,11},
                    {96,35,56,8},{106,-14,36,.2}});
            // A fine outer layer bridges the temple and the top of the ear.
            lock(s,mid,.06,.34,{{25,96,25,1},{53,87,60,13},{77,64,76,16},
                 {100,22,66,13},{112,-5,37,10},{115,-22,4,5},{109,-26,-23,.17}});
            lock(s,silk,.082,.53,{{15,98,40,.5},{40,81,88,2.1},{71,47,93,2.6},
                 {93,12,78,2.21},{106,-14,50,1.32},{111,-23,24,.13}});
            lock(s,light,.10,.42,{{11,104,38,.25},{23,81,91,2.4},{51,50,110,2.7},
                 {76,15,97,2.3},{97,-10,67,1.41},{106,-23,46,.11}});
            lock(s,mid,.07,.52,{{9,106,19,.21},{48,100-s,37,1.43},{80,81-2*s,53,1.2},
                 {102,46,48,.77},{111,7,39,.12}});
            lock(s,mid,.56,.49,{{91,10,51,4},{96,-26,50,8},{97,-63,44,7},
                    {91,-101,51,5.1},{82,-132+k,60,3.1},{71,-155+k,56,.1}},{.59,0,1});
            lock(s,light,.61,.35,{{94,-3,56,2},{94,-29,57,3.4},{94,-56,54,3.5},
                    {92,-93,58,2.8},{84,-125,65,1.4},{77,-140,64,.1}},{.54,0,1});
            lock(s,low,.59,.51,{{99,-23,41,3},{101,-54,37,5},{98,-90,34,4.2},
                    {88,-128,43,2.1},{80,-145+k,45,.1}},{.7,0,1});
            lock(s,silk,.65,.63,{{94,-13,61,1},{90,-44,64,1.5},{87,-76,61,1.2},
                    {83,-103,66,.8},{80,-116,67,.1}},{.8,0,1});
            lock(s,silk,.6,.62,{{94,8,76,.8},{106,-19,56,1.36},{109,-51,41,1.17},
                    {107,-70,39,.71},{109,-88,45,.1}},{.8,0,1});
            lock(s,mid,.65,.63,{{96,-27,49,1},{107,-57,46,1.46},{106,-85,44,1.04},
                    {100,-114,51,1.2},{91,-131,63,.1}},{.8,0,1});
        }
        lock(-1,light,.081,.43,{{4,97,49,1},{12,86,83,2},{20,57,110,2.2},
                 {39,33,116,1.8},{60,12,110,1.2},{79,-4,95,.16}});
        lock(1,silk,.29,.45,{{1,79,78,.4},{7,56,108,1.5},{17,31,120,1.5},
                  {35,6,118,.84},{53,-4,110,.15}});
        lock(-1,mid,.28,.53,{{1,76,83,.4},{5,53,108,2.8},{11,31,118,2.35},
                {23,9,120,2.4},{36,-9,118,1.7},{42,-26,113,.12}});
        lock(-1,light,.23,.59,{{3,66,93,.4},{6,45,114,1.2},{9,24,118,1},
                {14,10,117,.6},{24,-3,117,.1}});
    }
    void pony(){
        // Thin secondary locks around the part and the ear. Their sections
        // narrow independently of the long tresses underneath.
        lock(1,mid,.20,.45,{{7,98,53,1},{29,84,90,4},{53,53,107,4.5},
                {56,8,111,4.6},{76,-21,96,3.3},{82,-42,84,2.7},{77,-58,80,.16}});
        lock(1,silk,.25,.31,{{3,89,69,.7},{9,61,106,2.1},{20,33,116,2.4},
                {29,4,114,2.4},{28,-16,111,1.6},{24,-29,108,.1}});
        lock(-1,mid,.28,.33,{{5,86,74,1.5},{5,61,106,4},{12,25,116,4.5},
                {22,-13,119,3.8},{28,-31,116,1.4},{27,-53,112,.14}});
        lock(-1,low,.47,.53,{{60,38,90,3},{74,2,92,6},{81,-39,82,4},
                {79,-83,81,4},{72,-129,84,3.4},{65,-153,86,.15}});
        lock(1,silk,.34,.35,{{34,92,63,1.6},{63,64,89,6},{82,22,94,5.25},
                {91,-16,85,5},{94,-62,72,4},{88,-110,67,3.9},{77,-143,66,2.6},{70,-157,62,.12}});

        // The lower border follows the curve behind each exposed ear.
        for(double s:{-1.,1.}){
            lock(s,mid,0,.4,{{101,10,-28,3},{108,-30,-31,14},{97,-64,-48,17},
                  {80,-92,-72,15},{46,-104,-104,9},{14,-114,-125,.16}});
            lock(s,silk,.08,.39,{{104,-17,-26,2},{104,-47,-37,5},{94,-79,-47,6},
                  {67,-98,-79,5},{39,-109,-112,.13}});
            lock(s,low,.15,.41,{{99,-25,-28,1},{98,-54,-27,2.41},{88,-79,-46,2.04},
                  {68,-99,-66,1.8},{41,-113,-94,.15}});
        }
        for(double s:{-1.,1.})for(int j=0;j<5;j++){
            double u=j/4.;
            lock(s,j%2?mid:silk,.012,.34,
                {{20+44*u,55-48*u,-88,8},{35+55*u,17-56*u,-122+46*u,22},
                {34+48*u,-42-41*u,-122+34*u,19},{23+28*u,-86-20*u,-124+16*u,16},
                {8+12*u,-115,-121,9}},{.4,0,-1});
        }
        lock(1,silk,.6,.39,{{45,-77,-91,.6},{33,-103,-123,6},{30,-139,-135,9},
            {49,-165,-135,10},{38,-203,-126,7},{15,-218,-119,3},{8,-237,-116,.1}},{1,0,-1});
        lock(1,mid,.56,.42,{{35,-76,-95,1},{31,-103,-120,6},{47,-130,-124,5},
            {51,-160,-121,4},{44,-187,-117,3},{27,-209,-114,.1}},{1,0,-1});
        // Gathered nape, elastic band, then a flared, gently curved brush.
        lock(1,mid,0,.9,{{0,-64,-101,16},{0,-88,-114,37},{0,-119,-126,24},
                           {0,-148,-139,27}},{0,0,-1});
        lock(1,0xab9589,0,.95,{{0,-107,-122,30},{0,-113,-124,31},
                         {0,-121,-128,30},{0,-125,-130,29}},{0,0,-1},Trim);
        for(int i=0;i<12;i++){
            double a=2*pi*i/12.,x=std::cos(a),z=std::sin(a);
            double len=19*std::sin(3*a)+12*std::cos(5*a);
            lock(1,z>.25?low:i%2?mid:silk,1,.53,
               {{15*x,-119,-127+12*z,7},{25*x,-144,-143+19*z,17},
                {11+31*x,-170,-147+24*z,16},{-9+32*x,-211,-122+22*z,16},
                {-17+27*x,-262+len*.48,-131+17*z,12},{-2+33*x,-311+len,-165+24*z,.17}},
                {x,0,z});
        }
        for(double s:{-1.,1.}){
            lock(s,light,1,.51,{{14,-119,-126,1},{36,-139,-145,5},{47,-182,-158,7},
                    {43,-236,-171,5},{31,-276,-169,2},{35,-304,-180,.1}},{.8,0,-1});
            lock(s,mid,1,.54,{{18,-119,-126,1},{39,-139,-144,2},{53,-167,-158,2.3},
                    {59,-211,-161,1.6},{52,-255,-171,.1}},{.8,0,-1});
        }
    }
    void bob(){
        // Chin-length graduated hem, tucked inwards at the ends.
        for(double s:{-1.,1.}){
            for(int j=0;j<12;j++){
                double a=1.046+j*.177;
                double x=std::sin(a),z=std::cos(a);
                double h=-132.-18*z-3*std::sin(4.5*j);
                auto p=[&](double lat,double w){
                    Vec3 pos=scalp(a,lat,4);
                    return Knot{pos.x,pos.y,pos.z,w};
                };
                lock(s,j%4==1?silk:j%3?mid:low,.78,.46,
                    {p(1.3,9),p(2.8,19),p(4.6,21),
                     {121*x,-41,130*z-6,19},{123*x,-88,134*z-4,19},
                     {116*x,h+8,126*z-7,16},{108*x,h-4,117*z-6,6},
                     {105*x,h-7,116*z-7,.2}},{x,0,z});
            }
            // Dense straight, cut bangs. Deliberate notch just off centre.
            for(int j=0;j<6;j++){
                double x=6.5+14*j,h=(j>3?-20.:-12.)-(s>0?4.:0.)+3*std::cos(j*2.3);
                double z=119-.0047*x*x;
                lock(s,j%2==0?mid:silk,.15,.43,
                    {{.31*x,103,31,4},{.7*x,76,71+.21*(z-91),13},
                     {.97*x,40,z-6,13},{x,7,z,10},
                     {x+1,h,z-5,6.6},{x+2.3,h-6,z-5.2,.1}});
            }
            for(int j=0;j<4;j++){
                double u=9+16*j;
                lock(s,light,.21,.49,{{u*.7,74,79,.5},{u,40,119-u*u*.0046,1.76},
                     {u+1,8,123-u*u*.0044,1.45},{u+4,-24+4*std::cos(u),117-u*u*.0044,.1}});
            }
            lock(s,light,.84,.39,{{72,37,81,4},{86,7,81,7},{95,-45,75,7},
                    {95,-92,74,5},{91,-124,77,4},{87,-151,67,.15}},{.7,0,1});
        }
    }
    void waves(){
        // Voluminous back layers hang clear of the shoulder blades.
        for(double s:{-1.,1.})for(int j=0;j<12;j++){
            double a=1.17+.174*j,x=std::sin(a),z=std::cos(a);
            double dz=21*std::sin(2.74*j),len=39*std::sin(j*2.3+s);
            auto p=[&](double t,double w){
                Vec3 point=scalp(a,t,5);return Knot{point.x,point.y,point.z,w};
            };
            lock(s,j%4==0?low:j%3?mid:silk,1,.54,
                {p(1.6,8),p(3.2,19),p(5,21),{123*x,-73,128*z-9,21},
                {138*x,-160,102*z-89+dz,23},{131*x+12,-235,52*z-141,21},
                {139*x-12,-306,45*z-153+dz,19},{135*x,-391+len*.4,41*z-126,14},
                {110*x+9,-476+len,61*z-146,.1}},{x*.46,0,-1});
        }
        for(double s:{-1.,1.})for(int j=0;j<4;j++){
            double k=j*9;
            lock(s,j%2?silk:mid,1,.48,
                {{73,58,68,5},{95+k*.36,4,72-k,16},{101+k*.5,-74,72-k,16},
                 {88+k,-138,76+.28*k,14},{105+k*.83,-206,125-.36*k,16},
                 {91+k,-289,161-k*.58,12},{100+k,-352.-j*7,172-k,.18}},{.4,0,1});
        }
        for(int j=0;j<4;j++){
            double k=j*14;
            lock(1,j%2?mid:silk,.23,.31,
                {{-49,72,51,5},{-24,67+k*.51,98-k*.41,14},{22,24+k,119-k*.4,16},
                {65,-7+k,101-k*.41,16},{99,-39+k,74-k*.38,12},{109,-71+k,38,.16}});
        }
        lock(1,light,.41,.39,{{-46,72,63,.2},{-19,52,106,2},{23,15,122,1.84},
                 {66,-15,106,1.5},{91,-45,87,.16}});
        lock(-1,silk,.34,.42,{{39,74,77,6},{63,51,94,14},{88,1,87,15},
                   {94,-55,68,13},{87,-102,77,.17}});
    }
    void shortCut(){
        // Diagonal part. Ends break into narrow points over the temples.
        for(int i=0;i<9;i++){
            double j=i*9.,w=std::sin(i*1.9);
            lock(1,i%3==0?silk:i%2?mid:low,.21,.44,
               {{-51,87,36-i*4.,7},{-39+j*.5,64+j*.6,90-j*.67,14},
                {-28+j,30+j*.71,118-.36*j,17},{-13+1.21*j,1+j*.46,120-j*.34,15},
                {10+j*1.12,-25+j*.35,117-.55*j,8},{24+j,-36+j*.47+6*w,115-.74*j,.1}});
        }
        for(int i=0;i<5;i++){
            double a=i*13.;
            lock(1,i%2?silk:mid,.21,.44,{{-51,87,36-i*4.,1},{-39+a*.5,64+a*.6,90-a*.67,4},
                 {-22+a,29+a*.65,126-.43*a,4},{-4+1.21*a,-5+a*.46,124-a*.38,3},
                 {16+a*1.12,-27+a*.35,116-.59*a,1.9},{23+a,-38+a*.41,114-.74*a,.1}});
        }
        for(int i=0;i<4;i++){
            double l=9.*i;
            lock(-1,i%2?mid:light,.16,.41,{{42,97,21,4},{49+l*.53,64,86-l,15},
                {62+l,19,97-l,17},{76+l,-11,88-l*1.33,13},{93+l*.62,-39,63-l*1.8,.13}});
        }
        for(double s:{-1.,1.}){
            lock(s,mid,.22,.62,{{84,38,54,8},{98,0,55,15},{97,-31,47,9},
                    {96,-68,36,.13}},{.8,0,1});
            for(int j=0;j<6;j++){
                auto p=[&](double t,double bend,double width){
                    Vec3 pos=scalp(1.13+j*.23+bend,t,5);
                    return Knot{pos.x,pos.y,pos.z,width};
                };
                lock(s,j%2?low:mid,.18,.42,
                    {p(2,0,4),p(4.1,.06,20),p(5.2,.14,15),p(6.15+j*.44,.4,.12)});
            }
        }
    }
    void spikes(){
        // Broken textured crop. The crown stands up, the lower layers
        // turn gradually back above the ears, leaving the hairline visible.
        for(double s:{-1.,1.}){
            for(int j=0;j<12;j++){
                double a=.94+.197*j;
                auto p=[&](double t,double bias,double air,double width){
                    Vec3 point=scalp(a+bias,t,air);
                    return Knot{point.x,point.y,point.z,width};
                };
                double k=std::cos(j*3.8+s),bend=.24+.14*k;
                lock(s,j%3?mid:low,.13,.44,
                    {p(2.6,0,-4,7),p(4.4,.03,1,19),p(5+.44*k,.14,4,14),
                     p(4.68+.95*k,bend,9+7*k,.16)});
                lock(s,j%3==0?silk:mid,.27,.51,
                    {p(3.6,0,-4,10),p(3,bend*.3,6,22),p(2.47,bend*.71,16,15),
                     p(1.22+.55*k,bend,29+11*k,.13)});
            }
        }
        for(int i=-3;i<=3;i++){
            double x=23*i,z=115-x*x*.0044;
            double k=std::cos(i*3.9);
            lock(1,i%3?silk:mid,.26,.63,{{x*.71,87,45,12},{x*.87,65,z-19,22},
                    {x,44,z,21},{x+14,24,z+4,13},{x+28,-2+13*k,z+4,.17}});
            lock(1,i%2?low:mid,.24,.71,{{x,47,85-x*x*.007,7},{x,79,84-x*x*.006,20},
                    {x+12,102-x*x*.004,71-x*x*.004,14},{x+34,138-x*x*.007+k*15,43+12*k,.14}});
        }
        for(int i=-2;i<=2;i++){
            double x=22*i;
            lock(1,i%2?mid:silk,.24,.68,{{x,88,-13,14},{x+4,114-x*x*.004,-10,17},
                {x-4,129-x*x*.007,-12,11},{x-19,151-x*x*.007+14*std::sin(i*4.),-24,.15}});
        }
    }
    void knot(){
        for(double s:{-1.,1.}){
            for(int i=0;i<5;i++){
                double k=10*i;
                lock(s,i%2?silk:mid,.06,.39,{{56+k*.7,31-k*.83,81-.5*k,6},
                    {90+.52*k,51-k,32-k*.76,15},{84+k*.34,69-k,-36-k,16},
                    {43+k*.3,86-k*.52,-85-k*.43,15},{13,91,-87,8}});
            }
            lock(s,mid,.43,.4,{{87,23,53,6},{97,-10,52,11},{98,-51,45,7},
                 {94,-93,55,.14}},{.73,0,1});
        }
        lock(1,0x362b2c,0,.95,{{0,69,-79,28},{0,92,-99,29},{0,99,-104,28}},
             {0,0,-1},Trim);
        for(int j=0;j<7;j++){
            double a=j*.88;
            auto p=[&](double t,double width){
                double radius=36+12*std::sin(2*t+a);
                return Knot{radius*std::cos(t),121+radius*std::sin(t),-111+21*std::cos(t+a),width};
            };
            lock(1,j%2?mid:low,.07,.83,{p(a,8),p(a+.78,16),p(a+1.51,18),
                p(a+2.33,15),p(a+3.14,12),p(a+3.92,.2)},{0,0,-1});
        }
        lock(1,mid,0,.83,{{0,84,-85,20},{0,119,-108,35},{0,141,-115,18}},
             {0,0,-1});
    }
};
} // namespace coiffure

inline void hair(Mesh& m,bool male,int style){
    coiffure::Cut cut{m,male,style};
    cut.foundation();
    cut.comb();
    if(male){
        if(style==1)cut.spikes();
        else if(style==2)cut.knot();
        else cut.shortCut();
    }else{
        if(style==1)cut.bob();
        else if(style==2)cut.waves();
        else {cut.curtains();cut.pony();}
    }
}

// Reduced strand dynamics. Three linked masses represent progressively
// softer material between the pinned root and the tip. Motion is evaluated
// in bind space so it composes with skeletal skinning without world drift.
struct HairMotion {
    std::array<Vec3,3> bend{},speed{};
    double wetness=0,immersion=0,time=0;
    void advance(double dt,double wind,double wet,double water,Vec3 accel){
        using coiffure::sat;
        if(!(dt>0)||!std::isfinite(dt))return;
        dt=std::min(.25,dt); wind=sat(wind); water=sat(water); wet=sat(wet);
        double norm=length(accel);
        if(norm>28)accel*=28/norm;
        int steps=int(std::ceil(150*dt));
        double h=dt/steps;
        for(int step=0;step<steps;step++){
            time+=h;
            wetness+=(wet-wetness)*-std::expm1(-6*h);
            immersion+=(water-immersion)*-std::expm1(-9*h);
            Vec3 gust{.59+.32*std::sin(4*time)+.27*std::sin(time*9.4),
                      .13*std::sin(time*6.4),-.24+.17*std::cos(time*5)};
            Vec3 drive=gust*(wind*9*(1-.61*immersion))+Vec3{0,8.2*immersion-1.34*wetness,0};
            auto old=bend;
            for(int i=0;i<3;i++){
                Vec3 prev=i?old[i-1]:Vec3{};
                Vec3 next=i==2?old[i]:old[i+1];
                Vec3 restoring=(prev+next-old[i]*2)*122-old[i]*(65+13*(2-i));
                double mass=1+.46*wetness;
                Vec3 force=restoring+drive*(.41+.3*i)-accel*(.34+.13*i)*mass
                           -speed[i]*(11+6*wetness+26*immersion);
                speed[i]+=force*(h/mass);
                bend[i]+=speed[i]*h;
            }
        }
    }
    Vec3 move(const Vertex& v)const{
        using coiffure::fade;
        if(v.mat!=Hair||v.flex<=0)return v.p;
        double a=v.flex*3;
        int i=std::min(2,int(a));
        Vec3 prev=i?bend[i-1]:Vec3{};
        Vec3 d=prev+(bend[i]-prev)*(a-i);
        // Smooth stop on lateral acceleration, with shorter travel at the
        // fringe. Keep the lock on its original side of the neck or chest.
        Vec3 p=v.p;
        double reach=.012+.08*fade((1.55-p.y)/.30);
        d*=reach/std::sqrt(reach*reach+dot(d,d));
        double q=fade((1.54-p.y)/.23);
        d.y*=.24+.63*q;
        d.x*=.6+.4*q;
        d.z*=.19+.41*q;
        if(p.z>0)d.z=std::max(d.z,-.002-.011*q);
        if(p.z<-.08)d.z=std::min(d.z,.006+.018*q);
        return p+d;
    }
};
} // namespace atelier
