#pragma once
#include "mesh.hpp"
#include "depth.hpp"

namespace atelier::portrait {
constexpr double pi=3.14159265358979323846;
inline double sq(double x){return x*x;}
inline double bell(double x){return std::exp(-sq(x));}
inline uint32_t blend(uint32_t a,uint32_t b,double t){
    t=std::clamp(t,0.,1.);
    auto channel=[=](unsigned k){
        return uint32_t(.5+(1.-t)*((a>>k)&255u)+t*((b>>k)&255u))<<k;
    };
    return channel(0)|channel(8)|channel(16);
}

// Transverse sections. The chin turns under the jaw into a recessed
// submental plane, leaving room for the neck to join the occipital base.
struct Section {double radius,front,rear;};
inline Section profile(double y,bool male=false){
    struct Key {double y,x,z,back;};
    static constexpr Key k[]={
        {1.455,0,.075,.075},{1.456,.009,.081,.058},
        {1.460,.019,.085,.038},{1.466,.032,.088,.015},
        {1.476,.049,.090,-.025},{1.490,.069,.092,-.062},
        {1.499,.077,.094,-.076},{1.509,.084,.093,-.085},
        {1.520,.090,.094,-.091},{1.536,.094,.097,-.102},
        {1.550,.096,.097,-.108},{1.565,.098,.097,-.110},
        {1.580,.099,.098,-.111},{1.610,.100,.095,-.112},
        {1.640,.094,.085,-.105},{1.670,.073,.062,-.084},
        {1.690,.040,.031,-.056},{1.697,.022,.010,-.035},
        {1.700,0,-.012,-.012}
    };
    constexpr int last=int(sizeof k/sizeof *k)-1;
    y=std::clamp(y,k[0].y,k[last].y);
    int i=0;
    while(i<last-1&&y>k[i+1].y)++i;
    auto& a=k[std::max(0,i-1)];auto& b=k[i];
    auto& c=k[i+1];auto& d=k[std::min(last,i+2)];
    double span=c.y-b.y,t=(y-b.y)/span;
    auto smooth=[&](double Key::*p){
        double u=(c.*p-a.*p)*span/(c.y-a.y),v=(d.*p-b.*p)*span/(d.y-b.y);
        return b.*p+(c.*p-b.*p)*sq(t)*(3-2*t)+t*(1-t)*(u*(1-t)-v*t);
    };
    double jaw=male?bell((y-1.487)/.026):0;
    double r=smooth(&Key::x);
    return {r*(1+.127*jaw+(male?.202*bell((y-1.467)/.014):0.)),smooth(&Key::z)+.0028*jaw,smooth(&Key::back)-.004*jaw};
}

// A cubic depth surface avoids terraces between the resampled meridians.
inline double depthSurface(double x,double y){
    double u=std::min(19.99999,std::abs(x)*250.);
    double v=std::clamp((y-1.450)*250.,.0,43.99999);
    int i=int(u),j=int(v);
    auto sample=[](auto value,int k,double t){
        double a=value(k-1),b=value(k),c=value(k+1),d=value(k+2);
        return b+.5*t*(c-a+t*(2*a-5*b+4*c-d+t*(3*(b-c)+d-a)));
    };
    return 1.e-5*sample([&](int r){
        auto row=relief[std::clamp(r,0,44)];
        return sample([&](int c){return row[std::min(20,std::abs(c))];},i,u-i);
    },j,v-j);
}
inline double ramp(double x){x=std::clamp(x,0.,1.);return x*x*(3.-2.*x);}
struct Sculpt {
    Mesh& m;
    bool male;
    // Relief is evaluated in real units, including the eyelid and
    // lip attachment points, so features stay attached at grazing angles.
    double front(double x,double y,Section s)const{
        double u=x/std::max(1.e-8,s.radius);
        double side=std::sqrt(std::max(0.,1-sq(u)));
        double z=(s.front+s.rear)*.5+(s.front-s.rear)*.5*side*(1+.224*sq(u));
        double ax=std::abs(x);
        double bridge=bell(x/.009)*bell((y-1.535)/.026);
        double tip=bell(x/(male?.009:.0074))*bell((y-1.519)/.0074);
        double wing=bell((ax-.007)/.0047)*bell((y-1.515)/.004);
        double orbital=bell((ax-.041)/.029)*bell((y-1.555)/.015);
        double malar=bell((ax-.054)/.027)*bell((y-1.533)/.016);
        double philtrum=bell(x/.014)*bell((y-1.503)/.006);
        double chin=bell(x/.019)*bell((y-1.472)/.01);
        double lip=bell(x/.012)*bell((y-1.496)/.005);
        double brow=male?.0039*bell((ax-.037)/.025)*bell((y-1.575)/.011):0;
        double base=z+side*(brow+(male?.0059:.0036)*bridge+(male?.0108:.0079)*tip+.00198*wing
                       -.0032*orbital+.0026*malar-.00072*philtrum+.002*chin+.0021*lip);
        // Preserve the stylised skull and register the adult facial planes.
        // The orbital opening belongs to the separate eyeball mesh. Limit
        // socket depth under it instead of reproducing the hollow of the scan.
        if(y>=1.623||ax>=.08||y<=1.455)return base;
        double mask=ramp((y-1.455)/.017)*ramp((1.623-y)/.029)
                   *ramp((.080-ax)/.029)*ramp((1.-std::abs(u))/.31);
        double reference=depthSurface(x,y);
        double cradle=base-.0072*orbital;
        reference=std::max(reference,cradle);
        return base+mask*((male?.83:.71)*(reference-base)+.0024*lip+
            .0016*chin-.0021*philtrum+.0018*malar+.20*brow);

    }
    double front(double x,double y)const{return front(x,y,profile(y,male));}
    uint32_t color(double x,double y)const{
        double cheek=bell((std::abs(x)-.055)/.026)*bell((y-1.531)/.013);
        double lid=bell((std::abs(x)-.043)/.030)*bell((y-1.566)/.011);
        double tip=bell(x/.010)*bell((y-1.519)/.0085);
        uint32_t base=blend(skin,0xf79082,(male?.023:.049)*cheek+.043*tip);
        return blend(base,0xc27865,.184*lid);
    }
    double mandible(double y)const{
        double t=std::clamp((1.496-y)/.041,0.,1.);
        return y-(male?.006:.002)*t*t*(3-2*t);
    }
    void skull(){
        constexpr int cols=120;
        uint32_t prev[cols]{};
        auto foot=m.add({0,mandible(1.455),.075},.5,0,skin,Face,Head);
        constexpr double rows[]={1.455,1.456,1.460,1.466,1.476,1.490,
            1.500,1.511,1.519,1.528,1.541,1.555,1.571,1.591,1.616,1.64,1.66,1.68,1.69,1.697,1.700};
        constexpr int n=int(sizeof rows/sizeof *rows)-1;
        int ring=0;
        for(int j=0;j<n;++j){
            int steps=j==0?1:j<3?2:j<13?5:j<18?4:3;
            for(int k=1;k<=steps;k++){
                if(j==n-1&&k==steps)break;
                double y=rows[j]+(rows[j+1]-rows[j])*k/steps;
                auto s=profile(y,male);
                uint32_t row[cols];
                for(int i=0;i<cols;++i){
                    // 80 front-panel meridians, closer round the nasal bridge.
                    double q=(i-40)/40.;
                    double a=i<=80?q*(.57+.43*std::abs(q))*pi*.5:pi*(.5+(i-80)/40.);
                    double x=s.radius*std::sin(a);
                    double z=i<=80?front(x,y,s):(s.front+s.rear)*.5+(s.front-s.rear)*.5*std::cos(a);
                    row[i]=m.add({x,mandible(y),z},x*5+.5,(y-1.455)/.245,i<=80?color(x,y):skin,Face,Head);
                }
                for(int i=0;i<cols;++i){
                    int b=(i+1)%cols;
                    if(!ring)m.tri(foot,row[b],row[i]);
                    else m.quad(prev[i],prev[b],row[b],row[i]);
                }
                std::copy(row,row+cols,prev);
                ++ring;
            }
        }
        uint32_t top=m.add({0,1.7,-.012},.5,1,skin,Face,Head);
        for(int i=0;i<cols;++i)m.tri(prev[i],prev[(i+1)%cols],top);
    }

