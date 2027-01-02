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
        // The battle's item box (GET ITEM) over the panel from 13 to 562 that stays: it reaches past the panel's left
        // side, so it keeps its own side (sliding in and at rest); a piece inside a wide body still follows the body.
        {vp2s::UiAnchors a;const auto panel=a.shifts({box(13,276,562,395)},game,shown);check(panel[0].dx==0,"the wide panel stays");
            for(float x:{-221.f,-95.f,0.f}){const auto item=a.shifts({box(x,274,x+238,306)},game,shown);
                check(near(item[0].dx,-(shown-game)/2),"the item box at "+std::to_string(int(x))+" keeps the left side");}
            const auto inside=a.shifts({box(30,300,120,320)},game,shown);check(inside[0].dx==0,"a piece inside the panel follows it");}
        // The Soul Crush's "Skip" (button, word) slides in on its plate, over the same panel drawn first or last: one piece.
        for(bool panelFirst:{true,false}){vp2s::UiAnchors a;const float right=(shown-game)/2;
            for(float x:{565.f,500.f,467.f,441.f}){a.nextFrame();
                if(panelFirst)a.shifts({box(13,276,562,395)},game,shown);
                const auto plate=a.shifts({box(x,325,x+135,359)},game,shown);
                if(!panelFirst)a.shifts({box(13,276,562,395)},game,shown);
                const auto words=a.shifts({box(x+50,333,x+69,353),box(x+77,331,x+119,355)},game,shown);
                check(near(plate[0].dx,right) && near(words[0].dx,right) && near(words[1].dx,right),
                    "Skip at "+std::to_string(int(x))+" keeps to its plate");}}
        // A town's name on the world map near the left side stays with its town; away from the place, a piece keeps its side.
        {vp2s::UiAnchors a;const float y=2048.f-224.f,left=-(shown-game)/2;const auto name=box(51,y+146,87,y+170),other=box(20,y+300,60,y+320);
            a.nextFrame();a.scenePoint((69.f-game/2)*640/game,158.f-224.f);
            for(int k=0;k<2;++k){const auto s=a.shifts({name,other},game,shown);check(s[0].dx==0,"a name at a place of the scene stays");
                check(near(s[1].dx,left),"a piece elsewhere keeps its side");a.nextFrame();}
            a.nextFrame();check(near(a.shifts({box(51,y+146,87,y+170)},game,shown)[0].dx,left),"without the place it is an edge piece");}
        // The marker over an enemy near the right side stays over it, and a HUD piece drawn over it keeps its own side.
        {vp2s::UiAnchors a;const auto marker=a.shifts({box(550,72,578,92)},game,shown,true);check(marker[0].dx==0 && marker[0].scale==1,"a marker on the scene stays");
            check(near(a.shifts({box(552,74,576,90)},game,shown)[0].dx,(shown-game)/2),"a HUD piece over the marker keeps its side");
            check(vp2s::uiSceneClass(0x16ef10) && !vp2s::uiSceneClass(0x172f60),"the marker's class is the scene's, the radar's is not");}
        // A caption typed in from x 37 (event text at the bottom): it keeps the left side once it is wide enough to count as
        // a dialog; a new cluster elsewhere, or one frame without it, takes its own place again.
        {vp2s::UiAnchors a;const float left=-(shown-game)/2;
            for(float x1=50;x1<=420;x1+=10){a.nextFrame();const auto s=a.shifts({box(37,371,x1,407)},game,shown);
                check(near(s[0].dx,left),"the typed caption at "+std::to_string(int(x1))+" keeps the left side");}
            a.nextFrame();check(a.shifts({box(37,200,420,236)},game,shown)[0].dx==0,"a wide line at another height takes its own place");
            a.nextFrame();a.nextFrame();check(a.shifts({box(37,371,420,407)},game,shown)[0].dx==0,"after a frame without it the wide line takes its own place");}
        // The battle's command menu stays over its character's plate, with the words a layer draws on it.
        {vp2s::UiAnchors a;const auto menu=box(444,263,570,329),words=box(470,266,552,325);const float right=(shown-game)/2;
            for(int k=0;k<2;++k){a.battleMenu({menu});check(a.shifts({menu},game,shown)[0].dx==0,"the command menu stays");
                check(a.shifts({words},game,shown)[0].dx==0,"its words stay with it");a.nextFrame();}
            a.nextFrame();check(near(a.shifts({words},game,shown)[0].dx,right),"without the menu a piece there (the target's caption) goes to its side");
            check(vp2s::uiSceneTextClass(0x1748d0) && !vp2s::uiSceneTextClass(0),"the floating words' class");
            check(vp2s::uiBattleMenuClass(0x171cf0) && vp2s::uiBattleResultClass(0x170fb0) && !vp2s::uiBattleResultClass(0x171cf0),"the menu's and the result page's classes");}
        // The Pause page's four buttons stay beside what they do; a line of its own at the left still goes to its side.
        {vp2s::UiAnchors a;const std::vector<vp2s::UiBox> b{box(27,194,135,220),box(144,197,248,218),box(35,400,121,420)};const auto s=a.shifts(b,game,shown,false,b);
            check(s[0].dx==0 && s[1].dx==0,"the buttons stay with their text");check(near(s[2].dx,-(shown-game)/2),"the place's name keeps the left side");}
        // Under the overall map: the chest with its "73%" and the map with its "84%", 512 wide, go to the left side together.
        {constexpr float wide=512,wideShown=912;const auto at=[](float x0,float y0,float x1,float y1){vp2s::UiBox b;b.add(2048.f-256.f+x0,y0);b.add(2048.f-256.f+x1,y1);return b;};
            vp2s::UiAnchors a;std::vector<vp2s::UiBox> b{at(26,428,64,466),at(66,436,110,458),{},at(121,428,159,466),at(172,428,210,466)};vp2s::uiJoin(b);
            check(b[2].empty(),"an empty piece stays empty");
            const auto s=a.shifts(b,wide,wideShown,false,b);for(int k:{0,1,3,4})check(near(s[k].dx,-200),"the map's figures keep together at the left side");
            check(vp2s::uiOneLineLayer(0x16d5e0) && !vp2s::uiOneLineLayer(0x171cf0),"the figures' layer class");
            // The map's panel grows from the left side to the whole picture, its left edge in place; the place's name over it, as it
            // opens and as it closes, keeps the left side.
            const auto name=at(0,-30,234,68);float before=0;
            for(const auto &p:{at(22,-10,182,110),at(13,-19,299,242),at(6,-26,397,352),at(3,-29,439,399),at(0,-32,475,440),at(-4,-36,520,480),at(3,-29,439,399),at(9,-23,351,300),at(22,-10,182,110)}){
                a.nextFrame();const auto place=a.mapPanel(p,wide,wideShown);
                if(p.x0>2048.f-256.f)check(std::fabs(place.x(p.x0)-(p.x0-200))<0.01f,"the map's panel keeps its left edge");
                check(place.scale>=1 && place.scale<=wideShown/wide+1e-4f,"the map's panel grows up to the picture's width");
                if(p.x1-p.x0>430){check(near(a.shifts({name},wide,wideShown)[0].dx,-200),"the place's name keeps the left side");}
                if(p.x1-p.x0>before && before>0)check(place.scale>1,"a growing panel widens");before=p.x1-p.x0;}
            check(near(a.mapPanel(at(22,-10,182,110),wide,wideShown).dx,-200) && a.mapPanel(at(0,-32,475,440),wide,wide).scale==1,"the minimap moves only; 4:3 stays");}
        // So does a text that ends near the right side with the button before it; one alone there goes to its side.
        {vp2s::UiAnchors a;const std::vector<vp2s::UiBox> b{box(345,197,377,215),box(387,197,520,218),box(440,400,540,420)};const auto s=a.shifts(b,game,shown,false,b);
            check(s[0].dx==0 && s[1].dx==0,"the text stays with its button");check(near(s[2].dx,(shown-game)/2),"a text alone keeps the right side");}
        // The camp menu's pointer goes with the window at its tip, not with the one its body lies over, whichever is drawn first.
        {constexpr float wide=640,wideShown=wide*scale,left=-(wideShown-wide)/2;const auto at=[](float x0,float y0,float x1,float y1){vp2s::UiBox b;b.add(2048.f-320.f+x0,y0);b.add(2048.f-320.f+x1,y1);return b;};
            const auto ring=at(-8,41,200,332),items=at(152,37,478,352),skills=at(12,131,348,353),choices=at(289,131,630,352);
            {vp2s::UiAnchors a;a.shifts({ring},wide,wideShown);a.shifts({items},wide,wideShown);
                check(a.pointerPlace(at(138,80,178,118),wide,wideShown).dx==0,"the pointer stays with the Items list in the middle");
                check(near(a.pointerPlace(at(-6,150,34,188),wide,wideShown).dx,left),"the pointer moves with the ring's entries");}
            {vp2s::UiAnchors a;a.shifts({skills},wide,wideShown);a.shifts({choices},wide,wideShown);
                check(near(a.pointerPlace(at(281,178,321,216),wide,wideShown).dx,-left),"the pointer moves with the skill window at the right");
                check(near(a.pointerPlace(at(-4,178,36,216),wide,wideShown).dx,left),"the pointer moves with the skill list at the left");
                a.nextFrame();check(near(a.pointerPlace(at(281,178,321,216),wide,wideShown).dx,-left),"drawn before the windows, it takes the place they had");
                check(a.pointerPlace(at(281,178,321,216),wide,wide).dx==0,"in 4:3 the pointer stays");}
            check(vp2s::uiPointerPicture({0.5f/256,176.5f/256,39.5f/256,215.5f/256}) && !vp2s::uiPointerPicture({153.5f/256,69.5f/256,205.5f/256,101.5f/256}),"only the feather is the pointer");}
        // The equipment page's top panel (12..628 of 640): stretched, and what it holds keeps together ("38/" near the left
        // side, "153" further in, the portrait, the numbers). A line alone in such a panel still keeps its side, and so
        // does a title in a bar that reaches both edges.
        {constexpr float wide=640,wideShown=wide*scale;const auto at=[](float x0,float y0,float x1,float y1){vp2s::UiBox b;b.add(2048.f-320.f+x0,y0);b.add(2048.f-320.f+x1,y1);return b;};
            vp2s::UiAnchors a;const auto s=a.shifts({at(12,40,628,125),at(38,53,157,120),at(178,96,214,120),at(236,47,316,121),at(558,53,584,119),at(12,131,388,444)},wide,wideShown);
            check(near(s[0].scale,scale),"the panel is stretched");
            for(int k=1;k<5;++k)check(near(s[k].dx,-(wideShown-wide)/2) && s[k].scale==1,"piece "+std::to_string(k)+" of the panel moves with the others to its left side");
            check(near(s[5].dx,-(wideShown-wide)/2),"the list below keeps the left side");
            vp2s::UiAnchors b;check(near(b.shifts({at(12,40,628,125),at(38,53,157,120)},wide,wideShown)[1].dx,-(wideShown-wide)/2),"a line alone in a panel keeps its side");
            vp2s::UiAnchors c;const auto t=c.shifts({at(0,10,640,40),at(14,13,102,37),at(372,16,628,37)},wide,wideShown);
            check(near(t[1].dx,-(wideShown-wide)/2) && near(t[2].dx,(wideShown-wide)/2),"a title bar's two ends keep their sides");}
        // A shop's list (10..502 of 512): the pointer beside the panel comes first among its pieces, and rows scroll out
        // above and below. It stays in the middle in every frame, and so do the category icons on the bar above it.
        {constexpr float wide=512,wideShown=wide*scale,left=-(wideShown-wide)/2;const auto at=[](float x0,float y0,float x1,float y1){vp2s::UiBox b;b.add(2048.f-256.f+x0,y0);b.add(2048.f-256.f+x1,y1);return b;};
            const auto clip=at(25,198,481,359);
            for(const float scrolled:{0.f,7.f,14.f,21.f}){vp2s::UiAnchors a;
                std::vector<vp2s::UiBox> b={at(0,177,32,220),at(10,183,502,369)};
                auto shown=b;for(int k=-1;k<8;++k){b.push_back(at(35,198-scrolled+27*k,481,225-scrolled+27*k));shown.push_back(vp2s::uiShownBox(b.back(),clip));}
                const auto list=a.shifts(b,wide,wideShown,false,shown,{clip});
                for(size_t k=0;k<b.size();++k)if(k!=1 && !shown[k].empty())check(list[k].dx==0,"a shop's list scrolled by "+std::to_string(int(scrolled))+" stays in the middle");
                check(near(a.shifts({at(6,362,506,445),at(27,379,290,430)},wide,wideShown)[1].dx,left),"the texts below the list keep theirs");}
            {vp2s::UiAnchors a;const auto below=at(3.2f,361.6f,508.8f,444.8f);   // short or long, in one piece or several: the left side
                check(near(a.shifts({below,at(37,374,474,431)},wide,wideShown)[1].dx,left),"a long description below the list keeps the left side");
                a.nextFrame();const auto t=a.shifts({below,at(24,379,182,430),at(194,402,318,430),at(346,374,454,402)},wide,wideShown);
                for(int k=1;k<4;++k)check(near(t[k].dx,left),"an item's numbers below the list keep together");}
            for(const float top:{151.f,125.f,100.f}){vp2s::UiAnchors a;const auto icons=a.shifts({at(-96,141,597,192),at(20,top,108,181),at(61,152,451,182)},wide,wideShown);
                check(icons[1].dx==0 && icons[2].dx==0,"the category icons stay in the middle, wherever the pointer is");}
            check(vp2s::uiShownBox(at(35,370,481,397),clip).empty(),"a row out of its scissor has no place");
            check(vp2s::uiPictureOnPlate(at(170,6,242,140),at(-4,6,512,146),wide),"a portrait on its plate keeps its shape");
            check(!vp2s::uiPictureOnPlate(at(-4,6,512,146),at(-4,6,512,146),wide),"the plate itself does not");}
        // A sealstone's effects: the titles' bars, mostly outside the frame, go to the sides with the lines under them, from the
        // first frame they come in.
        {constexpr float wide=512,wideShown=wide*scale,gain=(wideShown-wide)/2;const auto at=[](float x0,float y0,float x1,float y1){vp2s::UiBox b;b.add(2048.f-256.f+x0,y0);b.add(2048.f-256.f+x1,y1);return b;};
            const auto place=[&](vp2s::UiAnchors &a,vp2s::UiBox b){b=vp2s::uiInFrame(b,wide);return a.shifts({b},wide,wideShown,false,{b})[0].dx;};
            vp2s::UiAnchors a;for(const float in:{-116.f,-60.f,-7.f,0.f}){a.nextFrame();
                check(near(place(a,at(-275+in,128,141+in,178)),-gain) && near(place(a,at(-102+in,179,149+in,209)),-gain),"the party's effects keep the left side");
                check(near(place(a,at(345-in,60,686-in,109)),gain) && near(place(a,at(337-in,111,586-in,140)),gain),"the area's effects keep the right side");}
            check(near(place(a,at(-400,128,-8,178)),-gain),"a bar still outside goes with its side");
            check(vp2s::uiSideBarLayer(0x168010) && !vp2s::uiSideBarLayer(0x171cf0),"the effects' layer");}
        // The Free Soul page (640 wide): the card, the list under its left, the equipment under its right side: one block.
        {constexpr float wide=640,wideShown=wide*scale;const auto at=[](float x0,float y0,float x1,float y1){vp2s::UiBox b;b.add(2048.f-320.f+x0,y0);b.add(2048.f-320.f+x1,y1);return b;};
            vp2s::UiAnchors a;const auto card=a.shifts({at(152,37,632,194)},wide,wideShown),list=a.shifts({at(152,188,336,442)},wide,wideShown),worn=a.shifts({at(328,188,632,442)},wide,wideShown);
            check(card[0].dx==0 && list[0].dx==0 && worn[0].dx==0,"the equipment stays under the character's card");
            check(near(a.shifts({at(500,210,628,240)},wide,wideShown)[0].dx,0),"a line on it stays with it");
            vp2s::UiAnchors b;check(near(b.shifts({at(328,188,632,442)},wide,wideShown)[0].dx,(wideShown-wide)/2),"the same window alone keeps the right side");}
        // 4:3: nothing moves.
        {vp2s::UiAnchors a;std::vector<vp2s::UiBox> b;for(int k=0;k<18;++k)b.push_back(box(32.f*k,0,32.f*(k+1),416));
            for(const auto &p:a.shifts(b,game,game))check(p.scale==1 && p.dx==0,"4:3 leaves the columns");}
    }catch(const std::exception &e){std::fprintf(stderr,"ui anchor check failed: %s\n",e.what());return 1;}
    std::puts("ui anchor check passed");return 0;
}
