#include "native_ui_anchor.h"
#include "native_env.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <cstdio>
#include <cstdlib>
namespace vp2s {
namespace {
constexpr float kTouch=4.f,kPoint=8.f;
bool overlap(const UiBox &a,const UiBox &b){return a.x0<=b.x1+kTouch && b.x0<=a.x1+kTouch && a.y0<=b.y1+kTouch && b.y0<=a.y1+kTouch;}
float area(const UiBox &a,const UiBox &b){
    return std::max(0.f,std::min(a.x1,b.x1)-std::max(a.x0,b.x0)+1)*std::max(0.f,std::min(a.y1,b.y1)-std::max(a.y0,b.y0)+1);}
}
void UiBox::add(float x,float y){
    if(empty()){x0=x1=x;y0=y1=y;return;}
    x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);
}
UiAnchors &uiAnchors(){static UiAnchors anchors;return anchors;}
std::vector<UiPlace> UiAnchors::shifts(const std::vector<UiBox> &input,float gameWidth,float displayWidth,bool scene){
    if(scene)return std::vector<UiPlace>(input.size());
    std::vector<UiPlace> out(input.size());auto boxes=input;
    const float origin=2048.f-gameWidth/2;
    const float gain=(displayWidth-gameWidth)/2;if(gain<=0.5f){current.clear();return out;}
    // Backdrops: from edge to edge (2 % slack), stretched; out of the clusters.
    for(size_t i=0;i<boxes.size();++i)if(!boxes[i].empty() && boxes[i].x0-origin<=gameWidth*0.02f && boxes[i].x1-origin>=gameWidth*0.98f){
        out[i].scale=displayWidth/gameWidth;boxes[i]={};}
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
    std::vector<UiBox> cluster(boxes.size());
    for(size_t i=0;i<boxes.size();++i)if(!boxes[i].empty()){auto &c=cluster[root(i)];c.add(boxes[i].x0,boxes[i].y0);c.add(boxes[i].x1,boxes[i].y1);}
    for(size_t r=0;r<boxes.size();++r){if(root(r)!=r || cluster[r].empty())continue;const auto &c=cluster[r];
        // A cluster already placed this frame that it overlaps most decides; else its own place:
        // in frame pixels, starting in the left 12 % (centre left of 40 %) or ending in the right 12 % (centre right of 60 %).
        float shift=0,best=0;bool placed=false;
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
        if(!atPoint)for(const auto &[box,s]:current)if(overlap(c,box) && cx>=box.x0-kTouch && cx<=box.x1+kTouch && cy>=box.y0-kTouch && cy<=box.y1+kTouch &&
                                            c.x0>=box.x0-kTouch && c.x1<=box.x1+kTouch){
            const float a=area(c,box);if(!placed || a>best){best=a;shift=s;placed=true;}}
        // Else the cluster it continues from the frame before (a typed line: one side and its height kept) keeps its place.
        if(!placed)for(const auto &[box,s]:previous)if(overlap(c,box) && std::fabs(c.y0-box.y0)<=1 && std::fabs(c.y1-box.y1)<=1 &&
                                                       (std::fabs(c.x0-box.x0)<=1 || std::fabs(c.x1-box.x1)<=1)){shift=s;placed=true;break;}
        if(!placed){const float x0=c.x0-origin,x1=c.x1-origin,mid=(x0+x1)/2;
            if(x1-x0>gameWidth*0.6f){}   // a cluster across most of the frame (a dialog, a menu's body) stays
            else if(x0<gameWidth*0.12f && mid<gameWidth*0.4f)shift=-gain;else if(x1>gameWidth*0.88f && mid>gameWidth*0.6f)shift=gain;}
        current.push_back({c,shift});
        static const bool trace=VP2S_ENV("VP2S_WS_TRACE")!=nullptr;
        if(trace)std::fprintf(stderr,"[ws:ui] cluster %.0f,%.0f..%.0f,%.0f placed=%d shift=%.0f\n",c.x0-origin,c.y0-(2048.f-224),c.x1-origin,c.y1-(2048.f-224),int(placed),shift);
        for(size_t i=0;i<boxes.size();++i)if(!boxes[i].empty() && root(i)==r)out[i].dx=shift;
    }
    return out;
}
UiBox uiBox(const bozo::render::Vertex *vertices,size_t count,UiBox box){
    for(size_t i=0;i<count;++i)box.add(vertices[i].x,vertices[i].y);
    return box;
}
std::array<float,16> uiShift(const UiPlace &p){return {p.scale,0,0,0,0,1,0,0,0,0,1,0,2048.f*(1-p.scale)+p.dx,0,0,1};}
}