    // A pair of continuous rims per sample, with mirrored winding.
    template<class Sample>
    void ribbon(int sign,int count,Sample vertex){
        uint32_t low=0,high=0;
        for(int i=0;i<=count;++i){
            double t=double(i)/count;
            auto a=vertex(t,0),b=vertex(t,1);
            if(i){
                if(sign>0)m.quad(low,a,b,high);
                else m.quad(low,high,b,a);
            }
            low=a;high=b;
        }
    }
    void eye(int side,double blink){
        const double width=male?.046:.051;
        const double x0=male?.017:.0175;
        const double center=x0+.461*width;
        const double radius=male?.0102:.0125;
        const double h=male?.724:.914;
        const uint32_t liner=male?0x49353b:0x796264;
        auto line=[&](double u,bool top){
            double a=2*u-1;
            double shape=std::max(0.,1-sq(a));
            double base=1.5520+(male?.0068:.00597)*u;
            double open=top?.01134*std::pow(shape,male?.763:.505)*(1-.34*a):
                           -.0107*std::pow(shape,male?1.22:.89)*(1-.07*a);
            return base+h*(open*(1-blink)-blink*.0048*shape)+(top?1.:-1.)*.000012;
        };
        auto surface=[&](double x,double y){
            double sphere=1.-sq((x-center)/.026)-sq((y-1.555)/.021);
            return front(x,y)+.00072+.0045*std::max(.0,sphere);
        };
        auto point=[&](double x,double y,double bias,uint32_t tint,Mat mat,double u,double v){
            return m.add({side*x,y,surface(x,y)+bias},u,v,tint,mat,Head);
        };
        // A slightly convex sclera with the cast shadow of the upper lid.
        constexpr int cols=40,rows=9;
        uint32_t table[cols+1][rows+1];
        for(int i=0;i<=cols;i++){
            double t=.0004+.9992*i/cols;
            double x=x0+t*width;
            for(int j=0;j<=rows;j++){
                double v=double(j)/rows;
                double y=line(t,false)*(1-v)+line(t,true)*v;
                auto shade=blend(0xfffaf4,0x9f92a0,.53*std::pow(v,5)+.17*std::pow(std::abs(t*2-1),4));
                table[i][j]=point(x,y,0,shade,Sclera,t,v);
                if(i&&j){
                    auto a=table[i-1][j-1],b=table[i][j-1],c=table[i][j],d=table[i-1][j];
                    if(side>0)m.quad(a,b,c,d);else m.quad(a,d,c,b);
                }
            }
        }
        // Convex lid margin from the globe back into the orbital surface.
        // The upper margin follows the same contour as the lashes.
        for(bool upper:{false,true})for(int k=0;k<4;++k){
            ribbon(side*(upper?1:-1),40,[&](double t,int up){
                double a=(k+up)*.25;
                double x=x0+t*width;
                double edge=line(t,upper);
                double widthY=upper?.0074:.0046;
                double y=edge+(upper?1:-1)*(.00015+widthY*std::sin(pi*t))*a;
                double thickness=(upper?.00125:.00067)*std::sin(pi*a)*std::sin(pi*t);
                double z=surface(x,edge)*(1.-a)+front(x,y)*a+.000065+thickness;
                auto tissue=blend(upper?0xd29d91:0xf5bdac,color(x,y),std::sqrt(a));
                return m.add({side*x,y,z},t,a,tissue,Blush,Head);
            });
        }
        // Exact circle clipped to the changing lid rims. UV stays attached
        // to the iris while the eyelids slide over it during a blink.
        constexpr int slices=11;
        for(int j=0;j<slices;++j)ribbon(side,38,[&](double t,int up){
            double dx=radius*std::sin(pi*(t-.5)*.995);
            double x=center+dx,u=(x-x0)/width;
            double extent=std::sqrt(std::max(0.,sq(radius)-sq(dx)));
            double bottom=line(u,false),top=line(u,true);
            double a=std::clamp(1.555-extent,bottom,top-.00001);
            double b=std::clamp(1.555+extent,a+.000005,top);
            double y=a+(b-a)*(j+up)/slices;
            return point(x,y,.000145,male?0xb06c2f:0xc98a36,Iris,
                         .5+side*dx/(2*radius),.5+(y-1.555)/(2*radius));
        });
        // Upper lash line continues beyond the canthus, with two discrete
        // terminal lashes. Lower liner becomes nearly invisible medially.
        ribbon(side,54,[&](double t,int up){
            double x=x0+t*width;
            double edge=(male?.00225:.00512)*(.144+.82*t+.24*std::sin(pi*t));
            double y=line(t,true)+edge*(up-.25);
            return m.add({side*x,y,surface(x,line(t,true))+.00076},t,up,liner,Ink,Head);
        });
        ribbon(side,40,[&](double t,int up){
            double x=x0+t*width;
            double edge=.00026+.00091*std::pow(t,4.);
            double y=line(t,false)+edge*(up-.62);
            return point(x,y,.00034,blend(0xd89881,liner,t*t),Ink,t,up);
        });
        for(int i=0;i<2;i++){
            ribbon(side,11,[&](double t,int up){
                double start=i?.959:.585;
                double x=x0+width*start+t*(i?.008:.0045)*(male?.5:1.);
                double y0=line(start,true);
                double y=y0+t*((i?.0022:.0065)*(male?.23:1.))
                         +(.000047+(male?.0021:.0035)*(1-t))*(up-.35);
                return m.add({side*x,y,surface(x0+start*width,y0)+.0009-.0032*t},t,up,liner,Ink,Head);
            });
            ribbon(side,6,[&](double t,int up){
                double u=.797+i*.092;
                double x=x0+u*width+.00234*t;
                double y=line(u,false)-(male?.0005:.00171)*t*(1-blink)+(.00005+.00074*(1-t))*(up-.5);
                return point(x,y,.00049,liner,Ink,t,up);
            });
        }
        ribbon(side,31,[&](double t,int up){
            double u=.102+.775*t,x=x0+width*u;
            double y=line(u,true)+.00385+.0017*std::sin(t*pi)+(.000042+.00066*std::sin(t*pi))*up;
            return m.add({side*x,y,front(x,y)+.00041},t,up,0xcf917f,Ink,Head);
        });
        ribbon(side,42,[&](double t,int up){
            double x=.0157+.0484*t;
            double y=1.588+(male?.00371:.00398)*std::sin(pi*t)-.00094*t
                      +(male?-.0085+.0081*t:0.);
            double thick=(male?.00681:.00248)*(.07+.98*std::pow(std::sin(t*pi),.53))*(1.31-.82*t);
            y+=thick*(up-.49);
            return m.add({side*x,y,front(x,y)+.00054},t,up,
                         blend(male?0x664435:0x947975,male?0x31252a:0x846b64,t),Ink,Head);
        });
    }

