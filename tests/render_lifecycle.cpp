// Exercise both frames in flight, history invalidation, grid state, scene
// changes, descriptor updates and HDR attachment replacement with validation.
#include "renderer.hpp"
#include "world.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <stdexcept>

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
    auto view=[&](int action,float value){
        world.gesture(action,value);
        render(2,1);
        render(2,1);
        return pixels();
    };
    auto earth=view(15,4);
    auto coast=view(20,0);
    auto plants=view(24,1);
    if(earth==coast||plants==view(24,2))throw std::runtime_error("Environmental map");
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
    auto sky=view(14,2);
    if(sky==view(23,0))throw std::runtime_error("Missing WMAP");
    std::cout<<"Terrain, weather, virtual systems and WMAP rendered\n";
    std::cout<<"VMA bytes low "<<allocated[0]<<" high "<<allocated[2]<<"\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
