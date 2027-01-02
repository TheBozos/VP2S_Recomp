// The cameras' shape in Widescreen (updateCameraShapes, bozo/native_widescreen.cpp): a camera in use takes the 4:3 shape
// and is marked changed; a freed one, whose memory now holds something else, is left alone (battle 0xa7: the mark landed
// in an effect script and the game jumped to 0).
#include "native_widescreen.h"
#include "native_picture_effects.h"
#include "native_reflections.h"
#include "bozo/ee/dispatcher.h"
#include "bozo/port.h"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <source_location>
#include <stdexcept>
namespace {
void check(bool b,std::source_location at=std::source_location::current()){
    if(!b)throw std::runtime_error("widescreen camera assertion failed at "+std::to_string(at.line()));
}
template<class T>void put(Runtime &rt,uint32_t at,T v){std::memcpy(rt.memory.hostPointer(at,sizeof(T)),&v,sizeof(T));}
template<class T>T get(Runtime &rt,uint32_t at){T v;std::memcpy(&v,rt.memory.hostPointer(at,sizeof(T)),sizeof(T));return v;}
struct Host:bozo::ee::Host,bozo::port::Host {
    bozo::libs::Libraries &libraries()override{throw std::runtime_error("libraries");}
    bool nativeGraphics()const override{return true;}
    bool nativeInstruction(uint8_t *,R5900Context *,Runtime *,uint32_t)override{throw std::runtime_error("instruction");}
    void frameEnd(Runtime *,R5900Context *)override{throw std::runtime_error("frame");}
    bool callLibrary(Runtime *,R5900Context *,uint32_t)override{return false;}
    void libraryCall(bozo::ee::Dispatcher &,R5900Context *,uint32_t)override{throw std::runtime_error("leaf");}
    void vu0Microprogram(bozo::ee::Dispatcher &,R5900Context *,uint32_t)override{throw std::runtime_error("VU");}
    void ioRead(bozo::ee::Dispatcher &,R5900Context *,uint32_t,uint32_t,uint64_t[2])override{throw std::runtime_error("device read");}
    void ioWrite(bozo::ee::Dispatcher &,R5900Context *,uint32_t,uint32_t,const uint64_t[2])override{throw std::runtime_error("device write");}
    void fault(bozo::ee::Dispatcher &,R5900Context *,const std::string &s)override{throw std::runtime_error(s);}
};
}
int main(){try{
    Host host;bozo::ee::Dispatcher d(host);Runtime &rt=d.runtime();
    constexpr uint32_t record=0x200000,frame=0x210000,field=0x220000,camera=0x230000,cameraType=0x153090,otherType=0x1597c0;
    put(rt,0x1d3690,record);put<uint8_t>(rt,record+3,0x10);            // the game's answer: 16:9
    put(rt,0x35de60,frame);put<int16_t>(rt,frame+0x3c6c,640);put<int16_t>(rt,frame+0x3c6e,448);
    put(rt,0x1ca090,field);put(rt,field,cameraType);put(rt,camera,cameraType);
    const float standard=15.f/14*4/3*448.f/640.f,wide=standard*4/3;
    vp2s::requestWidescreen(true);uint64_t now=1;
    const auto shape=[&](uint32_t at,float v){put(rt,at+0x238,v);put<uint8_t>(rt,at+0x44a,0);};
    const auto changed=[&](uint32_t at){return get<uint8_t>(rt,at+0x44a)==1 && get<float>(rt,at+0x238)==standard;};
    const auto untouched=[&](uint32_t at){return get<uint8_t>(rt,at+0x44a)==0 && get<float>(rt,at+0x238)==wide;};
    vp2s::updateCameraShapes(&rt,now++);
    shape(field,wide);shape(camera,wide);vp2s::noteShapeCamera(camera);
    vp2s::updateCameraShapes(&rt,now++);check(changed(field) && changed(camera));
    // Freed, its memory given to something else with the old shape still there, or not even written yet: neither is used.
    put(rt,camera,otherType);shape(camera,wide);vp2s::updateCameraShapes(&rt,now++);check(untouched(camera));
    put(rt,camera,cameraType);vp2s::updateCameraShapes(&rt,now++);check(untouched(camera));
    // Used again: a camera. Then a change to the stretched 16:9 and back.
    vp2s::noteShapeCamera(camera);vp2s::updateCameraShapes(&rt,now++);check(changed(camera));
    vp2s::requestWidescreen(false);vp2s::updateCameraShapes(&rt,now++);
    check(get<float>(rt,camera+0x238)==wide && get<float>(rt,field+0x238)==wide);
    vp2s::requestWidescreen(true);vp2s::updateCameraShapes(&rt,now++);check(changed(camera) && changed(field));
    // The same with the camera freed in between.
    vp2s::requestWidescreen(false);put(rt,camera,otherType);put<uint8_t>(rt,camera+0x44a,0);
    vp2s::updateCameraShapes(&rt,now++);check(get<uint8_t>(rt,camera+0x44a)==0 && get<float>(rt,camera+0x238)==standard);
    // Glow and Soft Focus (F2 > Video) come back from display.ini; as the PS2's without the file.
    {check(vp2s::glow()==100 && vp2s::softFocusOn());
     const auto file=std::filesystem::temp_directory_path()/"vp2s_picture_effects.ini";std::filesystem::remove(file);
     vp2s::loadDisplaySettings(file);vp2s::setGlow(50);vp2s::setSoftFocus(false);vp2s::saveDisplaySettings();
     vp2s::setGlow(100);vp2s::setSoftFocus(true);vp2s::loadDisplaySettings(file);check(vp2s::glow()==50 && !vp2s::softFocusOn());
     vp2s::setGlow(0);vp2s::saveDisplaySettings();vp2s::setGlow(100);vp2s::loadDisplaySettings(file);check(vp2s::glow()==0);
     vp2s::setGlow(100);vp2s::setSoftFocus(true);vp2s::saveDisplaySettings();vp2s::setGlow(0);vp2s::setSoftFocus(false);
     vp2s::loadDisplaySettings(file);check(vp2s::glow()==100 && vp2s::softFocusOn());
     vp2s::loadDisplaySettings({});std::filesystem::remove(file);}
    const auto file=std::filesystem::temp_directory_path()/"vp2s_widescreen_check"/"display.ini";
    std::filesystem::create_directories(file.parent_path());std::filesystem::remove(file);vp2s::loadDisplaySettings(file);
    // Floor reflections: kept in display.ini, off by default.
    check(!vp2s::floorReflections());vp2s::setFloorReflections(true);vp2s::saveDisplaySettings();vp2s::setFloorReflections(false);
    vp2s::loadDisplaySettings(file);check(vp2s::floorReflections());
    vp2s::setFloorReflections(false);vp2s::saveDisplaySettings();vp2s::setFloorReflections(true);
    vp2s::loadDisplaySettings(file);check(!vp2s::floorReflections());
    check(!vp2s::ambientOcclusion());vp2s::setAmbientOcclusion(true);vp2s::saveDisplaySettings();vp2s::setAmbientOcclusion(false);
    vp2s::loadDisplaySettings(file);check(vp2s::ambientOcclusion() && !vp2s::floorReflections());
    vp2s::setAmbientOcclusion(false);vp2s::saveDisplaySettings();vp2s::setAmbientOcclusion(true);
    vp2s::loadDisplaySettings(file);check(!vp2s::ambientOcclusion());
    std::filesystem::remove(file);std::filesystem::remove(file.parent_path());
    std::puts("widescreen cameras: ok");return 0;
}catch(const std::exception &e){std::fprintf(stderr,"%s\n",e.what());return 1;}}