    void mouth(){
        double width=male?.014:.0136;
        auto part=[](double t){return 1.495-.00036*sq(t)+.00016*bell(t/.29);};
        for(int i=0;i<3;i++){
            ribbon(1,40,[&](double t,int up){
                double u=t*2-1, x=width*u, y=part(u), taper=std::max(.012,1-u*u);
                double bias=.00038;
                uint32_t shade;
                if(i==0){
                    y-=up*taper*(male?.00123:.00246);
                    shade=up?0xffd8c3:0xe39984;
                }else if(i==1){
                    y+=up*taper*(.00115+.00105*bell((std::abs(u)-.37)/.24));
                    shade=up?0xffd5c3:0xe6a08b;
                }else{
                    y+=(up-.49)*(.000076+.00098*std::sqrt(taper));
                    shade=blend(0xc18376,0x945f55,std::abs(u));
                    bias+=.00027;
                }
                return m.add({x,y,front(x,y)+bias},t,up,shade,i==2?Ink:Lip,Head);
            });
        }
        for(int side:{-1,1})ribbon(side,16,[&](double t,int up){
            double x=.00325+t*.00364,y=1.514-.00054*std::sin(pi*t)+
                         up*(.000018+.00047*std::sin(pi*t));
            return m.add({side*x,y,front(x,y)+.00047},t,up,0xf6cdba,Lip,Head);
        });
    }

