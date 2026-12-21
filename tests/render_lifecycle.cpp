// Exercise both frames in flight, history invalidation, grid state, scene
// changes, descriptor updates and HDR attachment replacement with validation.
#include "renderer.hpp"
#include "world.hpp"
#include "nebula_catalog.hpp"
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
    auto render=[&](int quality,float scale,double dt=1./60.){
        auto frame=world.step(dt,width,height,quality);
        if (!gpu.draw(frame,scale)) throw std::runtime_error("Offscreen target expired");
        if (scale==1) allocated[quality]=gpu.allocatedBytes();
        return frame;
    };
    std::string viewName;
    auto pixels=[&](){
        auto bytes=gpu.readback();
        if (bytes.size()!=width*height*4) throw std::runtime_error("Readback size");
        uint8_t dark=255,bright=0;
        for (size_t i=0;i<bytes.size();i+=4) {
            if (bytes[i+3]!=255) throw std::runtime_error("Non-opaque output");
            dark=std::min(dark,bytes[i]);
            bright=std::max(bright,bytes[i]);
        }
        if (bright-dark<10) throw std::runtime_error("Blank frame "+viewName+" range "+std::to_string(dark)+".."+std::to_string(bright));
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
    float previousSeed=0;
    auto view=[&](int action,float value){
        viewName="action "+std::to_string(action)+" value "+std::to_string(value);
        world.gesture(action,value);
        render(2,1);
        auto frame=render(2,1);
        if(action==24 && frame.surface[3][2]!=value)
            throw std::runtime_error("Incorrect Earth overlay");
        if(action==27 && (frame.geo[0]!=value || bool(frame.water)!=(value<=4)))
            throw std::runtime_error("Incorrect terrain or water grid");
        if(action==23){
            constexpr float ranges[]={0,5.e4f,1.48e6f,5.2e7f,2.1e9f,1.40e10f,5.e4f};
            if(frame.state[0]!=2 || frame.environment[3]!=value ||
               !(std::abs(frame.focus[3]/ranges[int(value)]-1)<.001f))
                throw std::runtime_error("Incorrect cosmic scale");
        }
        if(action==28){
            const int target=int(value);
            const auto& obj=frame.obj[0];
            if(frame.state[0]!=2 || world.anchor()!=3999+target || !frame.counts[3])
                throw std::runtime_error("Incorrect deep sky anchor");
            if(target==14){
                constexpr double radiusPc=2.95325*6.5e9/3.0856775814913673e13;
                if(obj.info[0]!=0 || !(std::abs(obj.pos[3]/radiusPc-1)<5.e-5))
                    throw std::runtime_error("Incorrect M87* horizon");
            }else{
                const int type=target==13 ? 42 : nebulaCatalog.at(target==15?12:target-1).type;
                if(obj.info[0]!=type || frame.nebula[0]!=1 || frame.nebula[1]!=1)
                    throw std::runtime_error("Incorrect resolved volume");
                if(target==13){
                    if(!std::isfinite(obj.info[3]) || obj.info[3]==previousSeed)
                        throw std::runtime_error("Missing change of cloud seed");
                    previousSeed=obj.info[3];
                }
            }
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
    // This sixth route starts at the first preset. Test changes within the
    // route so a correct repeated view is not mistaken for a duplicate preset.
    std::vector<Image> flight{view(23,6)};
    world.gesture(1,.65f,.33f);
    for(int j=0;j<6;++j)render(2,1);
    checkDistinct(flight,pixels(),"Rotation at Galactic scale");
    auto travel=[&](float amount,double destination){
        world.gesture(3,amount);
        Frame f{};
        for(int j=0;j<40;++j){
            f=render(2,1,.1);
            if(f.environment[3]!=6 || f.focus[3]<49999. || f.focus[3]>1.40001e10)
                throw std::runtime_error("Lost cosmic journey bounds");
        }
        if(!(std::abs(f.focus[3]/destination-1)<1.e-5))
            throw std::runtime_error("Cosmic journey endpoint");
        return pixels();
    };
    auto cmb=travel(3,1.4e10);
    checkDistinct(flight,cmb,"Microwave background");
    std::vector<Image> reverse{cmb};
    checkDistinct(reverse,travel(-3,5.e4),"Return to the Milky Way");

    std::vector<Image> objects;
    for(int target=1;target<=15;target++){
        if(target==14)continue;
        auto initial=view(28,target);
        viewName+=" rotation";
        checkDistinct(objects,initial,"Nebula "+std::to_string(target));
        world.gesture(1,.79f,.29f);
        for(int j=0;j<7;++j)render(2,1);
        std::vector<Image> angles{initial};
        checkDistinct(angles,pixels(),"Rotated nebula "+std::to_string(target));
        world.gesture(3,2.);
        for(int j=0;j<7;++j)render(1,.68);
        viewName+=" interior";
        auto inner=render(0,1);
        if(inner.focus[3]>=inner.obj[0].pos[3])throw std::runtime_error("Cannot enter volume");
        pixels();
    }
    checkDistinct(objects,view(28,13),"Second procedural cloud");
    checkDistinct(objects,view(28,14),"M87*");
    std::cout<<"13 catalogue volumes and 2 generated clouds, orbit, interior and M87* rendered\n";
    std::cout<<"Galactic rotation and 50 kpc to 14 Gpc round trip rendered\n";
    std::cout<<"12 geographic views, 4 Earth overlays, weather, virtual systems and 5 cosmic tours rendered\n";
    auto skyView=[&](int profile,int type,int choice=0){
        viewName="sky profile "+std::to_string(profile)+" on type "+std::to_string(type);
        world.gesture(29,float(profile),float(choice));
        render(2,1);
        const auto f=render(2,1);
        if(f.sky[0]!=profile || f.sky[1]!=type || !(f.sky[3]>0) ||
           f.counts[0] || f.counts[1] || f.counts[2] || f.water)
            throw std::runtime_error("Incorrect "+viewName);
        return pixels();
    };
    // Compare profiles at a fixed location, then worlds at a fixed profile.
    std::vector<Image> profiles,worlds;
    for(int p=1;p<=10;++p){
        auto sky=skyView(p,4,4);
        checkDistinct(profiles,std::move(sky),viewName);
    }
    worlds.push_back(profiles.front());
    for(int worldType:{3,5,6,7,8,9}){
        if(worldType>6)world.gesture(15,float(worldType));
        auto sky=skyView(1,worldType,worldType>6?0:worldType);
        checkDistinct(worlds,std::move(sky),viewName);
    }
    for(int slot:{14,15}){
        world.gesture(16,float(slot));
        auto sky=skyView(1,14);
        checkDistinct(worlds,std::move(sky),"Exoplanet "+std::to_string(slot));
    }
    checkDistinct(worlds,skyView(1,14,-1),"Procedural atmosphere");
    std::vector<Image> camera{skyView(2,4,4)};
    world.gesture(9);
    const auto held=render(2,1);
    world.gesture(1,.81f,-.20f);
    for(int j=0;j<6;++j)render(2,1);
    checkDistinct(camera,pixels(),"Looking around while paused");
    world.gesture(3,.61f);
    for(int j=0;j<6;++j)render(2,1);
    const auto zoom=render(2,1);
    if(zoom.sky[3]!=held.sky[3] || !(zoom.eye[3]<held.eye[3]))
        throw std::runtime_error("Sky clock or zoom changed incorrectly");
    checkDistinct(camera,pixels(),"Local sky zoom");
    world.gesture(9);
    world.gesture(29,0);
    viewName="Earth orbit after local sky";
    render(1,.68f);
    const auto orbit=render(2,1);
    if(orbit.sky[0]!=0 || !orbit.counts[3] || world.anchor()!=3)
        throw std::runtime_error("Failed to leave local sky");
    checkDistinct(camera,pixels(),viewName);
    std::cout<<"10 sky profiles, 7 Solar atmospheres, 2 exoplanets, procedural sky and paused camera rendered\n";
    world.gesture(31,2);
    world.gesture(31,1);
    viewName="Lunar tracking";
    std::vector<Image> phases;
    for(int i=0;i<4;++i){
        render(2,1);
        render(2,1);
        checkDistinct(phases,pixels(),viewName);
        for(int k=0;k<150;++k)world.step(.1,width,height);
    }
    std::cout<<"Four lunar views a quarter synodic month apart rendered\n";
    std::vector<Image> cities;
    const auto baseline=gpu.allocatedBytes();
    for(int key:{1,5,7292,100001,100002,100003,100004,100005,100006,100007,100008,200001,200002,200003}){
        viewName="district "+std::to_string(key);
        world.gesture(30,key);
        render(2,1);
        auto f=render(2,1);
        if(!f.cityMesh||f.cityMesh->key!=key||!f.cityMesh->triangles())throw std::runtime_error(viewName);
        checkDistinct(cities,pixels(),viewName);
        std::vector<Image> local{cities.back()};
        world.gesture(30,-1);
        render(1,.73f);
        render(0,1);
        checkDistinct(local,pixels(),"Street "+viewName);
        world.gesture(30,-5);
        render(2,1);render(2,1);
        checkDistinct(local,pixels(),"Ground "+viewName);
        world.gesture(30,0);
        if(render(2,1).cityMesh||gpu.allocatedBytes()!=baseline)
            throw std::runtime_error("Geometry resources retained by "+viewName);
        pixels();
    }
    std::cout<<"14 districts, 42 poses, switching resolution and returning to baseline memory OK\n";
    viewName="Urban details";
    world.gesture(30,5);
    std::vector<Image> places;
    for(int key:{-7,-8,-9,-10,-1}){
        world.gesture(30,key);
        render(2,1);render(2,1);
        checkDistinct(places,pixels(),"City "+std::to_string(key));
    }
    for(int mode:{1,2,3,4}){
        world.gesture(32,mode);
        for(int i=0;i<20;++i)world.step(.1,width,height);
        render(2,1);render(2,1);pixels();
    }
    for(int key:{300689,305746}){
        world.gesture(30,key);
        render(2,1);render(2,1);
        checkDistinct(places,pixels(),"Runway "+std::to_string(key));
    }
    world.gesture(30,0);
    render(2,1);
    if(gpu.allocatedBytes()!=baseline)throw std::runtime_error("Runway memory retained");
    std::cout<<"Five local views, weather, outage and two airfields rendered, buffers released\n";
    world.gesture(29,6,4);
    render(2,1);render(2,1);pixels();
    std::cout<<"Sky after unloading the last runway rendered\n";
    std::cout<<"VMA bytes low "<<allocated[0]<<" high "<<allocated[2]<<"\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
