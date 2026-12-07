// Widescreen UI anchors (native_ui_anchor.cpp): backdrops across the frame stretch, side clusters move to their side.
#include "native_ui_anchor.h"
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>
namespace {
void check(bool ok,const std::string &what){if(!ok)throw std::runtime_error(what);}
vp2s::UiBox box(float x0,float y0,float x1,float y1){vp2s::UiBox b;const float o=2048.f-288.f;b.add(o+x0,y0);b.add(o+x1,y1);return b;}
bool near(float a,float b){return std::fabs(a-b)<1e-3f;}
}
int main(){
    try{
        constexpr float game=576,shown=768,scale=shown/game;
        // A flash as 18 columns 32 wide (battle Direct Assault, 0..576 x 0..416), then a HUD piece at the right edge.
        {vp2s::UiAnchors a;std::vector<vp2s::UiBox> b;for(int k=0;k<18;++k)b.push_back(box(32.f*k,0,32.f*(k+1),416));
            const auto s=a.shifts(b,game,shown);
            for(int k=0;k<18;++k)check(near(s[k].scale,scale) && s[k].dx==0,"column "+std::to_string(k)+" of a frame-wide flash is stretched");
            const auto hud=a.shifts({box(534,138,556,286)},game,shown);
            check(near(hud[0].dx,(shown-game)/2) && hud[0].scale==1,"a right-edge HUD piece drawn after the flash keeps its side");}
        // Columns with a gap, or not reaching the far edge, stay as they are (one centred cluster).
        {vp2s::UiAnchors a;std::vector<vp2s::UiBox> b;for(int k=0;k<18;++k)if(k!=9)b.push_back(box(32.f*k,0,32.f*(k+1),416));
            for(const auto &p:a.shifts(b,game,shown))check(p.scale==1,"columns with a gap are not a backdrop");}
        {vp2s::UiAnchors a;std::vector<vp2s::UiBox> b;for(int k=0;k<12;++k)b.push_back(box(32.f*k,0,32.f*(k+1),416));
            for(const auto &p:a.shifts(b,game,shown))check(p.scale==1,"columns over part of the frame are not a backdrop");}
        // Pieces of different heights side by side (a menu row) are not columns.
        {vp2s::UiAnchors a;const auto s=a.shifts({box(0,100,300,120),box(300,100,576,130)},game,shown);
            check(s[0].scale==1 && s[1].scale==1,"pieces of different heights are not a backdrop");}
        // One piece from edge to edge: stretched, as before.
        {vp2s::UiAnchors a;const auto s=a.shifts({box(0,0,576,416)},game,shown);check(near(s[0].scale,scale),"a frame-wide piece is stretched");}
        // 4:3: nothing moves.
        {vp2s::UiAnchors a;std::vector<vp2s::UiBox> b;for(int k=0;k<18;++k)b.push_back(box(32.f*k,0,32.f*(k+1),416));
            for(const auto &p:a.shifts(b,game,game))check(p.scale==1 && p.dx==0,"4:3 leaves the columns");}
    }catch(const std::exception &e){std::fprintf(stderr,"ui anchor check failed: %s\n",e.what());return 1;}
    std::puts("ui anchor check passed");return 0;
}