    void ear(int side){
        // Helix curls forward at the rim and back into the concha.
        // The long axis leans away from the head above the tragus.
        const Vec3 center{side*.096,1.537,.0008};
        const Vec3 across{side*.764,0,-.645},out{side*.645,0,.764};
        auto at=[&](double u,double v,double z){
            return center+across*(.0205*u*(1+.19*v)+.0076*v)+Vec3{0,.0295*v,0}+out*(z*1.25);
        };
        constexpr double radial[]={.04,.24,.49,.66,.80,.92,1.,.96,.68,.08};
        constexpr double depth[]={.0058,.0062,.007,.009,.0106,.0098,.006,.002,-.004,-.005};
        constexpr uint32_t colors[]={0xdd988a,0xf0a893,0xffc3ae,0xffc4b5,0xffd5c7,
                                    skin,0xf9c1ad,0xf5bba6,0xd78476,0xf7cbba};
        constexpr int rings=10,n=36;
        uint32_t ids[rings][n];
        for(int k=0;k<rings;k++)for(int j=0;j<n;j++){
            double t=2*pi*j/n,u=radial[k]*std::cos(t),v=radial[k]*std::sin(t);
            ids[k][j]=m.add(at(u,v,depth[k]),.5+.5*u,.5+.5*v,colors[k],Ear,Head);
        }
        auto join=[&](uint32_t a,uint32_t b,uint32_t c,uint32_t d){
            if(side>0)m.quad(a,b,c,d);else m.quad(a,d,c,b);
        };
        for(int k=1;k<rings;k++)for(int j=0;j<n;j++)
            join(ids[k-1][j],ids[k][j],ids[k][(j+1)%n],ids[k-1][(j+1)%n]);
        for(int k:{0,rings-1}){
            auto middle=m.add(at(0,0,depth[k]),.5,.5,colors[k],Ear,Head);
            for(int j=0;j<n;j++){
                auto a=ids[k][j],b=ids[k][(j+1)%n];
                if((side>0)==(k==0))m.tri(middle,a,b);else m.tri(middle,b,a);
            }
        }
        // The antihelix branches above the tragus instead of a solid disk.
        ribbon(-side,35,[&](double t,int up){
            double a=.15+2.96*t,r=.622+(.002+.062*std::sin(t*pi))*up;
            return m.add(at(r*std::cos(a),r*std::sin(a),.0101),t,up,0xb6776c,Ear,Head);
        });
        ribbon(-side,20,[&](double t,int up){
            double u=-.52+.18*std::sin(t*2.82)+.054*up;
            return m.add(at(u,-.62+.56*t,.0103),t,up,0xbe7d6d,Ear,Head);
        });
        ribbon(-side,23,[&](double t,int up){
            double a=-.51+2.36*t,r=.346+(.005+.12*std::sin(t*pi))*up;
            return m.add(at(r*std::cos(a),r*std::sin(a),.0086),t,up,0xffc6b3,Ear,Head);
        });
    }
};
} // namespace atelier::portrait

namespace atelier {
inline void face(Mesh& m,bool male,double blink=0.){
    portrait::Sculpt sculpt{m,male};
    sculpt.skull();
    sculpt.mouth();
    for(int side:{-1,1}){
        sculpt.eye(side,std::clamp(blink,0.,1.));
        sculpt.ear(side);
    }
}
}
