#include "city_mesh.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace city;
int main(){
    Mesh m;
    m.hang({1,3,2},{1,3,4},0x771122,Cardstock::Banner);
    assert(m.vertices.size()==4*Cardstock::links);
    for(size_t i=0;i<m.vertices.size();i++){
        const auto& v=m.vertices[i];
        assert(v.corner==i%4+1&&v.node==i/4+(i%4>=2)&&v.axis==1);
        if(i%4<2&&i>=4){
            const auto& a=m.vertices[i-1-2*(i%4)];
            assert(a.pos.y==v.pos.y&&a.u==v.u&&a.node==v.node);
        }
    }
    Cardstock a,b,dry;
    float f[16][4]{},g[16][4]{},h[16][4]{};
    double maxSpeed=0,travel=0,diff=0;
    for(int i=0;i<3600;i++){
        double storm=(i/300)%2;
        a.update(1./30.,storm,1,f);
        b.update(1./60.,storm,1,g);
        b.update(1./60.,storm,1,g);
        dry.update(1./30.,storm,0,h);
        assert(!std::memcmp(f,g,sizeof f));
        for(int k=0;k<4;k++){
            int start=k/2*8,c=2*(k%2);
            assert(f[start][c]==0&&f[start][c+1]==0);
            double ds=Cardstock::stock[k].length/Cardstock::links;
            for(int j=1;j<=Cardstock::links;j++){
                int r=start+j;
                double x=f[r][c]-f[r-1][c],y=ds-f[r][c+1]+f[r-1][c+1];
                assert(y>0&&std::abs(std::hypot(x,y)-ds)<1.e-6);
                maxSpeed=std::max(maxSpeed,std::abs(a.strips[k].rate[j-1]));
            }
        }
        travel=std::max(travel,double(std::abs(f[7][0])));
        diff=std::max(diff,double(std::abs(f[7][0]-h[7][0])));
    }
    a.update(0,0,0,f);
    assert(!std::memcmp(f,g,sizeof f));
    std::printf("paper: max speed %.4f, travel %.4f, wet difference %.4f\n",maxSpeed,travel,diff);
    assert(travel>.1 && diff>.01 && maxSpeed<80);
}
