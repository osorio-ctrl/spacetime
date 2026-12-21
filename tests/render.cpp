// Offscreen Vulkan capture of the same engine used by the Activity. No UI shell.
#include "renderer.hpp"
#include "world.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <sys/resource.h>
#include <zlib.h>

using Bytes = std::vector<uint8_t>;
using Clock = std::chrono::steady_clock;

static void writePng(const std::string& path, uint32_t w, uint32_t h, const Bytes& rgba) {
    if (rgba.size()!=size_t(w)*h*4) throw std::runtime_error("Incorrect readback size");
    Bytes png{137,80,78,71,13,10,26,10};
    auto append = [](Bytes& bytes, uint32_t value) {
        for (int i=24; i>=0; i-=8) bytes.push_back(uint8_t(value>>i));
    };
    auto chunk = [&](const char* type, const Bytes& data) {
        append(png,data.size());
        const size_t start = png.size();
        png.insert(png.end(),type,type+4);
        png.insert(png.end(),data.begin(),data.end());
        append(png,crc32(0,png.data()+start,4+data.size()));
    };
    Bytes header;
    append(header,w);
    append(header,h);
    header.insert(header.end(),{8,6,0,0,0});
    chunk("IHDR",header);
    Bytes scanlines;
    for (uint32_t y=0; y<h; ++y) {
        scanlines.push_back(0);
        auto row = rgba.begin()+size_t(y)*w*4;
        scanlines.insert(scanlines.end(),row,row+w*4);
    }
    uLongf compressed = compressBound(scanlines.size());
    Bytes data(compressed);
    if (compress2(data.data(),&compressed,scanlines.data(),scanlines.size(),6)!=Z_OK)
        throw std::runtime_error("PNG compression failed");
    data.resize(compressed);
    chunk("IDAT",data);
    chunk("IEND",{});
    std::ofstream out(path,std::ios::binary);
    out.write(reinterpret_cast<const char*>(png.data()),png.size());
    if (!out) throw std::runtime_error("PNG write failed");
}

