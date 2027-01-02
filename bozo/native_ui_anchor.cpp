#include "native_ui_anchor.h"
#include "native_env.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <cstdio>
#include <cstdlib>
namespace vp2s {
namespace {
constexpr float kTouch=4.f,kPoint=8.f,kLine=16.f;
bool overlap(const UiBox &a,const UiBox &b){return a.x0<=b.x1+kTouch && b.x0<=a.x1+kTouch && a.y0<=b.y1+kTouch && b.y0<=a.y1+kTouch;}
bool inside(const UiBox &a,const UiBox &b){return a.x0>=b.x0-kTouch && a.x1<=b.x1+kTouch && a.y0>=b.y0-kTouch && a.y1<=b.y1+kTouch;}
float area(const UiBox &a,const UiBox &b){
    return std::max(0.f,std::min(a.x1,b.x1)-std::max(a.x0,b.x0)+1)*std::max(0.f,std::min(a.y1,b.y1)-std::max(a.y0,b.y0)+1);}
}
void UiBox::add(float x,float y){
    if(empty()){x0=x1=x;y0=y1=y;return;}
    x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);
}
UiAnchors &uiAnchors(){static UiAnchors anchors;return anchors;}
std::vector<UiPlace> UiAnchors::shifts(const std::vector<UiBox> &input,float gameWidth,float displayWidth,bool scene,const std::vector<UiBox> &shown,const std::vector<UiBox> &scissors){
    if(scene)return std::vector<UiPlace>(input.size());
    std::vector<UiPlace> out(input.size());auto boxes=input;
    const float origin=2048.f-gameWidth/2;
    const float gain=(displayWidth-gameWidth)/2;if(gain<=0.5f){current.clear();return out;}
    // Backdrops: from edge to edge (2 % slack), stretched; out of the clusters.
    // One a little inside both sides and at most half the frame's 448 rows high is a panel (the equipment page's, 12..628 of 640; a shop's texts', 3.2..508.8 of 512).
    std::vector<UiBox> panels,bars;
    for(size_t i=0;i<boxes.size();++i)if(!boxes[i].empty() && boxes[i].x0-origin<=gameWidth*0.02f && boxes[i].x1-origin>=gameWidth*0.98f){
        if(boxes[i].x0-origin>=2 && boxes[i].x1-origin<=gameWidth-2 && boxes[i].y1-boxes[i].y0<=224)panels.push_back(boxes[i]);
        else if(boxes[i].y1-boxes[i].y0<=56)bars.push_back(boxes[i]);
        out[i].scale=displayWidth/gameWidth;boxes[i]={};}
    if(!panels.empty())for(size_t i=0;i<shown.size() && i<boxes.size();++i)if(!boxes[i].empty())boxes[i]=shown[i];
    // What stays in the middle, whatever the pointer or a scrolled row adds to its cluster: a shop's list,
    // in a panel around the list's scissor, and its category icons, one wide row that starts at the left of a low bar.
    std::vector<UiBox> middle;
    for(const auto &p:panels)if(std::any_of(scissors.begin(),scissors.end(),[&](const UiBox &s){return area(s,p)*2>=area(p,p) && s.y0>=p.y0-kTouch && s.y1<=p.y1+kTouch;}))middle.push_back(p);
    for(const auto &b:bars)if(std::any_of(boxes.begin(),boxes.end(),[&](const UiBox &i){const float y=(i.y0+i.y1)/2;
        return !i.empty() && y>=b.y0 && y<=b.y1 && i.x1-i.x0>gameWidth*0.6f && i.x0-origin<gameWidth*0.15f;}))middle.push_back(b);
    // A backdrop drawn as columns (a battle flash: 18 additive strips 32 pixels wide, 0..576): boxes of one height
    // that tile from edge to edge without a gap are stretched each. Left in the clusters, the flash stayed a 4:3 box
    // and every HUD piece over it lost its side.
    {std::vector<size_t> order;for(size_t i=0;i<boxes.size();++i)if(!boxes[i].empty() && boxes[i].x1-boxes[i].x0<gameWidth*0.98f)order.push_back(i);
     std::sort(order.begin(),order.end(),[&](size_t a,size_t b){const auto &p=boxes[a],&q=boxes[b];
         return p.y0!=q.y0?p.y0<q.y0:p.y1!=q.y1?p.y1<q.y1:p.x0<q.x0;});
     for(size_t s=0;s<order.size();){size_t e=s+1;float reach=boxes[order[s]].x1;
         while(e<order.size() && boxes[order[e]].y0==boxes[order[s]].y0 && boxes[order[e]].y1==boxes[order[s]].y1 && boxes[order[e]].x0<=reach+1){
             reach=std::max(reach,boxes[order[e]].x1);++e;}
         if(e-s>1 && boxes[order[s]].x0-origin<=gameWidth*0.02f && reach-origin>=gameWidth*0.98f)
             for(size_t k=s;k<e;++k){out[order[k]].scale=displayWidth/gameWidth;boxes[order[k]]={};}
         s=e;}}
    // Clusters: pieces whose boxes overlap (or nearly touch) belong together.
    std::vector<size_t> parent(boxes.size());std::iota(parent.begin(),parent.end(),0);
    const auto root=[&](size_t i){while(parent[i]!=i)i=parent[i]=parent[parent[i]];return i;};
    for(size_t i=0;i<boxes.size();++i)if(!boxes[i].empty())for(size_t j=0;j<i;++j)if(!boxes[j].empty() && overlap(boxes[i],boxes[j]))parent[root(i)]=root(j);
    // What lies in one such panel is one cluster too: placed piece by piece, the HP's "38/" went to the left side and its
    // "153", a little further in, stayed. It keeps to the panel's left side however wide it is, as the list below it does.
    std::vector<char> inPanel(boxes.size());
    for(const auto &panel:panels){size_t first=boxes.size();
        for(size_t i=0;i<boxes.size();++i){const auto &b=boxes[i];
            if(b.empty() || b.x0<panel.x0-kTouch || b.x1>panel.x1+kTouch || b.y0<panel.y0-kTouch || b.y1>panel.y1+kTouch)continue;
            inPanel[i]=1;if(first==boxes.size())first=i;else parent[root(i)]=root(first);}}
    // A cluster counts as the panel's when any piece of it is: the first piece alone decided before, and that was now a
    // row, now the pointer beside the panel, so a shop's list jumped from side to side as it scrolled.
    for(size_t i=0;i<boxes.size();++i)if(inPanel[i])inPanel[root(i)]=1;
    std::vector<UiBox> cluster(boxes.size());
    for(size_t i=0;i<boxes.size();++i)if(!boxes[i].empty()){auto &c=cluster[root(i)];c.add(boxes[i].x0,boxes[i].y0);c.add(boxes[i].x1,boxes[i].y1);}
    for(size_t r=0;r<boxes.size();++r){if(root(r)!=r || cluster[r].empty())continue;const auto &c=cluster[r];
        // A cluster already placed this frame that it overlaps most decides; else its own place:
        // in frame pixels, starting in the left 12 % (centre left of 40 %) or ending in the right 12 % (centre right of 60 %).
        // Wholly inside several, the smallest decides, not the first drawn: the Soul Crush's "Skip" slides in on a plate of
        // its own across the HUD's wide panel; drawn after that panel, its button and word jumped off the plate.
        float shift=0,best=0,tight=0;bool placed=false;
        // A name at a place of the scene stays with it.
        for(const auto *list:{&points,&pointsBefore})for(const auto &[px,py]:*list){
            const float x=2048.f+px*gameWidth/640,y=2048.f+py;
            if(x>=c.x0-kPoint && x<=c.x1+kPoint && y>=c.y0-kPoint && y<=c.y1+kPoint)placed=true;}
        const bool atPoint=placed;
        // Over it means its centre inside that cluster: a box that only touches one at an edge (the Data page's file list
        // beside the left panel) is not drawn on it and keeps its own place.
        // It must also lie across inside it: the battle's item box (GET ITEM, sliding in from the left edge to x 0)
        // is drawn over a panel from 13 to 562 that stays; taking the panel's place, it slid and rested at the 4:3 edge.
        const float cx=(c.x0+c.x1)/2,cy=(c.y0+c.y1)/2;
        const bool stays=!atPoint && std::any_of(middle.begin(),middle.end(),[&](const UiBox &m){return cy>=m.y0 && cy<=m.y1;});
        const bool menu=std::any_of(menus.begin(),menus.end(),[&](const UiBox &m){return inside(c,m);}) ||
                        std::any_of(menusBefore.begin(),menusBefore.end(),[&](const UiBox &m){return inside(c,m);});
        if(stays || menu)placed=true;
        else if(!atPoint)for(const auto &[box,s]:current)if(overlap(c,box) && cx>=box.x0-kTouch && cx<=box.x1+kTouch && cy>=box.y0-kTouch && cy<=box.y1+kTouch &&
                                            c.x0>=box.x0-kTouch && c.x1<=box.x1+kTouch){
            const float a=area(c,box),whole=area(box,box);if(!placed || a>best || (a==best && whole<tight)){best=a;tight=whole;shift=s;placed=true;}}
        // Else the cluster it continues from the frame before (a typed line: one side and its height kept) keeps its place.
        if(!placed)for(const auto &[box,s]:previous)if(overlap(c,box) && std::fabs(c.y0-box.y0)<=1 && std::fabs(c.y1-box.y1)<=1 &&
                                                       (std::fabs(c.x0-box.x0)<=1 || std::fabs(c.x1-box.x1)<=1)){shift=s;placed=true;break;}
        if(!placed){const float x0=c.x0-origin,x1=c.x1-origin,mid=(x0+x1)/2;
            if(inPanel[r] && x0<gameWidth*0.12f)shift=-gain;
            else if(x1-x0>gameWidth*0.6f){}   // a cluster across most of the frame (a dialog, a menu's body) stays
            else if(x0<gameWidth*0.12f && mid<gameWidth*0.4f)shift=-gain;else if(x1>gameWidth*0.88f && mid>gameWidth*0.6f)shift=gain;
            // The two parts of a line keep together when the other one stays in the middle (the battle's Pause: four buttons,
            // then what they do; L1, then "Adjust camera", which ends near the right side).
            if(shift!=0 && !shown.empty())for(size_t q=0;q<boxes.size();++q)if(q!=r && root(q)==q && !cluster[q].empty()){const auto &t=cluster[q];
                const float gap=shift<0?t.x0-c.x1:c.x0-t.x1;const bool rests=shift<0?t.x0-origin>=gameWidth*0.12f:t.x1-origin<=gameWidth*0.88f;
                if(gap>0 && gap<=kLine && rests && std::fabs((t.y0+t.y1)/2-cy)<=kTouch && t.y1-t.y0<=32 && c.y1-c.y0<=32){shift=0;break;}}
            // A window under a wide one that stays, their right sides in line, is part of the same page (Free Soul: the
            // equipment under the character's card). Alone at the right side, it left a gap to the list beside it.
            if(shift>0)for(const auto &[box,s]:current)if(s==0 && box.x1-box.x0>gameWidth*0.6f && box.y1-box.y0>=96 && c.y1-c.y0>=96 &&
                std::fabs(c.x1-box.x1)<=kTouch && c.x0>=box.x0-kTouch && c.y0>box.y0 && std::fabs(c.y0-box.y1)<=kLine){shift=0;break;}}
        if(!menu)current.push_back({c,shift});
        static const bool trace=VP2S_ENV("VP2S_WS_TRACE")!=nullptr;
        if(trace)for(const auto &p:panels)std::fprintf(stderr,"[ws:ui] panel %.0f,%.0f..%.0f,%.0f of %zu pieces\n",p.x0-origin,p.y0-(2048.f-224),p.x1-origin,p.y1-(2048.f-224),boxes.size());
        if(trace)std::fprintf(stderr,"[ws:ui] cluster %.0f,%.0f..%.0f,%.0f placed=%d shift=%.0f\n",c.x0-origin,c.y0-(2048.f-224),c.x1-origin,c.y1-(2048.f-224),int(placed),shift);
        for(size_t i=0;i<boxes.size();++i)if(!boxes[i].empty() && root(i)==r)out[i].dx=shift;
    }
    return out;
}
UiPlace UiAnchors::pointerPlace(const UiBox &pointer,float gameWidth,float displayWidth){
    if(pointer.empty() || displayWidth-gameWidth<=1)return {};
    // The tip is the picture's lower right corner. Of the windows around it, the one that starts last is pointed at:
    // the pointer stands at the left end of a row. The pointer is a layer of its own and may be drawn before the window,
    // so the frame before counts too.
    const float x=pointer.x1-kTouch,y=pointer.y1-kTouch;const std::pair<UiBox,float> *best=nullptr;
    for(const auto *list:{&current,&previous}){for(const auto &c:*list){const auto &b=c.first;
            if(x>=b.x0-kPoint && x<=b.x1 && y>=b.y0-kTouch && y<=b.y1+kTouch && (!best || b.x0>best->first.x0))best=&c;}
        if(best && list==&current && best->first.x0>=pointer.x0)break;}   // a window starting under the pointer: no other can be meant
    UiPlace place;if(best)place.dx=best->second;else place=shifts({pointer},gameWidth,displayWidth).front();
    return place;
}
UiPlace UiAnchors::mapPanel(const UiBox &panel,float gameWidth,float displayWidth){
    const float gain=(displayWidth-gameWidth)/2,width=(panel.x1-panel.x0)/gameWidth,left=2048.f-gameWidth/2;
    if(panel.empty() || gain<=0.5f)return {};
    if(width<=0.36f || panel.x0-left>=gameWidth*0.12f)return shifts({panel},gameWidth,displayWidth).front();
    UiPlace place;place.scale=displayWidth/gameWidth;
    if(width>=0.9f && panel.x0<=left)return place;   // a backdrop: what is drawn over it has its own place
    place.scale=1+(place.scale-1)*(width-0.36f)/0.64f;place.dx=panel.x0-gain-2048.f-(panel.x0-2048.f)*place.scale;
    current.push_back({panel,-gain});return place;
}
UiBox uiBox(const bozo::render::Vertex *vertices,size_t count,UiBox box){
    for(size_t i=0;i<count;++i)box.add(vertices[i].x,vertices[i].y);
    return box;
}
std::array<float,16> uiShift(const UiPlace &p){return {p.scale,0,0,0,0,1,0,0,0,0,1,0,2048.f*(1-p.scale)+p.dx,0,0,1};}
}
