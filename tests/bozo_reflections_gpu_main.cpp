// Floor reflections (bozo/native_reflections.h) on a synthetic frame: a red box on a floor whose right half has another
// texture, an effect without depth and a HUD square. Hidden window, no input or game files.
#include "native_reflections.h"
#include "native_reflection_floors.h"
#include "bozo/render/gl.h"
#include "bozo/render/texture_replace.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <memory>
#include <vector>
using namespace bozo::render;
static int failures=0;
static void check(bool ok,const char *what){if(!ok){std::printf("FAIL %s\n",what);++failures;}}
constexpr int W=320,H=240;
int main(){
    check(std::is_sorted(std::begin(vp2s::kReflectiveFloors),std::end(vp2s::kReflectiveFloors),[](const auto &a,const auto &b){return a.texture<=b.texture;}),"the floor table is sorted");
    if(!SDL_Init(SDL_INIT_VIDEO))return 1;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    auto *window=SDL_CreateWindow("VP2S reflection tests",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);if(!window)return 1;
    const auto context=SDL_GL_CreateContext(window);
    if(!context || !gl::load([](const char *name){return reinterpret_cast<void *>(SDL_GL_GetProcAddress(name));}))return 1;
    auto &r=Renderer::instance();vp2s::drawEffectsInFrames(r);r.setEnabled(true);r.setPresentsAlone(true);r.setClearColour(0);
    const Screen screen{2048-W/2,2048-H/2,W,H};
    // The game's projection: x right, y up, z into the screen; focal length 300, GS Z = 6e8 / w - 13000.
    const float f=300,c=2048,a=6e8f,b=-13000,m[16]={f,0,0,0, 0,-f,0,0, c,c,b,1, 0,0,a,0};
    const auto view=vp2s::reflectionView(m,screen);
    check(view && std::fabs(view->fx-f)<.1f && std::fabs(view->fy-f)<.1f && std::fabs(view->a/a-1)<1e-3f && std::fabs(view->b-b)<200,"the camera out of a matrix");
    const float flat[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};check(!vp2s::reflectionView(flat,screen),"no camera out of a 2D matrix");
    const auto texture=[](uint32_t colour,uint64_t version){auto t=std::make_shared<Texture>();t->width=t->height=8;t->rgba.assign(64,colour);
        t->rgba[0]^=uint32_t(version);t->key=t->version=version;t->asset=true;return t;};
    const auto stone=texture(0x80404040,901),grass=texture(0x80404040,902),red=texture(0x800000ff,903),grey=texture(0x80202020,904);
    check(!vp2s::reflectiveFloor(textureIdentity(*stone)),"an unknown floor does not reflect");
    vp2s::addReflectiveFloor(textureIdentity(*stone));
    Material solid;solid.blend=Material::Blend::Opaque;
    const auto quad=[&](std::shared_ptr<const Texture> t,const Material &material,const float (&p)[4][3],const float *matrix,uint32_t colour=0x80808080){
        Vertex v[6];const int order[6]={0,1,2,0,2,3};
        for(int i=0;i<6;++i){v[i].x=p[order[i]][0];v[i].y=p[order[i]][1];v[i].z=p[order[i]][2];v[i].u=v[i].v=.5f;v[i].rgba=colour;}
        r.draw(material,matrix,v,6,std::move(t));};
    const auto picture=[&](bool on,int samples,bool effect,bool cellar=false,bool bare=false,uint32_t light=0x80808080){
        vp2s::setFloorReflections(on);r.setAntiAliasing(samples);r.beginFrame(screen);
        quad(grey,solid,{{-2000,-100,1500},{2000,-100,1500},{2000,1500,1500},{-2000,1500,1500}},m);
        if(cellar)quad(stone,solid,{{-2000,-250,150},{2000,-250,150},{2000,-250,1500},{-2000,-250,1500}},m);
        quad(stone,solid,{{-2000,-100,150},{0,-100,150},{0,-100,1500},{-2000,-100,1500}},m,light);
        quad(grass,solid,{{0,-100,150},{2000,-100,150},{2000,-100,1500},{0,-100,1500}},m);
        quad(grass,solid,{{-700,-99.5f,340},{-200,-99.5f,340},{-200,-99.5f,520},{-700,-99.5f,520}},m);   // a carpet
        quad(red,solid,{{-120,-100,500},{-40,-100,500},{-40,60,500},{-120,60,500}},m);
        quad(red,solid,{{40,-100,500},{120,-100,500},{120,60,500},{40,60,500}},m);
        Material late;late.textured=false;late.depthWrite=false;late.blend=Material::Blend::Opaque;
        if(effect)quad(nullptr,late,{{-300,0,900},{-200,0,900},{-200,100,900},{-300,100,900}},m,0x8000ff00);
        Material hud=late;hud.depthTest=false;
        const float x=screen.originX,y=screen.originY;
        if(!bare)quad(nullptr,hud,{{x+4,y+200,0},{x+60,y+200,0},{x+60,y+236,0},{x+4,y+236,0}},flat,0x80ff0000);
        r.endFrame();gl::api().BindFramebuffer(gl::kFramebuffer,0);gl::api().Viewport(0,0,W,H);r.present(0,0,W,H);
        std::vector<uint8_t> px(size_t(W)*H*4);gl::api().ReadPixels(0,0,W,H,gl::kRgba,gl::kUnsignedByte,px.data());return px;};
    // Nothing drawn after the scene: the reflections come after the last batch.
    check(picture(true,0,false,false,true)!=picture(false,0,false,false,true),"a floor reflects with nothing drawn after it");
    // A point of the scene, in the picture (bottom-up rows).
    const auto at=[&](float x,float y,float z){return (size_t(std::lround(H/2+f*y/z))*W+size_t(std::lround(W/2+f*x/z)))*4;};
    // The floor before the left box where its image at y=-60 is seen: the mirrored point (y=-140) on the floor's plane.
    const float k=100.f/140.f;const size_t mirror=at(-80*k,-100,500*k),other=at(80*k,-100,500*k),hud=(20*W+30)*4,sky=at(-250,50,900);
    for(int samples:{0,4}){
        const auto off=picture(false,samples,false),on=picture(true,samples,false),again=picture(false,samples,false),with=picture(true,samples,true);
        check(off==again,"off again: the picture without it");
        check(on[mirror]>off[mirror]+25,"the box is mirrored in the chosen floor");
        check(on[mirror]>on[mirror+1]+25,"in its own colour");
        check(std::equal(&on[other],&on[other]+3,&off[other]),"another floor at the same height stays as it is");
        const size_t carpet=at(-215,-99.5f,440),beside=at(-150,-100,440);
        check(std::equal(&on[carpet],&on[carpet]+3,&off[carpet]),"a carpet on it stays as it is");
        check(!std::equal(&on[beside],&on[beside]+3,&off[beside]),"the floor beside the carpet does not");
        check(std::equal(&on[hud],&on[hud]+3,&off[hud]) && on[hud+2]>200,"the HUD is drawn over it, unchanged");
        SDL_Delay(600);   // else the last picture's plane is preferred
        check(picture(true,samples,false,true)==on,"a larger storey hidden below changes nothing");
        check(with[sky+1]>200,"an effect is drawn over it");
        const auto dark=picture(true,samples,false,false,false,0x80000000);check(dark[mirror]+dark[mirror+1]+dark[mirror+2]==0,"a floor without any light stays black");
        size_t changed=0;for(size_t i=0;i<on.size();i+=4)if(i/4%W>W/2+3 && !std::equal(&on[i],&on[i]+3,&off[i]))++changed;
        check(!changed,"nothing changes beside the chosen floor");
        const float gk=100.f/150.f;const size_t green=at(-250*gk,-100,900*gk);
        check(std::abs(int(with[green+1])-int(on[green+1]))<=2,"an effect without depth is not mirrored as if it were on the wall");
    }
    // Ambient occlusion: the floor is darker right before the box than away from it, whatever the reflections do.
    for(int samples:{0,4}){
        const auto off=picture(false,samples,false),mirrors=picture(true,samples,false);vp2s::setAmbientOcclusion(true);
        const auto on=picture(false,samples,false),both=picture(true,samples,false);vp2s::setAmbientOcclusion(false);
        const auto sum=[&](const std::vector<uint8_t> &px,size_t i){return int(px[i])+px[i+1]+px[i+2];};
        const size_t foot=at(80,-100,488),open=at(80,-100,330),wall=at(-250,300,1500);
        check(sum(on,foot)<sum(off,foot)*.9f,"the floor at the foot of the box is darker");
        check(sum(on,open)>=sum(off,open)-3 && sum(on,wall)>=sum(off,wall)-3,"the open floor and the wall are not");
        check(std::equal(&on[hud],&on[hud]+3,&off[hud]),"nor the HUD");
        bool lighter=false;for(size_t i=0;i<on.size();++i)lighter=lighter || on[i]>off[i]+1;check(!lighter,"nothing is lighter");
        check(both[mirror]>both[mirror+1]+25,"the box is still mirrored with it");
        check(picture(false,samples,false)==off && picture(true,samples,false)==mirrors,"off again: the picture without it");
    }
    // A second reflective floor in the same plane, half as strong: each keeps its own strength.
    vp2s::addReflectiveFloor(textureIdentity(*grass),.5f);
    {const auto off=picture(false,0,false),on=picture(true,0,false);const int full=on[mirror]-off[mirror],half=on[other]-off[other];
     check(half>10 && half<full*.65f && half>full*.35f,"a floor of half the strength mirrors half as much");}
    // Water: blended over its bed, without depth. It mirrors the box standing in it, unless the game has drawn that image itself.
    const auto lake=texture(0x40403020,905),shore=texture(0x800000ff,906);vp2s::addReflectiveWater(textureIdentity(*lake));
    const auto pool=texture(0x40403020,907);vp2s::addReflectiveWater(textureIdentity(*pool),1,1,300);
    const auto shallow=texture(0x40403020,908),white=texture(0x80c0c0c0,909),black=texture(0x80080808,910);
    // height below 0: level water; else a grid with waves that high. The game's up is -y: so is this one's.
    const auto basin=[&](bool on,bool mirrored,float height=-1,bool pale=false){
        vp2s::setFloorReflections(on);r.setAntiAliasing(0);
        std::vector<uint8_t> px(size_t(W)*H*4);
        for(int turn=0;turn<12;++turn){   // the look for the game's own image takes a moment, then the reflection comes in
            r.beginFrame(screen);
            quad(grey,solid,{{-2000,-300,1500},{2000,-300,1500},{2000,1500,1500},{-2000,1500,1500}},m);
            quad(pale?white:grey,solid,{{-2000,-300,150},{2000,-300,150},{2000,-300,1500},{-2000,-300,1500}},m);   // the bed
            for(const float side:{1.f,-1.f}){   // the box, 10 x 10 points; its image
                if(side<0 && !mirrored)continue;
                std::vector<Vertex> mesh;
                for(int i=0;i<100;++i)for(const int c:{0,1,2,0,2,3}){
                    Vertex v;v.x=-120+8.f*float(i%10+(c==1 || c==2));v.y=-100+side*16.f*float(i/10+(c>1));v.z=500;v.u=v.v=.5f;v.rgba=0x80808080;mesh.push_back(v);}
                r.draw(solid,m,mesh.data(),mesh.size(),pale?black:shore);}
            Material wet;wet.blend=Material::Blend::Alpha;wet.alphaBlend=true;wet.depthWrite=false;
            if(height<0)quad(pale?shallow:lake,wet,{{-2000,-100,150},{2000,-100,150},{2000,-100,1500},{-2000,-100,1500}},m);
            else{
                float down[16];std::copy(m,m+16,down);for(int c=4;c<8;++c)down[c]=-m[c];
                std::vector<Vertex> mesh;for(int z=0;z<27;++z)for(int x=0;x<80;++x)for(const int c:{0,1,2,0,2,3}){
                    Vertex v;v.x=-2000+50.f*float(x+(c==1 || c==2));v.z=150+50.f*float(z+(c>1));v.y=100-height*std::sin(v.z*.02f);v.u=v.v=.5f;v.rgba=0x80808080;mesh.push_back(v);}
                r.draw(wet,down,mesh.data(),mesh.size(),pool);}
            Material hud;hud.textured=false;hud.depthWrite=hud.depthTest=false;hud.blend=Material::Blend::Opaque;
            quad(nullptr,hud,{{screen.originX+4,screen.originY+200,0},{screen.originX+60,screen.originY+200,0},{screen.originX+60,screen.originY+236,0},{screen.originX+4,screen.originY+236,0}},flat,0x80ff0000);
            r.endFrame();gl::api().BindFramebuffer(gl::kFramebuffer,0);gl::api().Viewport(0,0,W,H);r.present(0,0,W,H);SDL_Delay(50);}
        gl::api().ReadPixels(0,0,W,H,gl::kRgba,gl::kUnsignedByte,px.data());SDL_Delay(600);return px;};
    {const auto off=basin(false,false),on=basin(true,false);
     check(on[mirror]>off[mirror]+20 && on[mirror]>on[mirror+1]+20,"the box is mirrored in water");
     check(std::equal(&on[at(-80,0,500)],&on[at(-80,0,500)]+3,&off[at(-80,0,500)]),"the box itself stays as it is");
     check(std::equal(&on[hud],&on[hud]+3,&off[hud]),"the HUD over the water stays as it is");
     check(basin(false,true)==basin(true,true),"water with the game's own image is left alone");}
    // A black box in pale water: its image hides the bed where the water is a solid one, without a dark rim around it.
    {const auto off=basin(false,false,-1,true);vp2s::addReflectiveWater(textureIdentity(*shallow),1,.03f,0,1);const auto on=basin(true,false,-1,true);
     check(off[mirror]>60 && on[mirror]<off[mirror]-20,"a dark box is mirrored in a solid water");
     const size_t row=mirror/4/W;int darkest=255,wall=on[(row*W+W*3/4)*4];   // from the image's edge on, only the wall is mirrored
     for(int x=W/2-8;x<W*3/4;++x)darkest=std::min<int>(darkest,on[(row*W+x)*4]);
     check(darkest>wall-6,"no dark rim beside its image");
     check(std::equal(&on[hud],&on[hud]+3,&off[hud]),"and so does the HUD");}
    {const auto off=basin(false,false,0),on=basin(true,false,0),moved=basin(true,false,12);
     check(on[mirror]>off[mirror]+15 && on[mirror]>on[mirror+1]+15,"the box is mirrored in water with waves, at rest");
     check(std::equal(&on[at(-80,0,500)],&on[at(-80,0,500)]+3,&off[at(-80,0,500)]) && std::equal(&moved[hud],&moved[hud]+3,&off[hud]),"what stands over it stays as it is");
     const auto image=[&](const std::vector<uint8_t> &px,int row){int n=0;for(int x=0;x<W/2;++x)n+=px[(size_t(row)*W+x)*4]>px[(size_t(row)*W+x)*4+1]+12;return n;};
     int differ=0;for(int y=0;y<H/2;++y)differ+=image(on,y)!=image(moved,y);check(differ>5,"the waves bend the image");
     check(basin(false,true,0)==basin(true,true,0),"and such water with the game's own image is left alone");}
    {std::vector<vp2s::ReflectionPoint> points;const auto mesh=[&](uint32_t id,float x,float side,uint64_t t){
         for(int i=0;i<300;++i)points.push_back({t,id,x+float(i%20)*31,side*(40+float(i/20)*37),float(i%7)*50});};
     mesh(0,0,1,1);check(!vp2s::mirroredBelow(points,1e4f),"nothing below the water");
     mesh(1,5000,-1,1);check(!vp2s::mirroredBelow(points,1e4f),"a bed is not an image");
     mesh(2,0,-1,2);check(!vp2s::mirroredBelow(points,1e4f),"nor is another texture");
     mesh(3,3,-1,1);check(vp2s::mirroredBelow(points,1e4f),"an image a few units off is one");}
    check(gl::api().GetError()==0,"no GL error");
    std::printf("reflections: %d failures\n",failures);
    SDL_GL_DestroyContext(context);SDL_DestroyWindow(window);SDL_Quit();return failures?1:0;
}
