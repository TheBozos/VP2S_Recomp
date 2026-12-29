#include "bozo/ee/dispatcher.h"
#include "bozo/port.h"
#include "native_math.h"
#include "native_scene.h"
#include "native_frustum.h"
#include "install_original_functions.h"
#include "install_adapted_functions.h"
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <source_location>
#include <vector>
namespace {
void check(bool value,std::source_location at=std::source_location::current()){
    if(!value)throw std::runtime_error("graphics install retirement assertion failed at "+std::to_string(at.line()));
}
struct Host:bozo::ee::Host,bozo::port::Host,vp2s::SceneOwner {
    unsigned enqueues=0;
    bool pause=false;
    bool reference=false,rejectBrightness=false;
    std::optional<vp2s::NativeSphereVisibility> sphereReference;
    std::vector<vp2s::NativeBrightness> brightness;
    struct Pause{};
    std::vector<uint32_t> renderCalls;
    vp2s::NativeScene scene;
    std::optional<vp2s::NativeVisibilityInputs> lastVisibility;
    vp2s::NativeScene &nativeScene()override{return scene;}
    void drawNativeBrightness(const vp2s::NativeBrightness &effect)override{
        if(rejectBrightness)throw std::runtime_error("fixture renderer rejected brightness");
        brightness.push_back(effect);
    }
    bozo::libs::Libraries &libraries()override{throw std::runtime_error("libraries");}
    bool nativeGraphics()const override{return true;}
    bool nativeInstruction(uint8_t *r,R5900Context *c,Runtime *rt,uint32_t pc)override{
        if(sphereReference && (pc==0x220ba4 || pc==0x220ba8 || pc==0x220bb4 || pc==0x220bdc || pc==0x220ca0 || pc==0x220c30 || pc==0x220c74)){
            const auto &s=*sphereReference;
            if(pc==0x220ba4)c->r[5].ud[0]=s.outside?1:0;
            else if(pc==0x220ba8)c->r[4].ud[0]=s.intersects?1:0;
            else if(pc==0x220c30)return true;
            else if(pc==0x220c74){check(s.angle.has_value());c->r[5].ud[0]=*s.angle;}
            else {const auto &value=pc==0x220bb4?s.projected:pc==0x220bdc?s.nearPoint:s.farPoint;std::memcpy(rt->memory.hostPointer(c->r[3].uw[0],16),value.data(),16);}
            return true;
        }
        if(reference && pc==0x2cb490){
            const auto object=c->r[5].uw[0]-0x90;const auto *source=rt->memory.flat()+object;
            vp2s::NativeBrightness effect{.object=object,.enabled=source[0xa4]!=0};
            if(effect.enabled)for(unsigned i=0;i<3;++i){
                std::memcpy(&effect.gain[i],source+0xc0+i*4,4);
                effect.high[i]=float(source[0xac+i])/255;effect.low[i]=float(source[0xb0+i])/255;
            }
            drawNativeBrightness(effect);c->r[4].sd[0]=static_cast<int32_t>(object);return true;
        }
        if(auto handled=vp2s::nativeTextureManagerInstruction(c,rt,pc))return *handled;
        if(auto handled=vp2s::nativeVisibilityInstruction(c,rt,pc)){
            if(pc==0x2206b8)lastVisibility=scene.visibility(c->r[29].uw[0]);return *handled;
        }
        if(vp2s::nativeSceneInstruction(r,c,rt,pc) || vp2s::nativeMathInstruction(r,c,rt,pc))return true;
        throw std::runtime_error("unported graphics fixture algorithm");
    }
    void frameEnd(Runtime *,R5900Context *)override{throw std::runtime_error("frame");}
    bool callLibrary(Runtime *,R5900Context *,uint32_t)override{return false;}
    void libraryCall(bozo::ee::Dispatcher &d,R5900Context *c,uint32_t pc)override{
        if(pc==0x1130f0){
            check(c->r[4].uw[0]==0x1b0000);renderCalls.push_back(pc);
            ++*d.runtime().memory.hostPointer(0x1b0000,1);c->r[2].ud[0]=0x1234;c->pc=c->r[31].uw[0];
            if(pause)throw Pause{};return;
        }
        if(pc==0x209a30 || pc==0x112ba0){
            const auto &frame=scene.textureManagerFrame(c->r[30].uw[0]);check(frame.entered && !frame.left);
            ++*d.runtime().memory.hostPointer(frame.manager+0x2009,1);c->r[2].ud[0]=0;c->pc=c->r[31].uw[0];
            if(pause)throw Pause{};return;
        }
        if(pc==0x137460){
            const auto &frame=scene.textureManagerFrame(c->r[30].uw[0]);uint32_t manager;
            std::memcpy(&manager,d.runtime().memory.flat()+0x35de38,4);check(manager==frame.manager && manager<0x2000000);
            ++*d.runtime().memory.hostPointer(manager+0x2008,1);c->r[2].ud[0]=7;c->pc=c->r[31].uw[0];
            if(pause)throw Pause{};return;
        }
        if(pc==0x21fab0 || pc==0x10d0f0 || pc==0x101080 || pc==0x10e820 || pc==0x11f4b0 || pc==0x10e290){
            renderCalls.push_back(pc);
            if(pc==0x10d0f0)c->r[2].ud[0]=0x1c8d00;
            else if(pc==0x101080){check(c->r[4].uw[0]==0x1c8d00);c->r[2].ud[0]=0x1b0000;}
            else if(pc==0x10e820){check(c->r[4].uw[0]==0x1b0000 && c->r[5].uw[0]==1);}
            else if(pc==0x10e290){check(c->r[4].uw[0]==0x1b0000);}
            else c->r[2].ud[0]=0x1234;
            c->pc=c->r[31].uw[0];if(pause)throw Pause{};return;
        }
        if(pc==0x2082f0){
            const float first=1,second=2,clip=999,view=888;
            std::memcpy(d.runtime().memory.hostPointer(c->r[5].uw[0],4),&first,4);
            std::memcpy(d.runtime().memory.hostPointer(c->r[6].uw[0],4),&second,4);
            std::memcpy(d.runtime().memory.hostPointer(c->r[4].uw[0]+0x3f0,4),&clip,4);
            std::memcpy(d.runtime().memory.hostPointer(c->r[4].uw[0]+0x2f0,4),&view,4);
            c->pc=c->r[31].uw[0];if(pause)throw Pause{};return;
        }else if(pc==0x201f20){
            check(c->r[4].uw[0]==0x180000);
            if(c->r[31].uw[0]==0x208a98){check(c->r[5].uw[0]==0x1b0000);scene.publishCamera(&d.runtime(),c->r[17].uw[0]);}
            else if(c->r[31].uw[0]==0x2088f4){check(c->r[5].uw[0]==0x190220);scene.selectCamera(&d.runtime(),0x190000);}
            else check(c->r[5].uw[0]==0x190000);
            ++enqueues;c->r[2].sd[0]=1;
        }else if(pc==0x170100)c->r[2].sd[0]=0x1c0000;
        else if(pc==0x2138f0){auto *to=d.runtime().memory.hostPointer(c->r[4].uw[0],16);auto *from=d.runtime().memory.hostPointer(c->r[5].uw[0],16);check(to && from);std::memcpy(to,from,16);}
        else if(pc==0x215870){const float angles[4]={0.1f,0.2f,0.3f,0};auto *to=d.runtime().memory.hostPointer(c->r[4].uw[0],16);check(to);std::memcpy(to,angles,16);}
        else throw std::runtime_error("unexpected native scene leaf");
        c->pc=c->r[31].uw[0];
    }
    void vu0Microprogram(bozo::ee::Dispatcher &,R5900Context *,uint32_t)override{throw std::runtime_error("unexpected VU execution");}
    void ioRead(bozo::ee::Dispatcher &,R5900Context *,uint32_t,uint32_t,uint64_t[2])override{throw std::runtime_error("unexpected device read");}
    void ioWrite(bozo::ee::Dispatcher &,R5900Context *,uint32_t,uint32_t,const uint64_t[2])override{throw std::runtime_error("unexpected device write");}
    bool cop0Condition(bozo::ee::Dispatcher &,R5900Context *)override{throw std::runtime_error("unexpected device completion condition");}
    void fault(bozo::ee::Dispatcher &,R5900Context *,const std::string &s)override{throw std::runtime_error(s);}
};
}
int main(){try{
    Host oldHost,nativeHost;bozo::ee::Dispatcher old(oldHost),native(nativeHost);
    oldHost.reference=true;
    old.setFunctions(install_original_function_table,install_original_function_count,install_original_resume_table,install_original_resume_count);
    native.setFunctions(install_adapted_function_table,install_adapted_function_count,install_adapted_resume_table,install_adapted_resume_count);
    old.runtime().port=&oldHost;native.runtime().port=&nativeHost;
    old.boot(0x29e2e0,0x1fff000);native.boot(0x29e2e0,0x1fff000);old.bindLibrary(0x201f20);
    for(auto *d:{&old,&native})for(uint32_t pc:{0x170100u,0x2138f0u,0x215870u,0x2082f0u})d->bindLibrary(pc);
    for(auto *d:{&old,&native})for(uint32_t pc:{0x21fab0u,0x10d0f0u,0x101080u,0x10e820u,0x11f4b0u,0x10e290u})d->bindLibrary(pc);
    old.bindLibrary(0x137460);native.bindLibrary(0x137460);old.bindLibrary(0x209a30);native.bindLibrary(0x209a30);
    old.bindLibrary(0x112ba0);native.bindLibrary(0x112ba0);
    old.bindLibrary(0x1130f0);native.bindLibrary(0x1130f0);
    for(unsigned seed=0;seed<64;++seed){
        auto *a=old.runtime().memory.flat(),*b=native.runtime().memory.flat();
        std::memset(a,seed+1,bozo::kFlatBytes);uint32_t queue=0x180000;std::memcpy(a+0x35dde0,&queue,4);
        std::memcpy(b,a,bozo::kFlatBytes);
        R5900Context x{},y{};
        for(unsigned i=1;i<32;++i){x.r[i].ud[0]=0x1234000000000000ull+seed*32+i;x.r[i].ud[1]=~x.r[i].ud[0];}
        x.r[4].ud[0]=0x190000;x.r[29].ud[0]=0x1fff000;x.r[31].ud[0]=0x170000;y=x;
        old.runtime().functions.generated(0x29e2e0)(a,&x,&old.runtime());
        native.runtime().functions.generated(0x29e2e0)(b,&y,&native.runtime());
        check(x.pc==0x170000 && y.pc==x.pc && oldHost.enqueues==seed+1 && nativeHost.enqueues==0);
        check(b[0x190004]==0 && b[0x190005]==255);
        check(!std::memcmp(a,b,bozo::kFlatBytes));
        // The void producer's enqueue result and transient call ra are dead in
        // its only audited caller. No completion callback/state is synthesized.
        x.r[2]=y.r[2];check(!std::memcmp(x.r,y.r,sizeof(x.r)));
    }
    for(unsigned seed=0;seed<64;++seed){
        auto *a=old.runtime().memory.flat(),*b=native.runtime().memory.flat();std::memset(a,seed+1,bozo::kFlatBytes);
        uint32_t queue=0x180000,type=0x1591d0;std::memcpy(a+0x35ddd8,&queue,4);std::memcpy(a+0x190000,&type,4);
        a[0x190050]=0;a[0x190051]=seed;std::memcpy(b,a,bozo::kFlatBytes);
        R5900Context x{},y{};x.r[4].ud[0]=0x190000;x.r[5].ud[0]=0;x.r[29].ud[0]=0x1fff000;x.r[31].ud[0]=0x170000;y=x;
        old.runtime().functions.generated(0x29e150)(a,&x,&old.runtime());native.runtime().functions.generated(0x29e150)(b,&y,&native.runtime());
        check(a[0x190050]==1 && b[0x190050]==0 && a[0x190051]==0 && b[0x190051]==0);
        // No native job exists, so its legacy busy store is deliberately absent.
        a[0x190050]=0;check(!std::memcmp(a,b,bozo::kFlatBytes));
        check(x.cycles==y.cycles+8 && x.checkpoints==y.checkpoints+1);x.cycles-=8;--x.checkpoints;
        // Only the original out-call asks the dispatcher for its host slice
        // deadline. This is scheduling metadata, not a program result.
        check(x.cycleLimit==y.cycleLimit || y.cycleLimit==~0ull);x.cycleLimit=y.cycleLimit;
        check(!std::memcmp(&x,&y,sizeof(x)));
    }
    for(unsigned mode:{1u,128u,255u}){
        auto *b=native.runtime().memory.ram();R5900Context c{};c.r[4].ud[0]=0x190000;c.r[5].ud[0]=mode;
        b[0x190050]=0;bool rejected=false;try{vp2s::nativeMathInstruction(b,&c,&native.runtime(),0x29e160);}catch(const std::runtime_error &){rejected=true;}
        check(rejected && b[0x190050]==0);
    }
    for(unsigned seed=0;seed<64;++seed){
        auto &a=old.runtime();auto &b=native.runtime();std::memset(a.memory.flat(),0,bozo::kFlatBytes);
        const auto word=[&](uint32_t at,uint32_t value){std::memcpy(a.memory.ram()+at,&value,4);};
        word(0x35dde0,0x180000);word(0x190000,0x1a0000);word(0x1a0068,0x170100);
        word(0x1908e0,0x1b0000);word(0x1b0000,0x153140);word(0x1905c8,0x1d0000);word(0x1905a0,0x123400+seed);
        a.memory.ram()[0x190445]=seed&1;
        for(unsigned i=0;i<48;++i){const float value=float(i+seed)/128.f;std::memcpy(a.memory.ram()+0x1902f0+i*4,&value,4);}
        const float fog[2]={127.f,-1024.f};std::memcpy(a.memory.ram()+0x1905a8,fog,8);std::memcpy(b.memory.flat(),a.memory.flat(),bozo::kFlatBytes);
        R5900Context x{},y{};x.r[4].ud[0]=0x190000;x.r[29].ud[0]=0x1fff000;x.r[31].ud[0]=0x170000;y=x;
        const auto count=nativeHost.scene.publicationCount();
        a.functions.generated(0x208900)(a.memory.flat(),&x,&a);b.functions.generated(0x208900)(b.memory.flat(),&y,&b);
        const unsigned published=!(seed&1);check(nativeHost.scene.publicationCount()==count+published);
        check(!std::memcmp(a.memory.flat(),b.memory.flat(),bozo::kFlatBytes));
        check(x.cycles==y.cycles+published*8 && x.checkpoints==y.checkpoints+published);
        x.cycles-=published*8;x.checkpoints-=published;x.cycleLimit=y.cycleLimit;
        // The void camera method's enqueue result is dead. Everything else,
        // including source records, CPU temporaries and vector/flag state matches.
        x.r[2]=y.r[2];check(!std::memcmp(&x,&y,sizeof(x)));
        if(published){auto view=nativeHost.scene.camera(0x190000);check(view && view->fogColour==0x123400+seed);
            check(!std::memcmp(view->view.data(),a.memory.ram()+0x1902f0,64) && !std::memcmp(view->screen.data(),a.memory.ram()+0x190330,64) && !std::memcmp(view->guard.data(),a.memory.ram()+0x190370,64));
            check(view->fog[0]==127 && view->fog[1]==-1024);
            const auto colour=view->fogColour;word(0x1905a0,0);check(view->fogColour==colour);
        }
    }
    for(unsigned seed=0;seed<64;++seed){
        auto &a=old.runtime(),&b=native.runtime();std::memset(a.memory.flat(),seed+1,bozo::kFlatBytes);
        const uint32_t camera=seed&1?0x180000:0x190000;
        std::memcpy(b.memory.flat(),a.memory.flat(),bozo::kFlatBytes);
        R5900Context x{},y{};x.r[4].ud[0]=camera;x.r[31].ud[0]=0x170000;
        std::memset(x.vu0_vf,0x6a,sizeof(x.vu0_vf));std::memset(x.vi,0x7b,sizeof(x.vi));y=x;
        auto previous=nativeHost.scene.frustum();const auto count=nativeHost.scene.frustumPublicationCount();
        a.functions.generated(0x207cc0)(a.memory.flat(),&x,&a);b.functions.generated(0x207cc0)(b.memory.flat(),&y,&b);
        check(!std::memcmp(&x,&y,sizeof(x)) && !std::memcmp(a.memory.flat(),b.memory.flat(),bozo::kFlatBytes));
        check(nativeHost.scene.frustumPublicationCount()==count+1);
        auto view=nativeHost.scene.frustum();check(view && view->object==camera);
        check(!std::memcmp(view->points.data(),a.memory.flat()+camera+0x460,160) && !std::memcmp(view->normals.data(),a.memory.flat()+camera+0x500,160));
        if(previous)check(previous!=view && std::bit_cast<uint32_t>(previous->points[0][0])==0x01010101u*seed);
        std::memset(b.memory.flat()+camera+0x460,0,320);check(std::bit_cast<uint32_t>(view->points[0][0])==0x01010101u*(seed+1));
    }
    bool invalid=false;R5900Context bad{};bad.pc=0x207ce0;
    try{vp2s::nativeSceneInstruction(nullptr,&bad,&native.runtime(),0x207ce0);}catch(const std::runtime_error &){invalid=true;}check(invalid);
    for(unsigned seed=0;seed<64;++seed){
        auto &a=old.runtime(),&b=native.runtime();std::memset(a.memory.flat(),0,bozo::kFlatBytes);
        constexpr uint32_t object=0x180000,camera=0x190000;
        const auto word=[&](uint32_t at,uint32_t v){std::memcpy(a.memory.flat()+at,&v,4);};
        word(object+8,object);word(object+0x4080,0x1a0000);word(0x1a0094,seed%4==0?0:camera);
        a.memory.flat()[camera+0x5a4]=(seed&2)!=0;
        for(unsigned i=0;i<16;++i){const float v=float(seed+i)/32;std::memcpy(a.memory.flat()+camera+0x3f0+i*4,&v,4);std::memcpy(a.memory.flat()+camera+0x2f0+i*4,&v,4);}
        std::memcpy(b.memory.flat(),a.memory.flat(),bozo::kFlatBytes);oldHost.lastVisibility.reset();nativeHost.lastVisibility.reset();
        R5900Context x{},y{};x.r[4].ud[0]=object;x.r[29].ud[0]=seed&1?0x70003f00:0x1fff000;x.r[31].ud[0]=0x170000;
        std::memset(x.vu0_vf,0x6a,sizeof(x.vu0_vf));y=x;
        oldHost.pause=false;nativeHost.pause=(seed&32)!=0;
        a.functions.generated(0x2205c0)(a.memory.flat(),&x,&a);
        auto fn=b.functions.generated(0x2205c0);unsigned attempts=0;
        while(true){try{fn(b.memory.flat(),&y,&b);break;}catch(const Host::Pause &){}
            check(++attempts<4);auto entry=b.functions.resumeEntry(y.pc);check(entry);fn=entry->resume;}
        x.cycleLimit=y.cycleLimit;
        check(!std::memcmp(&x,&y,sizeof(x)) && !std::memcmp(a.memory.flat(),b.memory.flat(),bozo::kFlatBytes));
        const bool expected=seed%4!=0;check(nativeHost.lastVisibility.has_value()==expected);
        if(expected){const auto &v=*nativeHost.lastVisibility;check(v.scene==object && v.camera==camera && v.viewReady && v.frustum && v.frustum->object==camera);
            check(v.clip[0]==float(seed)/32 && !std::memcmp(v.clip.data()+1,a.memory.flat()+camera+0x3f4,60) && !std::memcmp(v.view.data(),a.memory.flat()+camera+0x2f0,64));
            std::memset(b.memory.flat()+camera,0,0x600);check(v.clip[0]==float(seed)/32);}
        bool released=false;try{nativeHost.scene.visibility((seed&1?0x70003f00:0x1fff000)-0x130);}catch(const std::runtime_error &){released=true;}check(released);
    }
    nativeHost.scene.beginVisibility(0x1fff000,0x180000);bool duplicate=false;
    try{nativeHost.scene.beginVisibility(0x1fff000,0x180000);}catch(const std::runtime_error &){duplicate=true;}check(duplicate);
    nativeHost.scene.finishVisibility(0x1fff000,0x180000);
    for(unsigned seed=0;seed<64;++seed){
        auto &a=old.runtime(),&b=native.runtime();std::memset(a.memory.flat(),0,bozo::kFlatBytes);
        constexpr uint32_t object=0x180000,scene=0x190000;const uint32_t type=0x1591f0,stamp=0x12340000+seed;
        std::memcpy(a.memory.flat()+object,&type,4);std::memcpy(a.memory.flat()+object+0x18,&scene,4);std::memcpy(a.memory.flat()+object+0x14,&stamp,4);
        std::memcpy(b.memory.flat(),a.memory.flat(),bozo::kFlatBytes);oldHost.pause=false;nativeHost.pause=(seed&32)!=0;
        oldHost.renderCalls.clear();nativeHost.renderCalls.clear();
        R5900Context x{},y{};x.r[4].ud[0]=object;x.r[29].ud[0]=seed&1?0x70003f00:0x1fff000;x.r[31].ud[0]=0x170000;y=x;
        a.functions.generated(0x29e420)(a.memory.flat(),&x,&a);
        auto fn=b.functions.generated(0x29e420);unsigned attempts=0;
        while(true){try{fn(b.memory.flat(),&y,&b);break;}catch(const Host::Pause &){}
            check(++attempts<16);auto entry=b.functions.resumeEntry(y.pc);check(entry);fn=entry->resume;}
        x.cycleLimit=y.cycleLimit;
        check(!std::memcmp(&x,&y,sizeof(x)) && !std::memcmp(a.memory.flat(),b.memory.flat(),bozo::kFlatBytes));
        check(oldHost.renderCalls==nativeHost.renderCalls && nativeHost.renderCalls.size()==8);
        uint32_t actualStamp;std::memcpy(&actualStamp,b.memory.flat()+object+0x14,4);check(actualStamp==stamp);
        std::memset(a.memory.flat(),0,bozo::kFlatBytes);a.memory.flat()[scene+0x40dc]=(seed&1)!=0;
        std::memcpy(b.memory.flat(),a.memory.flat(),bozo::kFlatBytes);
        x={};x.r[4].ud[0]=scene;x.r[5].ud[0]=seed&1;x.r[31].ud[0]=0x170000;y=x;
        a.functions.generated(0x221030)(a.memory.flat(),&x,&a);b.functions.generated(0x221030)(b.memory.flat(),&y,&b);
        check(!std::memcmp(&x,&y,sizeof(x)) && !std::memcmp(a.memory.flat(),b.memory.flat(),bozo::kFlatBytes));
    }
    {auto &b=native.runtime();const uint32_t type=0x1591e0;std::memcpy(b.memory.flat()+0x180000,&type,4);
        R5900Context bad{};bad.r[16].ud[0]=0x180000;bad.r[1].ud[0]=0x10000000;const auto saved=bad;bool rejected=false;
        try{vp2s::nativeSceneInstruction(nullptr,&bad,&b,0x29e43c);}catch(const std::runtime_error &){rejected=true;}
        check(rejected && !std::memcmp(&bad,&saved,sizeof(bad)));}
    for(unsigned seed=0;seed<64;++seed){
        auto &a=old.runtime(),&b=native.runtime();std::memset(a.memory.flat(),0,bozo::kFlatBytes);
        constexpr uint32_t object=0x180000,manager=0x1b0000;
        const auto word=[&](uint32_t at,uint32_t v){std::memcpy(a.memory.flat()+at,&v,4);};
        word(0x35de38,manager);word(0x35ddc0,0x1d0000);word(0x35ddc8,0x1c0000);word(0x35ddd0,0x1c2000);word(object+0x4080,0x1a0000);
        std::memset(a.memory.flat()+manager,seed+1,0x2910);std::memset(a.memory.hostPointer(0x70000000,0x2910),0x5a,0x2910);
        std::memcpy(b.memory.flat(),a.memory.flat(),bozo::kFlatBytes);oldHost.pause=false;nativeHost.pause=(seed&32)!=0;
        R5900Context x{},y{};x.r[4].ud[0]=object;x.r[29].ud[0]=seed&1?0x70003f00:0x1fff000;x.r[31].ud[0]=0x170000;y=x;
        a.functions.generated(0x221260)(a.memory.flat(),&x,&a);auto fn=b.functions.generated(0x221260);unsigned attempts=0;
        while(true){try{fn(b.memory.flat(),&y,&b);break;}catch(const Host::Pause &){}
            check(++attempts<8);auto entry=b.functions.resumeEntry(y.pc);check(entry);fn=entry->resume;}
        x.cycleLimit=y.cycleLimit;check(!std::memcmp(&x,&y,sizeof(x)) && !std::memcmp(a.memory.flat(),b.memory.flat(),bozo::kFlatBytes));
        uint32_t actual;std::memcpy(&actual,b.memory.flat()+0x35de38,4);check(actual==manager && b.memory.flat()[manager+0x2008]==seed+2);
        for(unsigned i=0;i<0x2910;++i)check(*b.memory.hostPointer(0x70000000+i,1)==0x5a);
        bool released=false;try{nativeHost.scene.textureManagerFrame((seed&1?0x70003f00:0x1fff000)-0xd0);}catch(const std::runtime_error &){released=true;}check(released);
    }
    {auto &b=native.runtime();auto &scene=nativeHost.scene;constexpr uint32_t stack=0x1fff000,object=0x180000,manager=0x1b0000;
        uint32_t pending=1;std::memcpy(b.memory.flat()+0x1c1000,&pending,4);bool rejected=false;
        try{scene.beginTextureManagerFrame(&b,stack,object,manager);}catch(const std::runtime_error &){rejected=true;}check(rejected);
        pending=0;std::memcpy(b.memory.flat()+0x1c1000,&pending,4);scene.beginTextureManagerFrame(&b,stack,object,manager);
        rejected=false;try{scene.textureManagerBoundary(&b,stack,object,manager+16,manager,false);}catch(const std::runtime_error &){rejected=true;}
        check(rejected && !scene.textureManagerFrame(stack).entered);scene.textureManagerBoundary(&b,stack,object,manager,manager,false);
        R5900Context profile{};profile.r[30].ud[0]=stack;profile.r[16].ud[0]=object;profile.r[1].ud[0]=0x10000000;
        const auto saved=profile;std::vector<uint8_t> before(b.memory.flat(),b.memory.flat()+bozo::kFlatBytes);
        check(vp2s::nativeSceneInstruction(nullptr,&profile,&b,0x221698));
        check(vp2s::nativeSceneInstruction(nullptr,&profile,&b,0x22169c));
        check(!std::memcmp(&profile,&saved,sizeof(profile)) && !std::memcmp(before.data(),b.memory.flat(),before.size()));
        profile.r[16].ud[0]=object+16;rejected=false;
        try{vp2s::nativeSceneInstruction(nullptr,&profile,&b,0x221698);}catch(const std::runtime_error &){rejected=true;}check(rejected);
        rejected=false;try{scene.textureManagerBoundary(&b,stack,object,manager,manager,false);}catch(const std::runtime_error &){rejected=true;}check(rejected);
        scene.finishTextureManagerFrame(&b,stack,object);}
    for(unsigned seed=0;seed<64;++seed){
        auto &a=old.runtime(),&b=native.runtime();std::memset(a.memory.flat(),0,bozo::kFlatBytes);
        const auto word=[&](uint32_t at,uint32_t v){std::memcpy(a.memory.flat()+at,&v,4);};
        word(0x35dde0,0x180000);word(0x190220,0x153120);word(0x1908e0,0x1b0000);word(0x1b0000,0x153140);word(0x1905a0,0x123400+seed);
        for(unsigned i=0;i<48;++i){const float value=float(seed+i)/128;std::memcpy(a.memory.flat()+0x1902f0+i*4,&value,4);}
        std::memcpy(b.memory.flat(),a.memory.flat(),bozo::kFlatBytes);R5900Context x{},y{};
        x.r[4].ud[0]=0x190000;x.r[29].ud[0]=seed&1?0x70003f00:0x1fff000;x.r[31].ud[0]=0x170000;y=x;
        const auto enqueues=oldHost.enqueues;const auto count=nativeHost.scene.publicationCount();
        a.functions.generated(0x2088d0)(a.memory.flat(),&x,&a);b.functions.generated(0x2088d0)(b.memory.flat(),&y,&b);
        check(oldHost.enqueues==enqueues+1 && nativeHost.scene.publicationCount()==count+1);
        check(!std::memcmp(a.memory.flat(),b.memory.flat(),bozo::kFlatBytes));
        check(x.cycles==y.cycles+8 && x.checkpoints==y.checkpoints+1);x.cycles-=8;--x.checkpoints;x.cycleLimit=y.cycleLimit;x.r[2]=y.r[2];
        check(!std::memcmp(&x,&y,sizeof(x)));auto camera=nativeHost.scene.drawingCamera();check(camera && camera->object==0x190000 && camera->fogColour==0x123400+seed);
        check(!std::memcmp(camera->view.data(),a.memory.flat()+0x1902f0,64));
        std::memset(b.memory.flat()+0x1902f0,0,64);check(camera->view[0]==float(seed)/128);
    }
    for(unsigned seed=0;seed<64;++seed){
        auto &a=old.runtime(),&b=native.runtime();std::memset(a.memory.flat(),0,bozo::kFlatBytes);
        constexpr uint32_t scene=0x180000,object=0x190000;
        const auto word=[&](uint32_t at,uint32_t v){std::memcpy(a.memory.flat()+at,&v,4);};
        word(0x35ddf8,scene);word(0x35dd78,0x1b0000);word(scene+0x4088,seed&8?0:0x1c0000);
        word(scene+0x40a8,seed&2?object+16:object);word(scene+0x40ac,seed&2?object+16:object);
        word(scene+0x40cc,0x12345678+seed);word(scene+0x40a4,0xabcdef00+seed);
        a.memory.flat()[object+0x65]=seed&1;a.memory.flat()[scene+0x40dc]=1;a.memory.flat()[scene+0x40dd]=1;
        std::memcpy(b.memory.flat(),a.memory.flat(),bozo::kFlatBytes);
        R5900Context x{},y{};x.r[4].ud[0]=object;x.r[29].ud[0]=seed&4?0x70003f00:0x1fff000;x.r[31].ud[0]=0x170000;y=x;
        oldHost.pause=false;nativeHost.pause=seed&32;const auto calls=nativeHost.renderCalls.size();
        a.functions.generated(0x21c9a0)(a.memory.flat(),&x,&a);auto fn=b.functions.generated(0x21c9a0);unsigned attempts=0;
        while(true){try{fn(b.memory.flat(),&y,&b);break;}catch(const Host::Pause &){}
            check(++attempts<2);auto entry=b.functions.resumeEntry(y.pc);check(entry);fn=entry->resume;}
        x.cycleLimit=y.cycleLimit;check(!std::memcmp(&x,&y,sizeof(x)) && !std::memcmp(a.memory.flat(),b.memory.flat(),bozo::kFlatBytes));
        check(nativeHost.renderCalls.size()==calls+(!(seed&1) && !(seed&2)));
        uint32_t stamp;std::memcpy(&stamp,b.memory.flat()+scene+0x40a4,4);check(stamp==0xabcdef00+seed);
        check(b.memory.flat()[object+0x64]==0 && b.memory.flat()[object+0x62]==1);
        check(b.memory.flat()[scene+0x40dc]==((seed&1 || seed&2)?1:0));
        check(b.memory.flat()[scene+0x40dd]==((!(seed&1) || seed&2)?1:0));
        check(b.memory.flat()[0x1c3e6a]==((seed&1) && !(seed&2) && !(seed&8)?1:0));
    }
    for(unsigned seed=0;seed<64;++seed){
        auto &a=old.runtime(),&b=native.runtime();std::memset(a.memory.flat(),0,bozo::kFlatBytes);
        constexpr uint32_t scene=0x180000,object=0x190000,manager=0x1b0000,frame=0x1ffe000;
        const auto word=[&](uint32_t at,uint32_t v){std::memcpy(a.memory.flat()+at,&v,4);};
        word(0x35ddf8,scene);word(0x35dd78,0x1b0000);word(0x35de38,manager);
        word(0x35ddc8,0x1c0000);word(0x35ddd0,0x1c2000);word(scene+0x40e8,manager);
        word(scene+0x4444,object);word(scene+0x40a8,object);a.memory.flat()[scene+0x40dc]=1;
        word(object,0x159d10);word(object+0x90,0x159d8c);word(object+0xa8,1);
        a.memory.flat()[object+0xa4]=seed&1;word(object+0xac,0xa08060+seed);word(object+0xb0,0x301010+seed);
        for(unsigned i=0;i<3;++i){const float gain=float(seed+i)/16;std::memcpy(a.memory.flat()+object+0xc0+i*4,&gain,4);}
        std::memcpy(b.memory.flat(),a.memory.flat(),bozo::kFlatBytes);
        for(auto *d:{&old,&native}){auto &s=d==&old?oldHost.scene:nativeHost.scene;
            s.beginTextureManagerFrame(&d->runtime(),frame,scene,manager);s.textureManagerBoundary(&d->runtime(),frame,scene,manager,manager,false);}
        R5900Context x{},y{};x.r[4].ud[0]=object;x.r[30].ud[0]=frame;x.r[29].ud[0]=seed&2?0x70003f00:0x1fff000;x.r[31].ud[0]=0x170000;y=x;
        oldHost.pause=false;nativeHost.pause=seed&32;const auto count=nativeHost.brightness.size();
        a.functions.generated(0x2cb470)(a.memory.flat(),&x,&a);auto fn=b.functions.generated(0x2cb470);unsigned attempts=0;
        while(true){try{fn(b.memory.flat(),&y,&b);if(y.pc==0x170000)break;}catch(const Host::Pause &){}
            check(++attempts<4);auto entry=b.functions.resumeEntry(y.pc);check(entry);fn=entry->resume;}
        x.cycleLimit=y.cycleLimit;
        check(!std::memcmp(&x,&y,sizeof(x)) && !std::memcmp(a.memory.flat(),b.memory.flat(),bozo::kFlatBytes));
        check(nativeHost.brightness.size()==count+1);const auto held=nativeHost.brightness.back(),expected=oldHost.brightness.back();
        check(held.object==object && held.enabled==bool(seed&1) && held.gain==expected.gain && held.high==expected.high && held.low==expected.low);
        check(b.memory.flat()[scene+0x40dc]==0 && b.memory.flat()[object+0x62]==1 && b.memory.flat()[manager]==1);
        std::memset(b.memory.flat()+object+0xc0,0,12);check(nativeHost.brightness.back().gain==held.gain);
        oldHost.scene.finishTextureManagerFrame(&a,frame,scene);nativeHost.scene.finishTextureManagerFrame(&b,frame,scene);
    }
    {auto &b=native.runtime();constexpr uint32_t scene=0x180000,object=0x190000,manager=0x1b0000,frame=0x1ffe000;
        const auto word=[&](uint32_t at,uint32_t v){std::memcpy(b.memory.flat()+at,&v,4);};
        word(scene+0x40a8,object);b.memory.flat()[scene+0x40dc]=1;
        nativeHost.scene.beginTextureManagerFrame(&b,frame,scene,manager);
        nativeHost.scene.textureManagerBoundary(&b,frame,scene,manager,manager,false);
        R5900Context c{};c.pc=0x2cb470;c.r[5].ud[0]=object+0x90;c.r[30].ud[0]=frame;
        const auto saved=c;std::vector<uint8_t> before(b.memory.flat(),b.memory.flat()+bozo::kFlatBytes);
        nativeHost.rejectBrightness=true;bool rejected=false;
        try{vp2s::nativeSceneInstruction(nullptr,&c,&b,0x2cb490);}catch(const std::runtime_error &){rejected=true;}
        check(rejected && !std::memcmp(&saved,&c,sizeof(c)) && !std::memcmp(before.data(),b.memory.flat(),before.size()));
        nativeHost.rejectBrightness=false;
        for(uint32_t badMode:{0u,2u,3u}){word(object+0xa8,badMode);rejected=false;
            try{vp2s::nativeBrightness(&b,object);}catch(const std::runtime_error &){rejected=true;}check(rejected);}
        word(object+0xa8,1);word(object+0xc0,0x7fc00000);rejected=false;
        try{vp2s::nativeBrightness(&b,object);}catch(const std::runtime_error &){rejected=true;}check(rejected);
        nativeHost.scene.finishTextureManagerFrame(&b,frame,scene);
    }
    constexpr float planePoints[6][4]={{-10,0,0,0},{10,0,0,0},{0,-10,0,0},{0,10,0,0},{0,0,1,0},{0,0,100,0}};
    constexpr float planeNormals[6][4]={{1,0,0,0},{-1,0,0,0},{0,1,0,0},{0,-1,0,0},{0,0,1,0},{0,0,-1,0}};
    vp2s::FrustumResult planes{};std::memcpy(planes.points.data(),planePoints,sizeof(planePoints));std::memcpy(planes.normals.data(),planeNormals,sizeof(planeNormals));
    constexpr float innerPoints[4][4]={{-5,0,0,0},{5,0,0,0},{0,-5,0,0},{0,5,0,0}};
    std::memcpy(planes.points.data()+6,innerPoints,sizeof(innerPoints));std::memcpy(planes.normals.data()+6,planeNormals,sizeof(innerPoints));
    vp2s::math::Matrix clip{_mm_setr_ps(1,0,0,0),_mm_setr_ps(0,1,0,0),_mm_setr_ps(0,0,1,0),_mm_setzero_ps()};
    const auto expectedSphere=[](float x,float y,float z,float radius){
        vp2s::NativeSphereVisibility out;out.projected={x/z,y/z,z,radius};out.nearPoint=out.farPoint=out.projected;
        out.nearPoint[2]=z-radius;out.farPoint[2]=z+radius;
        out.outside=x+10+radius<0 || 10-x+radius<0 || y+10+radius<0 || 10-y+radius<0 || z-1+radius<0 || 100-z+radius<0;
        out.intersects=z-1-radius<0 || 100-z-radius<0;out.input={x,y,z,radius};
        out.angle=x+5-radius<0 || 5-x-radius<0 || y+5-radius<0 || 5-y-radius<0?0x80:0;return out;
    };
    unsigned sphereCases=0;
    for(unsigned rounding:{_MM_ROUND_NEAREST,_MM_ROUND_DOWN,_MM_ROUND_UP,_MM_ROUND_TOWARD_ZERO})
    for(float x:{-12.f,-10.f,-9.f,0.f,9.f,10.f,12.f})for(float y:{-12.f,-10.f,-9.f,0.f,9.f,10.f,12.f})
    for(float z:{1.f,2.f,4.f,8.f,16.f,64.f,128.f})for(float radius:{0.f,1.f,2.f,4.f}){
        const auto expected=expectedSphere(x,y,z,radius);const auto saved=_mm_getcsr(),control=(saved&~_MM_ROUND_MASK)|rounding;_mm_setcsr(control);
        const auto actual=vp2s::sphereVisibility(clip,planes,_mm_setr_ps(x,y,z,radius));check(_mm_getcsr()==control);_mm_setcsr(saved);
        check(actual.outside==expected.outside && actual.intersects==expected.intersects && actual.projected==expected.projected && actual.nearPoint==expected.nearPoint && actual.farPoint==expected.farPoint);++sphereCases;
    }
    unsigned angleCases=0;
    for(unsigned rounding:{_MM_ROUND_NEAREST,_MM_ROUND_DOWN,_MM_ROUND_UP,_MM_ROUND_TOWARD_ZERO})
    for(float x:{-8.f,-6.f,-5.f,-4.f,0.f,4.f,5.f,6.f,8.f})for(float y:{-8.f,-6.f,-5.f,-4.f,0.f,4.f,5.f,6.f,8.f})for(float radius:{0.f,1.f,2.f,5.f,6.f}){
        const auto expected=*expectedSphere(x,y,4,radius).angle;const auto saved=_mm_getcsr(),control=(saved&~_MM_ROUND_MASK)|rounding;_mm_setcsr(control);
        const auto actual=vp2s::sphereAngleVisibility(planes,_mm_setr_ps(x,y,4,radius));check(_mm_getcsr()==control);_mm_setcsr(saved);check(actual==expected);++angleCases;
    }
    {auto signedPlanes=planes;for(unsigned i=6;i<10;++i){signedPlanes.points[i]=_mm_setzero_ps();signedPlanes.normals[i]=_mm_setr_ps(-0.f,-0.f,-0.f,0);}
        check(vp2s::sphereAngleVisibility(signedPlanes,_mm_setr_ps(1,1,1,0))==0x80);
        check(vp2s::sphereAngleVisibility(signedPlanes,_mm_setr_ps(1,1,1,-0.f))==0);
    }
    unsigned completed=0,angled=0;
    for(unsigned seed=0;seed<256;++seed){
        auto &a=old.runtime(),&b=native.runtime();std::memset(a.memory.flat(),seed+1,bozo::kFlatBytes);
        constexpr uint32_t scene=0x180000,camera=0x190000,object=0x1a0000;const uint32_t stack=seed&1?0x70003e00:0x1ffe000,source=seed&2?object+0x70:0x1c0000;
        const auto word=[&](uint32_t at,uint32_t v){std::memcpy(a.memory.hostPointer(at,4),&v,4);};
        word(object+8,scene);word(scene+0x7c,0x1d0000);word(scene+0x4368,0x1e0000);word(scene+0x436c,0x1f0000);
        word(stack+0xa0,0x170000);a.memory.hostPointer(stack+0xc0,1)[0]=seed&4?1:0;const uint16_t flags=0x10;std::memcpy(a.memory.hostPointer(object+0x6a,2),&flags,2);
        std::memcpy(a.memory.flat()+camera+0x3f0,clip.data(),64);std::memcpy(a.memory.flat()+camera+0x2f0,clip.data(),64);
        std::memcpy(a.memory.flat()+camera+0x460,planes.points.data(),160);std::memcpy(a.memory.flat()+camera+0x500,planes.normals.data(),160);
        const float x=float(int(seed%7)-3)*4,y=float(int(seed%5)-2)*5,z=float(1u<<(seed%8)),radius=float(seed%5);
        const float sphere[4]={x,y,z,radius};std::memcpy(a.memory.hostPointer(source,16),sphere,16);std::memcpy(b.memory.flat(),a.memory.flat(),bozo::kFlatBytes);
        const auto expected=expectedSphere(x,y,z,radius);oldHost.sphereReference=expected;nativeHost.sphereReference.reset();
        for(auto *d:{&old,&native}){auto &owner=d==&old?oldHost:nativeHost;
            owner.scene.publishFrustum(&d->runtime(),camera);owner.scene.beginVisibility(stack,scene);owner.scene.visibilityClip(&d->runtime(),stack,camera);owner.scene.visibilityView(&d->runtime(),stack,camera);}
        R5900Context xctx{};std::memset(xctx.vu0_vf,0xa5,sizeof(xctx.vu0_vf));xctx.vu0_status=0x1234;
        xctx.r[17].ud[0]=object;xctx.r[21].ud[0]=scene;xctx.r[22].ud[0]=source;xctx.r[29].ud[0]=stack;xctx.r[30].ud[0]=seed&8?1:0;xctx.f[20]=30;
        auto yctx=xctx;check(vp2s::nativeVisibilityInstruction(&yctx,&b,0x220b74)==true);
        // A real virtual callback may change source records after the initial
        // read. Both consumers must use the immutable numeric snapshot.
        std::memset(a.memory.hostPointer(source,16),0,16);std::memset(b.memory.hostPointer(source,16),0,16);
        for(auto *r:{&a,&b}){std::memset(r->memory.flat()+camera+0x4c0,0x7f,64);std::memset(r->memory.flat()+camera+0x560,0x7f,64);}
        xctx.pc=yctx.pc=0x220ba0;
        const auto oldEntry=a.functions.resumeEntry(xctx.pc),nativeEntry=b.functions.resumeEntry(yctx.pc);check(oldEntry && nativeEntry);
        oldEntry->resume(a.memory.flat(),&xctx,&a);nativeEntry->resume(b.memory.flat(),&yctx,&b);
        xctx.cycleLimit=yctx.cycleLimit;check(xctx.pc==0x170000 && !std::memcmp(&xctx,&yctx,sizeof(xctx)) && !std::memcmp(a.memory.flat(),b.memory.flat(),bozo::kFlatBytes));
        ++completed;if(!expected.outside && !expected.intersects){++angled;check(b.memory.flat()[object+0x66]==*expected.angle);}
    }
    check(angled && completed==256);oldHost.sphereReference.reset();
    {auto &r=native.runtime();auto &owner=nativeHost.scene;
        constexpr uint32_t scene=0x180000,camera=0x190000,object=0x1a0000,source=0x1c0000,stack=0x1ffe000;
        const float input[4]={0,0,4,1};std::memcpy(r.memory.flat()+source,input,16);
        std::memcpy(r.memory.flat()+camera+0x460,planes.points.data(),160);std::memcpy(r.memory.flat()+camera+0x500,planes.normals.data(),160);
        owner.publishFrustum(&r,camera);owner.beginVisibility(stack,scene);owner.visibilityClip(&r,stack,camera);owner.visibilityView(&r,stack,camera);owner.visibilitySphere(&r,stack,object,source);
        R5900Context c{};c.r[17].ud[0]=object;c.r[21].ud[0]=scene;c.r[22].ud[0]=source;c.r[29].ud[0]=stack;
        auto reject=[&](auto f){const auto saved=c;std::vector<uint8_t> ram(r.memory.flat(),r.memory.flat()+bozo::kFlatBytes);bool bad=false;
            try{f();}catch(const std::runtime_error &){bad=true;}
            check(bad && !std::memcmp(&saved,&c,sizeof(c)) && !std::memcmp(ram.data(),r.memory.flat(),ram.size()));};
        reject([&]{vp2s::nativeVisibilityInstruction(&c,&r,0x220c74);});
        reject([&]{owner.visibilityAngle(stack,object+16,source);});
        std::memset(r.memory.flat()+source,0xff,16);owner.visibilityAngle(stack,object,source);
        const auto held=owner.visibilitySphere(stack,object,source);check(held.angle==0 && held.input[2]==4);
        reject([&]{owner.visibilityAngle(stack,object,source);});
        check(vp2s::nativeVisibilityInstruction(&c,&r,0x220c74)==true && c.r[5].ud[0]==0);
        owner.finishVisibility(stack,scene);reject([&]{vp2s::nativeVisibilityInstruction(&c,&r,0x220c74);});
        check(held.angle==0 && held.input[2]==4);
        // A sphere its object has not set yet (map 408's bytes: exponent-255 x, a negative radius; or only a negative
        // radius) is outside and not intersecting, and the projected point keeps object +70.
        const uint32_t unset[2][4]={{0xffffffffu,0xf2ffffffu,0xf1ffffffu,0xf0ffffffu},{0x3f800000u,0,0x40800000u,0xbf800000u}};
        const float kept[4]={7,8,9,10};std::memcpy(r.memory.flat()+object+0x70,kept,16);
        for(const auto &u:unset){std::memcpy(r.memory.flat()+source,u,16);
            owner.beginVisibility(stack,scene);owner.visibilityClip(&r,stack,camera);owner.visibilityView(&r,stack,camera);owner.visibilitySphere(&r,stack,object,source);
            const auto &s=owner.visibilitySphere(stack,object,source);
            check(s.outside && !s.intersects && !s.angle && !std::memcmp(s.projected.data(),kept,16));
            owner.finishVisibility(stack,scene);}
    }
    {   // Zero depth (a sphere in the camera plane): VU0's DIV by zero saturates x and y to
        // +-max (FLT_MAX natively) or keeps a zero; depth, radius and classification stay.
        float translation[4];std::memcpy(translation,&clip[3],16);check(translation[2]==0);
        const auto held=vp2s::sphereVisibility(clip,planes,_mm_setr_ps(0,0,0,10000));
        for(unsigned i=0;i<2;++i)check(translation[i]==0?held.projected[i]==0:std::abs(held.projected[i])==std::numeric_limits<float>::max());
        check(held.projected[2]==0 && held.projected[3]==10000 && held.nearPoint[2]==-10000 && held.farPoint[2]==10000);
    }
    {   // Denormal lanes (battle 0x1a's class 16e3c0 keeps integers 0x20, 0, 2, 0x407 at +7f0) read as signed zeros, as VU0 does.
        const uint32_t bits[4]={0x20,0,2,0x407};__m128 raw;std::memcpy(&raw,bits,16);
        const auto flushed=vp2s::sphereVisibility(clip,planes,raw),zero=vp2s::sphereVisibility(clip,planes,_mm_setzero_ps());
        check(!std::memcmp(flushed.projected.data(),zero.projected.data(),16) && flushed.outside==zero.outside && flushed.intersects==zero.intersects);
        bool nan=false;try{vp2s::sphereVisibility(clip,planes,_mm_setr_ps(std::numeric_limits<float>::quiet_NaN(),0,4,1));}catch(const std::exception &){nan=true;}check(nan);
    }
    {   // A negative radius is evaluated literally (near = z - r, far = z + r), as VU0 does.
        const auto negative=vp2s::sphereVisibility(clip,planes,_mm_setr_ps(0,0,4,-1)),positive=vp2s::sphereVisibility(clip,planes,_mm_setr_ps(0,0,4,1));
        check(negative.nearPoint[2]==positive.farPoint[2] && negative.farPoint[2]==positive.nearPoint[2] && negative.projected[3]==-1);
    }
    {bool bad=false;try{vp2s::sphereAngleVisibility(planes,_mm_setr_ps(0,0,4,-1));}catch(const std::runtime_error &){bad=true;}check(bad);
        auto invalid=planes;invalid.normals[6]=_mm_setr_ps(std::numeric_limits<float>::quiet_NaN(),0,0,0);bad=false;
        try{vp2s::sphereAngleVisibility(invalid,_mm_setr_ps(0,0,4,1));}catch(const std::runtime_error &){bad=true;}check(bad);
    }
    {   // Frame switches (native_scene.cpp): 153880's offscreen target and 1537e0's return to the main frame.
        auto &r=native.runtime();auto *ram=r.memory.flat();
        const auto q=[&](uint32_t at,uint64_t v){std::memcpy(ram+at,&v,8);};const auto w=[&](uint32_t at,uint32_t v){std::memcpy(ram+at,&v,4);};
        constexpr uint32_t scene=0x5a1210,object=0x5a69f0,source=0x69f080,main=0x5a99f0;
        w(0x35ddf8,scene);w(0x35de60,source);w(source+0x1e0,0x800c6);const int16_t size[2]={512,512};std::memcpy(ram+source+0x3c6c,size,4);
        // Target 1: 256 x 256 CT16 at FBP 1d7 (Z16 at 198), cleared to 0 by four 64-pixel columns, inset 1..254.
        w(object,0x153880);w(object+0x10,scene);ram[object+0x68]=1;
        const uint32_t ref=scene+0xe320,clear=scene+0xc320;
        q(object+0xe0,uint64_t(ref)<<32|0x30000006u);q(object+0xf0,uint64_t(clear)<<32|0x10u);
        const uint64_t head[4]={0x0000000011000000ull,0x5100000500000000ull,0x1000000000008004ull,0xe};for(unsigned i=0;i<4;++i)q(ref+8*i,head[i]);
        const uint64_t regs[8]={0x020401d7,0x4c,0x32000198,0x4e,uint64_t(1920*16)|uint64_t(1920*16)<<32,0x18,0xff0000ull|0xffull<<48,0x40};
        for(unsigned i=0;i<8;++i)q(ref+0x20+8*i,regs[i]);
        q(clear,0);q(clear+8,0x5100000f11000000ull);q(clear+16,0x100000000000800eull);q(clear+24,0xe);
        const auto pair=[&](unsigned i,uint64_t data,uint64_t reg){q(clear+32+16*i,data);q(clear+40+16*i,reg);};
        pair(0,0x30000,0x47);pair(1,0,0x4a);pair(2,6,0);pair(3,0x11223344,1);
        for(unsigned c=0;c<4;++c){pair(4+2*c,uint64_t((1920+64*c)*16)|uint64_t(1920*16)<<16|7ull<<32,5);pair(5+2*c,uint64_t((1984+64*c)*16)|uint64_t(2176*16)<<16|7ull<<32,5);}
        pair(12,0x50000,0x47);pair(13,0x1ull|0xfeull<<16|1ull<<32|0xfeull<<48,0x40);
        const auto t=vp2s::nativeOffscreenTarget(&r,object);
        check(t.width==256 && t.height==256 && t.block()==0x3ae0 && t.bufferWidth()==4 && t.format()==2 && t.clearColour==0x11223344 && t.clearDepth==7 &&
              t.clip==std::array<int32_t,4>{1,1,0xfe,0xfe});
        const auto rejects=[&](uint32_t at,uint64_t bad){uint64_t good;std::memcpy(&good,ram+at,8);q(at,bad);bool thrown=false;
            try{vp2s::nativeOffscreenTarget(&r,object);}catch(const std::runtime_error &){thrown=true;}check(thrown);q(at,good);};
        rejects(ref+0x40,uint64_t(1792*16)|uint64_t(1792*16)<<32);              // XYOFFSET not centred on the target
        rejects(clear+32+16*6,uint64_t(1990*16)|uint64_t(1920*16)<<16|7ull<<32); // a gap between the clear's columns
        rejects(clear+32+16*5,uint64_t(1984*16)|uint64_t(2176*16)<<16|8ull<<32); // another Z in the clear
        rejects(ref+0x20,0x020401d7ull|1ull<<32);                                 // a FRAME mask
        rejects(object+0xf0,uint64_t(clear+0x100)<<32|0x10u);                    // another target's clear
        // 1537e0: the main frame (source +1e0, 512 x 512, XYOFFSET 1792), then TEXFLUSH.
        w(main,0x1537e0);const uint32_t back=0x5b0130;q(main+0xe0,uint64_t(back)<<32|0x30000006u);for(unsigned i=0;i<4;++i)q(back+8*i,head[i]);
        const uint64_t mainRegs[8]={0x800c6,0x4c,0x01000000,0x4e,uint64_t(1792*16)|uint64_t(1792*16)<<32,0x18,0x1ff0000ull|0x1ffull<<48,0x40};
        for(unsigned i=0;i<8;++i)q(back+0x20+8*i,mainRegs[i]);
        const uint64_t tail[9]={0x10000003,0,0,0x5100000200000000ull,0x1000000000008001ull,0xe,0,0x3f,0x70000000};for(unsigned i=0;i<9;++i)q(main+0xf0+8*i,tail[i]);
        check(vp2s::nativeFrameSwitchSelectsMain(&r,main,source));
        q(back+0x20,0x800c7);check(!vp2s::nativeFrameSwitchSelectsMain(&r,main,source));q(back+0x20,0x800c6);   // another frame
        q(main+0x118,0x3e);check(!vp2s::nativeFrameSwitchSelectsMain(&r,main,source));q(main+0x118,0x3f);      // not TEXFLUSH
        // Scene state: the target's block keeps its last draw; a second selection without the return fails.
        vp2s::NativeScene state;auto image=t;image.image=9;state.beginOffscreen(image);
        // A slot left as it was for the dropped picture of this target, and set again; another target taking the image.
        check(t.number && state.targetPicture(t.number) && state.targetPicture(t.number)->image==9 && !state.targetPicture(uint8_t(t.number+1)));
        state.setSlotPicture(65,t.number);check(state.lostPicture(65)==t.number && !state.lostPicture(64));
        state.setSlotPicture(65,0);check(!state.lostPicture(65));state.setSlotPicture(0x7fff,1);check(!state.lostPicture(0x7fff));
        {vp2s::NativeScene other;other.beginOffscreen(image);other.endOffscreen();auto next=image;next.number=uint8_t(image.number+1);
            other.beginOffscreen(next);check(!other.targetPicture(image.number) && other.targetPicture(next.number));}
        check(state.offscreenTarget() && state.targetTexture(0x3ae0) && state.targetTexture(0x3ae0)->image==9 && !state.targetTexture(0x3560));
        bool twice=false;try{state.beginOffscreen(image);}catch(const std::runtime_error &){twice=true;}check(twice);
        state.endOffscreen();check(!state.offscreenTarget() && state.targetTexture(0x3ae0));
    }
    std::printf("704 graphics cases,%u sphere geometry,%u angle geometry,256 complete CPU/RAM consumers (%u angle branches): immutable typed classification, no VU state\n",sphereCases,angleCases,angled);return 0;
}catch(const std::exception &e){std::fprintf(stderr,"%s\n",e.what());return 1;}}