int main(int argc, char** argv) try {
    std::string assets="app/src/main/assets", shaders=assets, output="capture.png", sequence;
    bool explicitOutput=false;
    int stride=1, saved=0;
    int width=540, height=960, scene=0, frames=1, advance=0, warmup=1, quality=2, particles=-1;
    double dt=1./60.;
    float scale=1, orbitX=0, orbitY=0, approach=0;
    std::vector<std::array<float,3>> gestures;
    std::vector<std::array<float,4>> timeline;
    for (int i=1; i<argc; ++i) {
        std::string arg=argv[i];
        auto next = [&]() {
            if (++i>=argc) throw std::invalid_argument("Missing value for "+arg);
            return std::string(argv[i]);
        };
        if (arg=="--assets") assets=next();
        else if (arg=="--shaders") shaders=next();
        else if (arg=="--out") { output=next(); explicitOutput=true; }
        else if (arg=="--sequence") sequence=next();
        else if (arg=="--stride") stride=std::stoi(next());
        else if (arg=="--width") width=std::stoi(next());
        else if (arg=="--height") height=std::stoi(next());
        else if (arg=="--scene") scene=std::stoi(next());
        else if (arg=="--frames") frames=std::stoi(next());
        else if (arg=="--advance") advance=std::stoi(next());
        else if (arg=="--warmup") warmup=std::stoi(next());
        else if (arg=="--quality") quality=std::stoi(next());
        else if (arg=="--particles") particles=std::stoi(next());
        else if (arg=="--dt") dt=std::stod(next());
        else if (arg=="--scale") scale=std::stof(next());
        else if (arg=="--orbit") {
            orbitX=std::stof(next()); orbitY=std::stof(next()); approach=std::stof(next());
        }
        else if (arg=="--at") timeline.push_back({std::stof(next()),std::stof(next()),std::stof(next()),std::stof(next())});
        else if (arg=="--gesture") gestures.push_back({std::stof(next()),std::stof(next()),std::stof(next())});
        else throw std::invalid_argument("Unknown option "+arg);
    }
    if (stride<1 || width<80 || height<80 || width>8192 || height>8192 || frames<=0 || warmup<0 ||
        frames>std::numeric_limits<int>::max()-warmup || quality<0 || quality>2 || particles>1048576 || particles < -1 || !(scale>=.2f && scale<=1))
        throw std::invalid_argument("Invalid capture parameters");
    if (!sequence.empty()) {
        std::filesystem::create_directories(sequence);
        if (!explicitOutput) output="-";
    }
    auto read = [&](const char* path) {
        std::string root = std::string(path).ends_with(".spv") ? shaders : assets;
        std::ifstream file(root+"/"+path,std::ios::binary);
        if (!file) throw std::runtime_error("Missing asset "+root+"/"+path);
        return Bytes(std::istreambuf_iterator<char>(file),{});
    };
    World world;
    world.load(read);
    world.scene(scene);
    for (auto g : gestures) world.gesture(int(g[0]),g[1],g[2]);
    // Advance the CPU simulation only. GPU history starts on the first draw.
    for(int k=0;k<advance;++k)world.step(dt,width,height,quality);
    if(advance)world.resetParticles();
    Renderer renderer(nullptr,read,width,height);
    renderer.setStars(world.catalog.stars);
    std::cerr<<"Vulkan: "<<renderer.deviceName()<<"\n";
    std::vector<double> timings;
    Bytes pixels;
    Frame state{};
    for (int i=0; i<frames+warmup; ++i) {
        auto t=Clock::now();
        // Drive the same inertial gestures used by Android. Arguments are
        // total yaw, pitch and logarithmic dolly across the saved sequence.
        if(i>warmup && (orbitX||orbitY||approach)){
            double u=double(i-warmup)/(frames-1);
            double previous=double(i-warmup-1)/(frames-1);
            float step=float(u*u*(3.-2.*u)-previous*previous*(3.-2.*previous));
            world.gesture(1,orbitX*step,orbitY*step);
            world.gesture(3,approach*step);
        }
        for(auto g:timeline)if(i-warmup==int(g[0]))world.gesture(int(g[1]),g[2],g[3]);
        state=world.step(dt,width,height,quality);
        if (particles>=0) state.counts[0]=uint32_t(particles);
        renderer.draw(state,scale);
        pixels=renderer.readback();
        if (i>=warmup) timings.push_back(std::chrono::duration<double,std::milli>(Clock::now()-t).count());
        // The GPU owns particle integration and temporal history. Advance every
        // frame, even when a sparse image sequence is requested. PNG time is
        // excluded from frame statistics exactly as for the single-shot mode.
        if (!sequence.empty() && i>=warmup && (i-warmup)%stride==0) {
            char file[32];
            std::snprintf(file,sizeof file,"%06d.png",saved++);
            writePng((std::filesystem::path(sequence)/file).string(),width,height,pixels);
        }
    }
    if (!sequence.empty()) std::cout<<"sequence="<<sequence<<" saved="<<saved<<" stride="<<stride<<"\n";
    const double mean=std::accumulate(timings.begin(),timings.end(),0.)/timings.size();
    std::sort(timings.begin(),timings.end());
    rusage usage{};
    getrusage(RUSAGE_SELF,&usage);
    std::cout<<"scene="<<state.state[0]<<" size="<<width<<"x"<<height<<" scale="<<scale
             <<" quality="<<quality<<" particles="<<state.counts[0]<<" stars="<<state.counts[1]
             <<" frames="<<frames<<" warmup="<<warmup<<" mean_ms="<<mean
             <<" median_ms="<<timings[frames/2]<<" p95_ms="<<timings[(95LL*frames-1)/100]
             <<" fps="<<(1000./mean)<<" peak_rss_kib="<<usage.ru_maxrss
             <<" vma_bytes="<<renderer.allocatedBytes()<<" t="<<state.screen[2]
             <<" disruption="<<state.params[0]<<" output="<<output<<"\n";
    if (output!="-") writePng(output,width,height,pixels);
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Capture failed: "<<e.what()<<"\n";
    return 1;
}
