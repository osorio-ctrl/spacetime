#ifdef __ANDROID__
#include "world.hpp"
#include "renderer.hpp"
#include <android/asset_manager_jni.h>
#include <android/native_window_jni.h>
#include <android/log.h>
#include <jni.h>
#include <memory>
#include <stdexcept>
#include <chrono>

namespace {
using Clock=std::chrono::steady_clock;
struct Engine {
    AAssetManager* assets;
    World world;
    std::unique_ptr<ANativeWindow,decltype(&ANativeWindow_release)> window{nullptr,ANativeWindow_release};
    std::unique_ptr<Renderer> render;
    Clock::time_point last{};
    float scale=.68f, average=16.7f;
    int quality=1,counter=0;
    Catalog::Reader reader(){
        return [this](const char* name){
            std::unique_ptr<AAsset,decltype(&AAsset_close)> file(
                AAssetManager_open(assets,name,AASSET_MODE_BUFFER),AAsset_close);
            if(!file)throw std::runtime_error(name);
            std::vector<uint8_t> out(AAsset_getLength64(file.get()));
            size_t offset=0;
            while(offset<out.size()){
                int n=AAsset_read(file.get(),out.data()+offset,out.size()-offset);
                if(n<=0)throw std::runtime_error("Asset truncado");
                offset+=n;
            }
            return out;
        };
    }
    void setup(){
        render.reset();
        if(!window)return;
        render=std::make_unique<Renderer>(window.get(),reader());
        render->setStars(world.catalog.stars);
        world.resetParticles();
        last={};counter=0;
        __android_log_print(ANDROID_LOG_INFO,"Spacetime","%s %u x %u Vulkan %llu bytes",
            render->deviceName().c_str(),render->width(),render->height(),
            (unsigned long long)render->allocatedBytes());
    }
    int tick(int heat){
        if(!render)return 0;
        auto start=Clock::now();
        auto dt=last==Clock::time_point{}?.016:std::chrono::duration<double>(start-last).count();
        last=start;
        average+=.065f*(float(std::min(.2,dt)*1000.)-average);
        if(++counter%120==0){
            if(heat>=3||average>31.){scale=std::max(.4f,scale-.08f);quality=0;}
            else if(heat<2&&average<19.){scale=std::min(.94f,scale+.05f);quality=scale>.8f?2:1;}
            __android_log_print(ANDROID_LOG_INFO,"Spacetime","interval %.2fms scale %.2f thermal %d",average,scale,heat);
        }
        auto frame=world.step(dt,render->width(),render->height(),quality);
        if(!render->draw(frame,scale))setup();
        return frame.cityMesh ? int(frame.geoView[3]) : 0;
    }
};
void report(JNIEnv* env,const std::exception& e) {
    __android_log_print(ANDROID_LOG_ERROR,"Spacetime","%s",e.what());
    env->ThrowNew(env->FindClass("java/lang/IllegalStateException"),e.what());
}
}
#define BRIDGE(fn) extern "C" JNIEXPORT void JNICALL Java_org_spacetime_MainActivity_##fn
extern "C" JNIEXPORT jlong JNICALL Java_org_spacetime_MainActivity_create(JNIEnv* env,jobject,jobject assets){
    try {
        auto e=std::make_unique<Engine>();
        e->assets=AAssetManager_fromJava(env,assets);
        e->world.load(e->reader());
        return reinterpret_cast<jlong>(e.release());
    }catch(const std::exception& ex){report(env,ex);return 0;}
}
BRIDGE(attach)(JNIEnv* env,jobject,jlong handle,jobject surface){
    auto* e=reinterpret_cast<Engine*>(handle);
    try {
        e->render.reset();
        e->window.reset(surface?ANativeWindow_fromSurface(env,surface):nullptr);
        e->setup();
    }catch(const std::exception& ex){report(env,ex);}
}
extern "C" JNIEXPORT jint JNICALL Java_org_spacetime_MainActivity_tick(JNIEnv* env,jobject,jlong handle,jint heat){
    try {return reinterpret_cast<Engine*>(handle)->tick(heat);}
    catch(const std::exception& ex){report(env,ex);return 0;}
}
BRIDGE(input)(JNIEnv* env,jobject,jlong handle,jint kind,jfloat x,jfloat y){
    try {reinterpret_cast<Engine*>(handle)->world.gesture(kind,x,y);}
    catch(const std::exception& ex){report(env,ex);}
}
BRIDGE(destroy)(JNIEnv*,jobject,jlong handle){delete reinterpret_cast<Engine*>(handle);}
#endif
