#pragma once
#include "city_mesh.hpp"
#include "catalog.hpp"
#include <array>
#include <memory>

// Local tangent patch. Only the regional elevation, greenness and colour
// fields come from the observations. All sub-texel detail is synthetic.
namespace city::wildfield {
constexpr int side=193, mid=side/2;
inline float ease(float a,float b,float x){
    float t=std::clamp((x-a)/(b-a),0.f,1.f);
    return t*t*(3.f-2.f*t);
}
inline float mix(float a,float b,float t){return a+(b-a)*t;}
inline P blend(P a,P b,float t){return a+(b-a)*t;}
inline uint32_t rgb(P c){
    auto byte=[](float x){return uint32_t(std::clamp(x+.5f,0.f,255.f));};
    return (byte(c.x)<<16)|(byte(c.y)<<8)|byte(c.z);
}
inline uint32_t bitMix(uint32_t x){
    x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu;
    return x^(x>>16);
}
inline float randomUnit(uint32_t x){return float(bitMix(x)>>8)*(1.f/16777216.f);}
inline float noise(float x,float z,uint32_t seed){
    int i=int(std::floor(x)),j=int(std::floor(z));
    float u=ease(0,1,x-float(i)),v=ease(0,1,z-float(j));
    constexpr uint32_t a=0x963a1f01u,b=0xe71cb6c7u;
    uint32_t k=uint32_t(i)*a+uint32_t(j)*b+seed;
    return mix(mix(randomUnit(k),randomUnit(k+a),u),mix(randomUnit(k+b),randomUnit(k+b+a),u),v)-.5f;
}

struct Raster {
    std::vector<uint8_t> bytes;
    int w,h,n;
    Raster(const Catalog::Reader& reader,const char* path,int width,int height,int channels):
        bytes(reader(path)),w(width),h(height),n(channels){}
    bool ok() const {return bytes.size()==size_t(w*h*n);}
    float at(double u,double v,int channel=0,float fallback=0) const {
        if(!ok())return fallback;
        double x=u*w-.5,y=std::clamp(v*h-.5,0.,double(h-1));
        int i=int(std::floor(x)),j=int(y);
        float fx=float(x-i),fy=float(y-j);
        auto row=[&](int r){
            int base=r*w*n+channel;
            return mix(bytes[base+(i+w)%w*n],bytes[base+(i+1+w)%w*n],fx);
        };
        return mix(row(j),row(std::min(j+1,h-1)),fy);
    }
};

struct Position {double lon,lat;};
struct Point {
    float meters,ndvi,wet,local;
    P marble;
};
struct Fields {
    Raster dem,colour,plants,sea,sites;
    double longitude,cs,sn;
    Fields(const Catalog::Reader& read,double lat,double lon):
        dem(read,"earth.height",2048,1024,1),colour(read,"earth.rgba",2048,1024,4),
        plants(read,"vegetation.map",1024,512,1),sea(read,"oceans.map",1024,512,1),
        sites(read,"sites.rgba",512,512,4),longitude(lon),
        cs(std::cos(lat*.017453292519943295)),sn(std::sin(lat*.017453292519943295)){}
    Position position(float x,float z) const {
        // ECEF, with the anchor meridian rotated to zero. This remains
        // continuous across the dateline and handles the polar caps.
        double radial=6371000.*cs+z*sn;
        double lon=longitude+57.29577951308232*std::atan2(double(x),radial);
        double lat=57.29577951308232*std::atan2(6371000.*sn-z*cs,std::hypot(radial,double(x)));
        return {std::remainder(lon,360.),lat};
    }
    Point sample(float x,float z)const{
        auto [lon,lat]=position(x,z);
        double u=.5+lon/360.,v=.5-lat/180.;
        float h=(dem.at(u,v,0,128)-128)*88;
        float wet=sea.at(u,v,0,h<0?255.f:0.f)/255.f;
        float local=0;
        if(sites.ok()){
            bool west=lon<0;
            double s=lon+(west?122.:-86.),t=(west?37.:28.)-lat;
            local=ease(.002f,.044f,float(std::min({s,t,1.-s,1.-t})));
            if(local>0){
                int index=west?2:0;
                float radar=256*sites.at(s,t,index)+sites.at(s,t,index+1)-12000;
                // SRTM reports a zero-height ocean, not its bathymetry.
                if(west&&radar<=0)radar=-.95f;
                h=mix(h,radar,local);
            }
        }
        if(std::abs(h)<35.f&&local<.01f)
            h+=mix(12.f,-12.f,wet)*(1.f-std::abs(h)/35.f);
        return {h,plants.at(u,v)/255.f,wet,local,
            {colour.at(u,v,0,119),colour.at(u,v,1,116),colour.at(u,v,2,93)}};
    }
};

struct Grid {
    std::array<float,side> axis;
    std::array<float,side*side> land,water;
    Grid(){
        for(int i=0;i<side;i++){
            float t=float(i-mid)/mid,s=t*t;
            axis[i]=t*(394.f+s*(1790.f+2816.f*s));
        }
    }
    float surface(float x,float z,bool ocean)const{
        auto interval=[&](float p){
            return std::clamp(int(std::upper_bound(axis.begin(),axis.end(),p)-axis.begin())-1,0,side-2);
        };
        auto weight=[&](int i,float p){
            return std::clamp((p-axis[i])/(axis[i+1]-axis[i]),0.f,1.f);
        };
        int i=interval(x),j=interval(z),k=j*side+i;
        float u=weight(i,x),v=weight(j,z);
        auto& a=ocean?water:land;
        // Same diagonal as the index buffer, including steep ridges.
        if(u+v<=1)return a[k]+u*(a[k+1]-a[k])+v*(a[k+side]-a[k]);
        return a[k+side+1]+(1-u)*(a[k+side]-a[k+side+1])+(1-v)*(a[k+1]-a[k+side+1]);
    }
};

struct Relief {
    uint32_t seed;
    float amplitude,dune;
    float shape(float x,float z,float spacing) const {
        float warp=noise(x*.00097f,z*.00097f,seed+41);
        float c=.81f*x+.586f*z+317*warp,d=-.586f*x+.81f*z;
        float total=0,wave=2330.f,weight=1.f;
        for(int k=0;k<8&&wave>spacing;k++){
            float n=noise(c/wave,d/wave,seed+uint32_t(k));
            float ridge=.19f-std::abs(n);
            total+=weight*(.54f*n+1.26f*ridge)*ease(1.f,2.6f,wave/spacing);
            float nx=.8f*c+.6f*d;
            d=-.6f*c+.8f*d; c=nx;
            weight*=.48f;
            wave*=.476f;
        }
        float wind=.026f*x+.012f*z+5*noise(x*.0026f,z*.0032f,seed+17);
        float dunes=std::sin(wind+.42f*std::sin(wind))+1.31f*noise(x/258,z/455,seed+7);
        return amplitude*total+dune*11.5f*dunes*ease(1.f,2.3f,215.f/spacing);
    }
};

// Closed, irregular crown or boulder, with a separate tapered upper ring.
inline void clump(Mesh& m,P origin,float r,float h,uint32_t seed,P color,Material mat){
    constexpr int count=6;
    P lower[count],upper[count];
    float angle=randomUnit(seed)*6.2831853f;
    P apex=origin+P{r*.22f,h,-r*.13f};
    for(int i=0;i<count;i++){
        float a=angle+float(i)*1.04719755f;
        P arm={std::cos(a)*r,0,std::sin(a)*r};
        float d=randomUnit(seed+7+i);
        lower[i]=origin+arm*(.8f+.32f*d)+P{0,h*(.14f+.18f*d),0};
        upper[i]=origin+arm*(.8f-.45f*d)+P{0,h*(.59f+.23f*d),0};
    }
    for(int i=0;i<count;i++){
        int j=(i+1)%count;
        m.tri(origin,lower[i],lower[j],rgb(color*.65f),mat);
        m.quad(lower[i],upper[i],upper[j],lower[j],rgb(color*.86f),mat);
        m.tri(upper[i],apex,upper[j],rgb(color),mat);
    }
}
inline void populate(Mesh& m,const Grid& grid,float cover,float frost,float datum,uint32_t seed){
    for(int i=0;i<4800&&m.triangles()+96<=170000;i++){
        uint32_t id=bitMix(seed+uint32_t(i));
        float a=6.2831853f*randomUnit(id);
        // Sample surface area, keeping density finite at the focus. A
        // linear or quadratic radius visibly packs rocks into the origin.
        float t=.978f*randomUnit(id+1),r=204.f*std::sqrt(t/(1-t));
        if(r<3.f)continue;
        float x=std::cos(a)*r,z=std::sin(a)*r;
        float y=grid.surface(x,z,false),elevation=y+datum;
        if(elevation<1.8f||y<grid.surface(x,z,true)+1.6f)continue;
        float slope=std::hypot(grid.surface(x+3,z,false)-y,grid.surface(x,z+3,false)-y)/3;
        if(slope>1.1f)continue;
        float v=randomUnit(id+2);
        float grove=noise(x*.006f,z*.006f,seed+21);
        float plants=cover*ease(.02f,.32f,grove+.22f)*(1-ease(.37f,.85f,slope))
                    *(1-ease(frost-890,frost-120,elevation));
        if(randomUnit(id+3)<plants){
            float h=5+12*v;
            float width=h*(.20f+.14f*randomUnit(id+6));
            P foot{x,y,z};
            P crown=foot+P{0,.26f*h,0};
            m.beam(foot-P{0,.75f,0},crown+P{0,h*.31f,0},.031f*h,0x574231,Wood);
            P green=blend({57,83,46},{122,138,57},randomUnit(id+5));
            clump(m,crown,width,.74f*h,id,green,Leaf);
            if(r<310){
                clump(m,crown+P{width*.59f,0,-width*.48f},width*.73f,h*.51f,id+48,green,Leaf);
                clump(m,crown+P{-width*.63f,h*.07f,width*.25f},width*.68f,h*.55f,id+67,green,Leaf);
            }
        }else if(v<.22f+.31f*slope&&r<730.f){
            float b=.29f+randomUnit(id+4)*(1.05f+3.f*slope);
            P stone=blend({87,78,67},{152,146,131},randomUnit(id+5));
            clump(m,{x,y-.41f*b,z},b,b*(.98f+.85f*randomUnit(id+6)),id,stone,Solid);
        }
    }
}

inline void build(Mesh& m,double lat,double lon,const Catalog::Reader& reader){
    auto grid=std::make_shared<Grid>();
    Fields maps(reader,lat,lon);
    Point center=maps.sample(0,0);
    float datum=std::max(0.f,center.meters);
    uint32_t seed=bitMix(uint32_t((lat+90)*10000)^bitMix(uint32_t((lon+180)*10000)));
    float high=center.meters,low=high;
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
        float y=maps.sample(i*10000.f,j*10000.f).meters;
        high=std::max(high,y);low=std::min(low,y);
    }
    float arid=(1-ease(.08f,.31f,center.ndvi))*(1-ease(1200,2450,datum))
                *(1-ease(37.f,55.f,float(std::abs(lat))))*(1-center.wet);
    float rugged=std::min(960.f,.31f*(high-low)+.103f*datum);
    float cover=ease(.155f,.62f,center.ndvi)*(1-ease(63.f,75.f,float(std::abs(lat))));
    float frost=std::max(180.f,5230.f-7.f*std::pow(float(std::abs(lat)),1.53f));
    Relief shape{seed,mix(58.f+rugged,47.f,center.local),arid};
    float bias=shape.shape(0,0,4);
    auto& g=*grid;
    constexpr int count=side*side;
    std::vector<Point> samples(count);
    bool ocean=false;
    for(int j=0;j<side;j++)for(int i=0;i<side;i++){
        int k=j*side+i;
        float x=g.axis[i],z=g.axis[j];
        Point point=maps.sample(x,z);
        samples[k]=point;
        auto span=[&](int s){return g.axis[std::min(side-1,s+1)]-g.axis[std::max(s-1,0)];};
        float width=.5f*std::max(span(i),span(j));
        float sub=shape.shape(x,z,width)-bias;
        float coast=ease(0,68,std::abs(point.meters));
        float limit=mix(.17f,1.f,coast);
        if(point.local>.8f&&point.meters<=0)limit=0;
        float y=point.meters+sub*limit;
        g.land[k]=y-datum;
        g.water[k]=-datum+.24f*std::sin(.122f*x+.051f*z)*ease(1.f,4.f,52.f/width);
        if(g.land[k]<g.water[k])ocean=true;
    }
    m.height=[grid](float x,float z){
        return std::max(grid->surface(x,z,false),grid->surface(x,z,true));
    };
    m.radius=320;m.target=0;
    m.vertices.reserve(236000);m.indices.reserve(510000);
    uint32_t start=uint32_t(m.vertices.size());
    for(int layer=0;layer<(ocean?2:1);layer++){
        for(int j=0;j<side;j++)for(int i=0;i<side;i++){
            int k=j*side+i;
            float x=g.axis[i],z=g.axis[j],y=g.land[k];
            if(layer){
                float shallows=1-ease(0,32,-y-datum);
                P azure=blend({15,48,64},{42,126,127},shallows);
                m.vertices.push_back({{x,g.water[k],z},x,z,(Water<<24)|rgb(azure)});
                continue;
            }
            int a=std::max(0,i-1),b=std::min(side-1,i+1);
            int c=std::max(0,j-1),d=std::min(side-1,j+1);
            float dx=(g.land[j*side+b]-g.land[j*side+a])/(g.axis[b]-g.axis[a]);
            float dz=(g.land[d*side+i]-g.land[c*side+i])/(g.axis[d]-g.axis[c]);
            float slope=std::hypot(dx,dz);
            float h=y+datum;
            Point pt=samples[k];
            float patch=noise(x/87,z/87,seed+21)+.67f*noise(x/27,z/27,seed+56);
            float herbs=ease(.12f,.53f,pt.ndvi+.26f*patch)*(1-ease(.29f,.62f,slope));
            P ground=blend({147,122,81},{206,148,86},arid);
            ground=blend(ground,{82,106,47},herbs);
            ground=blend(ground,pt.marble,.29f*(1-pt.wet));
            float cliff=ease(.23f,.66f,slope+.22f*patch);
            ground=blend(ground,{107,99,86},std::max(cliff,.52f*ease(frost-1350,frost-900,h)));
            ground=blend(ground,{209,191,150},1-ease(1,7,h));
            float cap=ease(frost-280,frost+190,h+patch*275)*(1-ease(.46f,1.17f,slope));
            ground=blend(ground,{223,233,241},cap)*(.98f+.24f*patch);
            auto mat=cover>.56f?Grass:Soil;
            m.vertices.push_back({{x,y,z},x,z,(mat<<24)|rgb(ground)});
        }
        for(int j=0;j<side-1;j++)for(int i=0;i<side-1;i++){
            int k=j*side+i;
            if(layer&&std::min({g.land[k],g.land[k+1],g.land[k+side],g.land[k+side+1]})>1-datum)continue;
            uint32_t v=start+uint32_t(k);
            m.indices.insert(m.indices.end(),{v,v+side,v+1,v+1,v+side,v+side+1});
        }
        start+=count;
    }
    populate(m,g,cover,frost,datum,seed);
}
} // namespace city::wildfield

namespace city {
inline void countryside(Mesh& m,double lat,double lon,const Catalog::Reader& reader){
    wildfield::build(m,std::clamp(lat,-90.,90.),std::remainder(lon,360.),reader);
}
}
