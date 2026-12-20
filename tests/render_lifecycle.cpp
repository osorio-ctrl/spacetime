// Exercise both frames in flight, history invalidation, grid state, scene
// changes, descriptor updates and HDR attachment replacement with validation.
#include "renderer.hpp"
#include "world.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

int main(int argc,char** argv) try {
    if (argc!=2) throw std::invalid_argument("usage: render_lifecycle shader_dir");
    auto read = [&](const char* name) {
        const std::string base = std::string(name).ends_with(".spv") ? argv[1] : "app/src/main/assets";
        std::ifstream file(base+"/"+name,std::ios::binary);
        if (!file) throw std::runtime_error(name);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(file),{});
    };
    World world;
    world.load(read);
    constexpr int width=192, height=320;
    Renderer gpu(nullptr,read,width,height);
    gpu.setStars(world.catalog.stars);
    std::array<uint64_t,3> allocated{};
    auto render=[&](int quality,float scale){
        auto frame=world.step(1./60.,width,height,quality);
        if (!gpu.draw(frame,scale)) throw std::runtime_error("Offscreen target expired");
        if (scale==1) allocated[quality]=gpu.allocatedBytes();
        return frame;
    };
    auto pixels=[&](){
        auto bytes=gpu.readback();
        if (bytes.size()!=width*height*4) throw std::runtime_error("Readback size");
        uint8_t dark=255,bright=0;
        for (size_t i=0;i<bytes.size();i+=4) {
            if (bytes[i+3]!=255) throw std::runtime_error("Non-opaque output");
            dark=std::min(dark,bytes[i]);
            bright=std::max(bright,bytes[i]);
        }
        if (bright-dark<10) throw std::runtime_error("Blank frame");
        return bytes;
    };
    for (int scene=0;scene<22;++scene) {
        world.scene(scene);
        for (int i=0;i<4;++i) render(2,1);
        auto before=pixels();
        world.gesture(1,.1f,.07f);
        world.gesture(6);
        world.gesture(13,1);
        render(1,.73f);
        render(1,.73f);
        render(0,1);
        render(0,1);
        if (pixels()==before) throw std::runtime_error("Frozen frame");
        if (allocated[0]>=allocated[2]) throw std::runtime_error("History still allocated");
        world.gesture(6);
        world.gesture(13,0);
        std::cout<<"scene "<<scene<<" OK\n";
    }
    using Image=std::vector<uint8_t>;
    auto checkDistinct=[](std::vector<Image>& seen,Image image,const std::string& name){
        // Require a visible change over at least 0.1% of the image. A single
        // noisy pixel or minor variations from temporal sampling do not count.
        for (size_t n=0;n<seen.size();++n) {
            size_t changed=0;
            for(size_t i=0;i<image.size();i+=4){
                if(std::abs(image[i]-seen[n][i])>=12 ||
                   std::abs(image[i+1]-seen[n][i+1])>=12 ||
                   std::abs(image[i+2]-seen[n][i+2])>=12) ++changed;
            }
            if(changed*1000<image.size()/4)
                throw std::runtime_error(name+" duplicates reference "+std::to_string(n));
        }
        seen.push_back(std::move(image));
    };
    auto view=[&](int action,float value){
        world.gesture(action,value);
        render(2,1);
        auto frame=render(2,1);
        if(action==24 && frame.surface[3][2]!=value)
            throw std::runtime_error("Incorrect Earth overlay");
        if(action==27 && (frame.geo[0]!=value || bool(frame.water)!=(value<=4)))
            throw std::runtime_error("Incorrect terrain or water grid");
        if(action==23){
            constexpr float ranges[]={0,5.e4f,1.48e6f,5.2e7f,2.1e9f,1.40e10f};
            if(frame.state[0]!=2 || !(std::abs(frame.focus[3]/ranges[int(value)]-1)<.001f))
                throw std::runtime_error("Incorrect cosmic scale");
        }
        return pixels();
    };
    auto earth=view(15,4);
    auto coast=view(20,0);
    if(earth==coast)throw std::runtime_error("Weather switch");
    world.gesture(9); // Compare every overlay at the same time and orientation.
    std::vector<Image> maps{coast};
    for(int layer=1;layer<=4;++layer)
        checkDistinct(maps,view(24,layer),"Earth overlay "+std::to_string(layer));
    world.gesture(9);
    for(int event=0;event<4;event++){
        auto land=view(21,0);
        render(2,1);
        render(2,1);
        if(pixels()==land)throw std::runtime_error("Frozen atmosphere");
    }
    auto modis=view(26,0);
    if(modis==coast)throw std::runtime_error("Missing MODIS sequence");
    view(15,5);
    view(25,0);
    view(18,0);
    view(19,0);
    auto worldA=view(17,1);
    if(worldA==view(17,1))throw std::runtime_error("Identical terrain");
    std::vector<Image> terrain,cosmos;
    for(int site=1;site<=12;++site)
        checkDistinct(terrain,view(27,site),"Geographic view "+std::to_string(site));
    for(int tour=1;tour<=5;++tour)
        checkDistinct(cosmos,view(23,tour),"Cosmic tour "+std::to_string(tour));
    std::vector<Image> objects;
    for(int target=1;target<=5;target++){
        auto initial=view(28,target);
        checkDistinct(objects,initial,"Nebula "+std::to_string(target));
        world.gesture(1,.79f,.29f);
        for(int j=0;j<7;++j)render(2,1);
        std::vector<Image> angles{initial};
        checkDistinct(angles,pixels(),"Rotated nebula "+std::to_string(target));
        world.gesture(3,2.);
        for(int j=0;j<7;++j)render(1,.68);
        auto inner=render(0,1);
        if(inner.focus[3]>=inner.obj[0].pos[3])throw std::runtime_error("Cannot enter volume");
        pixels();
    }
    std::cout<<"5 distinct deep sky views, orbit and interior rendered\n";
    std::cout<<"12 geographic views, 4 Earth overlays, weather, virtual systems and 5 cosmic tours rendered\n";
    std::cout<<"VMA bytes low "<<allocated[0]<<" high "<<allocated[2]<<"\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
