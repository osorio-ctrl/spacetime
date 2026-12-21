#pragma once
#include "catalog.hpp"
#include "geography.hpp"
#include <array>
#include <cstdint>

namespace geography {
namespace coast {
// ETOPO negative heights also occur in closed basins such as the Caspian.
// Bound work by stopping as soon as the component is large enough. At 25%
// coverage, 768 exceeds every isolated basin in the bundled 1024x512 grid.
inline bool connectedSea(const std::vector<uint8_t>& mask, int start) {
    constexpr int width=1024, height=512, limit=768;
    std::array<int,limit> queue{};
    std::vector<uint64_t> seen(width*height/64);
    int count=0;
    auto add=[&](int i) {
        const auto bit=uint64_t{1}<<(i%64);
        if(mask[i]<64 || (seen[i/64]&bit))return;
        seen[i/64]|=bit;
        queue[count++]=i;
    };
    add(start);
    for(int q=0;q<count;++q){
        int x=queue[q]%width, y=queue[q]/width;
        for(int j=std::max(0,y-1);j<=std::min(height-1,y+1);++j)
            for(int i=x-1;i<=x+1;++i){
                add(j*width+(i+width)%width);
                if(count==limit)return true;
            }
    }
    return false;
}

inline bool nearShore(const Catalog::Reader& read, double lat, double lon) {
    if(!read || !std::isfinite(lat) || !std::isfinite(lon) || std::abs(lat)>90.)return false;
    constexpr int width=1024, height=512;
    lon=std::remainder(lon,360.);
    const auto mask=read("oceans.map");
    if(mask.size()!=width*height)return false;
    // Keep the half-pixel convention of wildfield::Raster and wrap longitude.
    const double x=(lon+180.)*width/360.-.5;
    const double y=std::clamp((90.-lat)*height/180.-.5,0.,height-1.);
    const int i=int(std::floor(x)), j=int(y);
    double fraction=0.;
    int wettest=j*width+(i+width)%width;
    for(int v=0;v<2;++v)for(int u=0;u<2;++u){
        const int k=std::min(j+v,height-1)*width+(i+u+width)%width;
        fraction+=mask[k]*(u?x-i:1.-(x-i))*(v?y-j:1.-(y-j));
        if(mask[k]>mask[wettest])wettest=k;
    }
    if(fraction<51. || fraction>204. || !connectedSea(mask,wettest))return false;

    // In the Big Sur tile a zero-height shore is resolved at ~200 m per cell.
    // A complete neighbourhood is required. At tile edges keep the global mask.
    const int col=int(std::floor((lon+122.)*512.));
    const int row=int(std::floor((37.-lat)*512.));
    if(col>=2 && col<510 && row>=2 && row<510){
        const auto tile=read("sites.rgba");
        if(tile.size()==512*512*4){
            bool water=false, dry=false;
            for(int r=row-2;r<=row+2;++r)for(int c=col-2;c<=col+2;++c){
                int k=(r*512+c)*4;
                int metres=256*tile[k+2]+tile[k+3]-12000;
                water |= metres<=0;
                dry |= metres>0;
            }
            return water && dry;
        }
    }
    return true;
}
} // namespace coast
} // namespace geography
