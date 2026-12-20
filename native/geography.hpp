#pragma once
#include "frame.hpp"
#include "math3.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

namespace geography {
constexpr double radians=3.141592653589793/180.;
struct Site {double lat,lon,height,tilt;}; // degrees, metres above datum, degrees off nadir
constexpr Site sites[]={{0,0,0,0},{36.4,-122,0,0},{47.3,-121.7,0,0},{38,142,0,0},
    {46,9,0,0},{18,-56,19113,64},{17,-66,1020,94},{25,8,1300,83},{61,61,1340,85},
    {36.4,-122,700,81},{15,11,0,0},{27.89,86.927,6580,87},{36.451,-121.931,366,78}};
inline Vec3 point(double lat,double lon){
    lat*=radians; lon*=radians;
    return {cos(lat)*cos(lon),sin(lat),-cos(lat)*sin(lon)};
}
inline void meteorology(const std::vector<uint8_t>& map,Site site,float* m){
    const double x=(site.lon+180.)*(512./360.)-.5,y=(90.-site.lat)*(256./180.)-.5;
    const int i=int(floor(x)),j=int(floor(y));
    for(int k=0;k<4;++k){
        double sum=0;
        for(int a=0;a<2;++a)for(int b=0;b<2;++b){
            int index=(std::clamp(j+b,0,255)*512+((i+a+512)%512))*4+k;
            sum+=map[index]*(a?x-i:1.-x+i)*(b?y-j:1.-y+j);
        }
        m[k]=float(k==3?sum/255.:sum*.5-64.);
    }
}
// Finite rotations on a sphere. End points are illustrative locations of
// continental material, not an absolute palaeomagnetic reference frame.
struct Block {double lat,lon,oldLat,oldLon,twist,newLat,newLon,futureTwist;};
constexpr Block blocks[]={
    {48,-103,26,-36,32,29,-34,-15},{-16,-59,-22,-24,-28,-20,-28,-13},
    {5,21,0,18,-13,24,19,9},{51,83,45,58,-13,48,78,12},
    {21,79,-44,47,51,38,81,-9},{-25,134,-44,81,-36,7,112,29},
    {-82,15,-60,14,28,-54,35,-24},{22,46,7,45,26,39,48,14}};
inline void drift(double t,UniformFrame& f){
    // 25 s from an assembled past state to today, 25 s of hypothetical convergence.
    double epoch=std::clamp(t/25.-1.,-1.,1.);
    f.geoView[2]=float(epoch*250.);
    for(int i=0;i<8;++i){
        auto b=blocks[i];bool past=epoch<0;
        Vec3 start=point(b.lat,b.lon);
        Vec3 stop=point(past?b.oldLat:b.newLat,past?b.oldLon:b.newLon);
        Vec3 pole=normalized(cross(start,stop));
        double angle=acos(std::clamp(dot(start,stop),-1.,1.))*std::abs(epoch)*.5;
        double spin=(past?b.twist:b.futureTwist)*radians*std::abs(epoch)*.5;
        Vec3 a=pole*sin(angle),c=start*sin(spin);
        Vec3 q=-(a*cos(spin)+c*cos(angle)+cross(a,c));
        auto* r=f.rotors[i];
        r[0]=q.x;r[1]=q.y;r[2]=q.z;r[3]=cos(angle)*cos(spin)-dot(a,c);
    }
}
}
