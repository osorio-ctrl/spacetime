#pragma once
#include "body.hpp"

namespace atelier::tailor {
using Color=uint32_t;
constexpr double turn=6.283185307179586;
// Coordinated palettes in menu order. The hem is the pleated overskirt;
// every look also has separate, fully opaque leg garments underneath.
enum Cut { School, Knit, Suit, Bib, Marine, Moto, Apron, Team, Vest, Wrap, Shell, Raincoat, Double, Travel, Quilt, Show, Ice };
struct Look {Color coat,shirt,trousers,accent,shoes;Cut cut;double hem;};
constexpr Look looks[]={
 {0x33497b,0xfff8e7,0x282e49,0xd84954,0x472e33,School,.632},
 {0xa25c36,0xffe4bb,0x473442,0x6a8273,0x65362a,Knit,.598},
 {0x292b46,0x485773,0x222036,0xadc7db,0x202131,Suit,0},
 {0x498869,0xffedcc,0x374d4b,0xf5ba55,0x9c603e,Bib,.648},
 {0x457dad,0xfff7ee,0x253d65,0xd7474b,0xf1eee4,Marine,.661},
 {0x39394b,0x242939,0x464b51,0x8ce1c2,0x252430,Moto,0},
 {0xb65772,0xffeaca,0x663e56,0xffbaad,0x793943,Apron,.587},
 {0xa3343e,0xffefd8,0x263341,0xf5b753,0xb33343,Team,0},
 {0x655446,0xfbe7cf,0x3b3945,0xce9960,0x533327,Vest,.628},
 {0xb96082,0xffd6d6,0x493352,0xefba56,0x622f47,Wrap,.618},
 {0xe17a32,0x273b4b,0x363f4a,0xf4d58b,0x433635,Shell,0},
 {0xe3ac35,0x2f4c5d,0x32384e,0xfff3d4,0x294866,Raincoat,0},
 {0x466165,0xe9ece1,0x333640,0xcc9a59,0x362b2c,Double,0},
 {0x3d887f,0xe2f2d9,0x283e44,0xf3b561,0x553432,Wrap,.609},
 {0x51498c,0xffe5d2,0x302749,0xee5954,0x32264b,Wrap,.668},
 {0x4f77a1,0xe7d8b5,0x355574,0xf0964c,0xe5dcc3,Bib,0},
 {0x8d9b9a,0xf0efdc,0x465159,0x294653,0xe6e3d6,Travel,0},
 {0x258b90,0xf9f7e5,0x233749,0xb9e06a,0xf3f2f1,Team,.693},
 {0x932f46,0xfcead9,0x34293c,0xe09e6f,0x442a2a,Quilt,0},
 {0x59398d,0x342245,0x251b31,0xffcf5b,0x231d38,Show,.62},
 {0x6dafc8,0xf2f9ff,0x294363,0xc0f4f2,0xe6f2ff,Ice,.669},
 {0x20334a,0xfff4da,0x182234,0xe1b15e,0x1e1e2e,Suit,.594}
};

struct Dress {
    Mesh& m;
    bool male;
    int id;
    Look l;
    static constexpr Color brass=0xe6b564;
    using Ring=anatomy::Section;
    static double smooth(double a,double b,double x){return anatomy::smooth(a,b,x);}
    bool skirt()const{return !male&&l.hem>0;}
    static Weight spine(double y){
        if(y<1.13)return {Pelvis,Spine,smooth(.975,1.115,y)};
        return {Spine,Chest,smooth(1.13,1.265,y)};
    }
    // Profile shared by cloth, placket, lapels and fasteners. Body curves
    // use standard landmarks, rather than an independently posed mannequin.
    Ring body(double y)const{
        double waist=1.-smooth(.0,.174,std::abs(y-1.066));
        double hip=1.-smooth(.915,1.068,y);
        double shoulder=smooth(1.30,1.386,y);
        double puff=l.cut==Quilt?.022:l.cut==Shell||l.cut==Raincoat?.012:0.;
        double x=(male?.167:.150)-waist*(male?.025:.029)+hip*(male?.006:.024)
                  +shoulder*(male?.020:.015)+puff;
        double z=(male?.104:.101)-waist*.023+hip*.006+puff;
        double neck=smooth(1.376,1.421,y);
        return {0,.005*smooth(1.08,1.254,y),x*(1-neck)+.062*neck,z*(1-neck)+.059*neck,spine(y)};
    }
    template<class Profile>
    void tube(std::initializer_list<double> rows,Profile fn,Color color,Mat mat=Cloth,
              double ease=0,double flex=0,int segments=20,bool close=false){
        uint32_t start=uint32_t(m.vertices.size());
        int k=0;
        for(double y:rows){
            auto r=fn(y);
            for(int j=0;j<segments;j++){
                double a=turn*j/segments;
                m.add({r.x+(r.rx+ease)*sin(a),y,r.z+(r.rz+ease)*cos(a)},
                    double(j)/segments,double(k)/(rows.size()-1),color,mat,r.w,flex);
            }
            ++k;
        }
        for(int j=0;j<segments;j++){
            uint32_t a=start+j,b=start+(j+1)%segments;
            for(int i=1;i<k;i++){
                m.quad(a,b,b+segments,a+segments);
                a+=segments;b+=segments;
            }
        }
        if(close){
            uint32_t end=start+(k-1)*segments;
            for(int j=1;j<segments-1;j++){
                m.tri(start,start+j+1,start+j);
                m.tri(end,end+j,end+j+1);
            }
        }
    }
    void belt(double bottom,double top,Color color,double extra=.005,Mat mat=Trim){
        tube({bottom,.5*(bottom+top),top},[&](double y){return body(y);},color,mat,extra,.045,32);
    }
    // A shaped strip across the front shell. The endpoints give half-width
    // and centre at either height. Adjacent rows follow the spine weights.
    void panel(double y0,double y1,double x0,double x1,double w0,double w1,Color color,
               double lift=.006,Mat material=Trim,double flex=.05){
        int n=std::max(1,int(std::ceil((y1-y0)*66)));
        int cols=std::clamp(int(std::ceil(95*std::max(w0,w1))),1,10);
        for(int j=0;j<=n;j++){
            double t=double(j)/n,y=y0+t*(y1-y0),w=w0+t*(w1-w0),cx=x0+t*(x1-x0);
            auto b=body(y);
            for(int i=0;i<=cols;i++){
                double u=double(i)/cols,x=cx+(2*u-1)*w;
                double z=b.z+lift+b.rz*sqrt(std::max(.015,1.-x*x/(b.rx*b.rx)));
                uint32_t v=m.add({x,y,z},u,t,color,material,b.w,flex);
                if(j&&i)m.quad(v-cols-2,v-cols-1,v,v-1);
            }
        }
    }
    void gem(double x,double y,double r,Color c,double offset=.014){
        panel(y-r,y,x,x,.0008,r,c,offset,Metal);
        panel(y,y+r,x,x,r,.0008,c,offset,Metal);
    }
    void shoe(int side){
        bool tall=id==11||id==18||id==10||id==1||id==19;
        double width=male?.053:.048;
        auto form=[&](double y){
            double rise=smooth(.041,.124,y);
            double shaft=smooth(.125,.278,y);
            return Ring{side*.106,.050-rise*.053-.01*shaft,width-.008*rise+.020*shaft,
                    .119-.069*rise+.022*shaft,Weight(side<0?FootL:FootR,side<0?ShinL:ShinR,smooth(.079,.152,y))};
        };
        tube({.004,.011,.027},form,id==7||id==16||id==17||id==15?0xfff2dd:0x211f2c,Sole,.003,0,18,true);
        tube({.024,.043,.063,.078,.095,.11,.13},form,l.shoes,Leather,0,0,18,true);
        if(tall){
            tube({.111,.154,.221,.26,.293},form,l.shoes,Leather,.003,.015,18);
            tube({.271,.286,.30},form,l.shirt,Trim,.006,.025,18);
        }
        tube({.030,.037},form,l.accent,Trim,.0017,0,18);
        tube({.098,.108},form,l.trousers,Leather,.003,0,18);
        tube({.071,.077},form,l.accent,Leather,.002,0,18);
        if(id==7||id==15||id==16||id==17||id==20){
            for(double y:{.064,.079,.093})
                tube({y,y+.006},form,l.shirt,Trim,.003,0,18);
        }
    }
    void limbs(int s){
        auto leg=[&](double y){
            auto b=anatomy::leg(male,s,y);
            double allowance=skirt()?.003:id==17?.008:.012;
            double flare=(id==15||id==12||id==16?.027:.011)*(1-smooth(.115,.49,y));
            double inset=.022*smooth(.795,.917,y);
            if(id==11||id==18||id==10||id==1||id==19)
                inset+=.011*(1.-smooth(.273,.32,y));
            b.rx+=allowance+flare-inset;b.rz+=allowance+flare-inset;
            return b;
        };
        tube({.077,.101,.128,.169,.206,.248,.287,.344,.410,.454,.478,.493,.531,.596,.665,.73,.80,.847,.88,.903,.922},
              leg,l.trousers,Cloth,0,skirt()?.015:.065,20,true);
        if(id==17||id==7||id==16||id==10){
            tube({.138,.161},leg,l.accent,Trim,.003,.04);
            tube({.168,.176},leg,l.shirt,Trim,.003,.04);
        }
        shoe(s);
        bool shortArm=anatomy::shortSleeves(id);
        bool wide=l.cut==Wrap||l.cut==Quilt||l.cut==Shell;
        bool insert=l.cut==Vest||l.cut==Bib||l.cut==Apron||id==7;
        auto sleeve=[&](double y){
            auto b=anatomy::arm(male,s,y);
            double dr=.009+(wide?.013:.003);
            if(shortArm)dr+=.014*(1.-smooth(1.178,1.26,y));
            if(l.cut==Wrap)dr+=.021*(1.-smooth(.89,1.246,y));
            if(!shortArm&&l.cut!=Wrap)dr*=.55+.45*smooth(.883,.957,y);
            // Soft compression folds above the cuff and on either side of the elbow.
            if(!shortArm)dr+=.0034*std::sin(165*y)*(1.-smooth(.012,.085,std::abs(y-1.079)))
                             +.004*std::sin(185*y)*(1.-smooth(.012,.056,std::abs(y-.956)));
            b.rx+=dr;b.rz+=dr;
            if(y>1.378){
                double cap=smooth(1.378,1.411,y);
                b.x*=1.-.54*cap;
                b.rx*=1.-.93*cap;b.rz*=1.-.94*cap;
            }
            return b;
        };
        Color textile=insert?l.shirt:l.coat;
        if(shortArm)tube({1.178,1.207,1.245,1.28,1.32,1.358,1.38,1.39,1.399,1.405,1.411},
                         sleeve,textile,Cloth,0,.075,20,true);
        else tube({.884,.905,.934,.945,.955,.965,.973,.986,1.015,1.038,1.048,1.058,1.073,1.083,1.092,1.103,1.116,1.131,1.153,1.19,1.226,1.26,1.29,1.32,1.358,1.38,1.39,1.399,1.405,1.411},
                  sleeve,textile,Cloth,0,.067,20,true);
        double hem=shortArm?1.178:.884;
        tube({hem-.001,hem+.013,hem+.03},sleeve,insert?l.coat:l.shirt,Trim,.003,.10);
        tube({hem+.033,hem+.039},sleeve,l.accent,Trim,.003,.09);
        if(id==7||id==10||id==17||id==16||id==18){
            tube({1.254,1.279,1.31},sleeve,insert?l.coat:l.shirt,Trim,.003,.064);
            tube({1.236,1.246},sleeve,l.accent,Trim,.003,.064);
        }
    }
    // Build pleats and piping from the same scalloped rings. Each side
    // follows its thigh, sharing load at the centre front and back.
    void overskirt(){
        bool shortCoat=!skirt();
        if(shortCoat&&l.cut!=Raincoat&&l.cut!=Double&&l.cut!=Show&&l.cut!=Wrap)return;
        double bottom=shortCoat?(l.cut==Wrap?.755:.724):l.hem;
        constexpr int samples=64;
        constexpr double rows[]={0,.08,.13,.22,.37,.53,.67,.80,.89,.92,.938,.962,.982,1};
        Color mainColor=(id==0||id==8||id==4||id==17)?l.trousers:l.coat;
        for(int i=0;i<int(std::size(rows));i++){
            double t=rows[i],y=1.027+t*(bottom-1.027);
            double open=smooth(1.027,.896,y);
            Color color=i==10||i==13?l.accent:i==12?l.shirt:mainColor;
            for(int j=0;j<samples;j++){
                double a=turn*j/samples;
                double wave=cos(a*(id==0||id==8||id==17?16:8));
                double fold=wave*t*(shortCoat?.003:.011);
                double rx=.148+.051*open+t*t*(shortCoat?.013:.058);
                double rz=.099+.056*open+t*t*(shortCoat?.017:.063);
                double x=(rx+fold)*sin(a);
                double z=(rz+fold)*cos(a);
                Weight w(Pelvis,x<0?ThighL:ThighR,smooth(.94,.811,y));
                if(y<.811)w=Weight(ThighL,ThighR,smooth(-.047,.047,x));
                double edge=sin(8*a)*t*t*.004;
                if(l.cut==Show)edge+=t*t*cos(a)*.045;
                uint32_t v=m.add({x,y+edge,z},double(j)/samples,t,color,Cloth,w,t*t*.70);
                if(i){
                    uint32_t a1=v-samples,b1=j?a1-1:a1+samples-1;
                    m.quad(a1,b1,b1+samples,v);
                }
            }
        }
        belt(1.018,1.055,l.accent,.015,Leather);
    }
    void neckwear(){
        bool warm=l.cut==Quilt||l.cut==Knit||l.cut==Shell||l.cut==Raincoat;
        auto collar=[&](double y){
            double r=warm?.077+.016*std::sin(49*(y-1.382)):.062;
            // Turn the upper edge inwards to meet the throat in every pose.
            double turnIn=smooth(warm?1.451:1.433,warm?1.457:1.44,y);
            r=r*(1.-turnIn)+.036*turnIn;
            return Ring{0,-.009*turnIn,r,r*.95,Weight(Chest,Neck,smooth(1.389,1.476,y))};
        };
        if(warm){
            Color c=l.cut==Knit?l.accent:l.shirt;
            tube({1.38,1.40,1.418,1.431,1.446,1.451,1.454,1.457},collar,c,Cloth,0,.14,24);
            tube({1.408,1.415},collar,l.accent,Trim,.005,.13,24);
            if(l.cut==Knit||l.cut==Quilt){
                panel(1.131,1.395,-.081,-.054,.031,.031,c,.022,Cloth,.40);
                panel(1.149,1.159,-.079,-.078,.031,.031,l.trousers,.028,Trim,.38);
            }
        }else{
            tube({1.391,1.42,1.438},collar,l.shirt,Trim,.002,0,26);
            tube({1.428,1.433,1.437,1.44},collar,l.accent,Trim,.004,0,26);
        }
    }
    void bow(){
        // Transverse, double-curved silk loops. A separate knot covers the
        // inner join. The ring at each outside edge turns back into the fold.
        double z=body(1.355).rz+.025;
        for(int side:{-1,1}){
            panel(1.266,1.351,.032*side,.005*side,.011,.008,l.accent,.018,Cloth,.17);
            panel(1.275,1.281,.029*side,.027*side,.011,.011,brass,.021,Trim,.17);
            constexpr int n=12;
            for(int j=0;j<=9;j++){
                double t=j/9.,round=std::sin(t*turn*.5);
                double ry=(.008+.018*std::sin(t*2.0))*(1.-.90*smooth(.80,1.,t));
                double rz=.007*(1.-t)+.014*round+.002;
                for(int i=0;i<n;i++){
                    double a=turn*i/n;
                    double x=side*(.004+.046*t);
                    double y=1.353+ry*std::sin(a)+.004*t;
                    double depth=z+.008*round+rz*std::cos(a);
                    auto v=m.add({x,y,depth},t,double(i)/n,l.accent,Cloth,Chest,.07);
                    if(i>1 && (j==0||j==9)){
                        if((j==9)==(side>0))m.tri(v-i,v,v-1);
                        else m.tri(v-i,v-1,v);
                    }
                    if(j){
                        uint32_t last=i?v-1:v+n-1;
                        if(side>0)m.quad(last-n,last,v,v-n);
                        else m.quad(v-n,v,last,last-n);
                    }
                }
            }
        }
        tube({1.338,1.341,1.35,1.358,1.366,1.369},[&](double y){
            double r=.013-.007*smooth(.01,.016,std::abs(y-1.353));
            return Ring{0,z+.01,r,r,Chest};
        },l.accent,Trim,0,.04,12,true);
        gem(0,1.353,.007,brass,.046);
    }
    void center(){
        bool lapel=l.cut==School||l.cut==Suit||l.cut==Double||l.cut==Show;
        if(lapel||l.cut==Knit||l.cut==Vest||l.cut==Marine){
            double tip=l.cut==Marine?1.259:1.19;
            panel(tip,1.393,0,0,.002,.064,l.shirt,.007);
            panel(1.392,1.421,0,0,.064,.04,l.shirt,.007);
            for(double s:{-1.,1.}){
                Color lap=l.cut==School||l.cut==Marine?l.shirt:l.trousers;
                panel(tip,1.339,0,.064*s,.003,.027,lap,.010);
                panel(1.339,1.393,.064*s,.05*s,.012,.027,lap,.012);
                panel(tip,1.336,0,.079*s,.002,.003,l.accent,.016);
                panel(1.35,1.396,.049*s,.042*s,.004,.025,l.shirt,.017);
                panel(1.396,1.411,.042*s,.03*s,.025,.021,l.shirt,.017);
                if(lapel){
                    panel(1.095,1.116,.067*s,.096*s,.019,.018,l.trousers,.008);
                    panel(1.099,1.119,.063*s,.092*s,.004,.004,l.accent,.012);
                }
            }
            if(l.cut==Vest){
                for(int j=0;j<3;j++)for(int k=0;k<2;k++)
                    gem((j-1)*.055,1.093+.059*k,.025,(k+j)%2?l.accent:l.shirt);
            }else if(male&&id!=21){
                panel(1.205,1.37,0,0,.021,.011,l.accent,.018,Cloth,.16);
                gem(0,1.365,.019,l.trousers,.021);
            }else bow();
            if(l.cut!=Vest)for(int j=0;j<3;j++){
                double x=l.cut==Double?.034:.0;
                gem(x,1.075+j*.047,.007,brass);
                if(x>0)gem(-x,1.075+j*.047,.007,brass);
            }
        }else if(l.cut==Wrap){
            panel(1.093,1.393,0,-.059,.024,.019,l.shirt,.008);
            panel(1.093,1.393,-.089,.059,.025,.018,l.shirt,.014);
            panel(1.095,1.393,-.103,.05,.006,.005,l.accent,.017);
            belt(1.011,1.108,l.trousers,.012);
            belt(1.048,1.069,l.accent,.018);
            gem(.04,1.058,.029,brass,.027);
            if(id==9){
                for(int i=0;i<5;i++)gem(.072+.024*std::cos(i*turn/5),1.243+.024*std::sin(i*turn/5),.013,l.accent);
                gem(.072,1.243,.011,l.shirt,.019);
                for(int i=0;i<4;i++)gem(.091-.009*i,1.187-.016*i,.006,l.shirt);
            }else if(id==13){
                // Bamboo stalk and pairs of tapered leaves on the tea tunic.
                panel(1.13,1.322,.068,.081,.002,.001,l.accent);
                for(int i=0;i<3;i++)for(int s:{-1,1}){
                    double y=1.134+.049*i+(s>0?.015:0),x=.068+.004*i;
                    panel(y,y+.021,x,x+s*.019,.001,.009,l.shirt,.009);
                    panel(y+.021,y+.033,x+s*.019,x+s*.027,.009,.001,l.shirt,.009);
                }
                panel(1.036,1.063,-.08,-.043,.022,.017,l.shirt,.026);
            }else{
                // Decorative double cord and geometric knot on the festival coat.
                for(double side:{-1.,1.}){
                    panel(1.12,1.36,.096*side,.081*side,.003,.003,l.accent,.009);
                    panel(1.12,1.36,.107*side,.092*side,.002,.002,l.shirt,.009);
                    panel(1.15,1.203,.028*side,.069*side,.012,.011,l.accent,.021);
                    panel(1.203,1.252,.069*side,.028*side,.011,.012,l.accent,.021);
                }
                gem(0,1.201,.038,l.shirt,.021);
                gem(0,1.201,.025,l.accent,.026);
            }
        }else if(l.cut==Bib||l.cut==Apron){
            for(double s:{-1.,1.}){
                panel(1.222,1.391,s*.067,s*.086,.017,.019,l.coat,.011,Cloth);
                gem(s*.067,1.245,.009,brass,.019);
            }
            panel(1.002,1.25,0,0,.125,.083,l.coat,.008,Cloth);
            panel(1.115,1.205,0,0,.047,.053,id==15?l.trousers:l.shirt,.013,Cloth);
            panel(1.19,1.202,0,0,.054,.054,l.accent,.018);
            belt(1.009,1.047,l.accent,.016);
            if(id==6){
                for(double s:{-1.,1.}){
                    panel(1.08,1.26,.107*s,.087*s,.011,.009,l.shirt,.013);
                    for(int j=0;j<6;j++)gem(s*(.119-.004*j),1.092+j*.03,.016,l.accent,.018);
                }
                gem(0,1.149,.025,l.accent,.018);
                gem(0,1.156,.013,l.coat,.022);
            }
            if(id==15)for(int j=0;j<3;j++)gem(-.026+.025*j,1.16,.008,j==1?0xe17056:l.shirt,.019);
        }else if(l.cut==Team){
            if(id==17){
                for(int i=0;i<3;i++)panel(1.082+.034*i,1.209+.034*i,-.111,.105,.014,.012,
                    i==1?l.accent:l.shirt,.010);
                for(int side:{-1,1})panel(1.299,1.396,side*.1,side*.056,.007,.007,l.accent,.010);
            }else for(double s:{-1.,1.}){
                panel(1.151,1.266,s*.021,s*.021,.01,.01,l.shirt);
                panel(1.247,1.263,s*.021-.009,s*.021-.009,.014,.014,l.shirt);
            }
            belt(.952,.97,l.shirt);belt(.974,.983,l.accent);
        }else if(l.cut==Ice){
            for(int k=-2;k<=2;k++){
                gem(k*.042,1.26+.023*std::abs(k),.018,l.shirt);
                gem(k*.042,1.211+.023*std::abs(k),.008,l.accent);
            }
            belt(1.037,1.08,l.shirt,.016);
        }else{
            bool slant=l.cut==Moto;
            if(l.cut==Quilt)for(int i=0;i<6;i++)belt(.98+.061*i,.989+.061*i,l.trousers,.005);
            if(l.cut==Shell||l.cut==Travel)belt(1.241,1.311,l.shirt,.007);
            panel(.928,1.387,slant?-.058:0.,slant?.06:0.,.009,.008,l.trousers,.012,Leather);
            panel(.929,1.386,slant?-.058:0.,slant?.06:0.,.002,.002,l.accent,.015,Metal);
            for(double s:{-1.,1.})panel(.993,1.066,.066*s,.102*s,.009,.008,l.trousers,.014);
            if(l.cut==Raincoat)for(int i=0;i<4;i++)gem(.022,1.036+.082*i,.009,brass,.018);
        }
    }
    void build(){
        auto torso=[&](double y){return body(y);};
        tube({.811,.834,.866,.89,.912,.935,.948,.97,.986,1.012,1.042,1.07},
             torso,l.trousers,Cloth,.001,.015,32,true);
        Color shirt=l.cut==Apron||l.cut==Bib?l.shirt:l.coat;
        tube({.92,.937,.955,.973,.991,1.012,1.033,1.056,1.083,1.104,1.131,1.156,1.183,1.208,
             1.232,1.26,1.284,1.316,1.34,1.362,1.38,1.391,1.401,1.411,1.421},
             torso,shirt,Cloth,.003,.046,32,true);
        if(!skirt()&&l.cut!=Raincoat&&l.cut!=Double&&l.cut!=Show&&l.cut!=Wrap)belt(.920,.943,l.trousers,.008);
        if(l.cut==Marine)for(int i=0;i<4;i++)belt(1.035+i*.048,1.052+i*.048,l.shirt,.006);
        overskirt();center();neckwear();
        for(int side:{-1,1})limbs(side);
    }
};
} // namespace atelier::tailor

namespace atelier {
inline void wardrobe(Mesh& m,bool male,int outfit){
    int id=std::clamp(outfit,0,21);
    tailor::Dress{m,male,id,tailor::looks[id]}.build();
}
}
