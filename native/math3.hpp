#pragma once
#include <cmath>
struct Vec3 {
    double x=0,y=0,z=0;
    Vec3 operator+(Vec3 b) const {return {x+b.x,y+b.y,z+b.z};}
    Vec3 operator-(Vec3 b) const {return {x-b.x,y-b.y,z-b.z};}
    Vec3 operator-() const {return {-x,-y,-z};}
    Vec3 operator*(double k) const {return {x*k,y*k,z*k};}
    Vec3 operator/(double k) const {return *this*(1./k);}
    Vec3& operator+=(Vec3 b){return *this=*this+b;}
    Vec3& operator-=(Vec3 b){return *this=*this-b;}
    Vec3& operator*=(double k){return *this=*this*k;}
};
inline Vec3 operator*(double k,Vec3 v){return v*k;}
inline double dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline double length(Vec3 a){return std::sqrt(dot(a,a));}
inline Vec3 normalized(Vec3 a){double l=length(a);return l?a/l:Vec3{};}
