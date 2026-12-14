#include "native_pad_icons.h"
#include "native_env.h"
#include "native_widescreen.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <string_view>
namespace vp2s {
namespace {
std::atomic<uint8_t> style{[]{const char *v=VP2S_ENV("VP2S_BUTTON_ICONS");return uint8_t(v && std::string_view(v)=="xbox");}()};
std::atomic<int> choice{0};

// A colour as the pictures hold it: R in the low byte, alpha on the GS's 0x80 scale.
struct Colour{float r=0,g=0,b=0,a=0;};
Colour unpack(uint32_t v){return {float(v&0xff),float((v>>8)&0xff),float((v>>16)&0xff),float(v>>24)};}
uint32_t pack(const Colour &c){
    const auto q=[](float v,float top){return uint32_t(std::clamp(std::lround(v),0L,long(top)));};
    return q(c.r,255)|q(c.g,255)<<8|q(c.b,255)<<16|q(c.a,255)<<24;
}
Colour mix(const Colour &a,const Colour &b,float t){return {a.r+(b.r-a.r)*t,a.g+(b.g-a.g)*t,a.b+(b.b-a.b)*t,a.a+(b.a-a.a)*t};}
float distance(const Colour &a,const Colour &b){return std::abs(a.r-b.r)+std::abs(a.g-b.g)+std::abs(a.b-b.b)+2*std::abs(a.a-b.a);}
float luminance(const Colour &c){return 0.299f*c.r+0.587f*c.g+0.114f*c.b;}
// The colour with its hue set to `hue` (degrees), saturated and bright enough to read (or as saturated and bright as it
// was: keep); grey stays grey unless forced.
Colour withHue(Colour c,float hue,bool force=false,bool keep=false){
    const float mx=std::max({c.r,c.g,c.b}),mn=std::min({c.r,c.g,c.b});
    if(!force && (mx<=0 || (mx-mn)/mx<0.2f))return c;
    const float s0=mx>0?(mx-mn)/mx:0.f;
    const float s=keep?s0:std::max(s0,0.55f),v=keep?mx:std::max(mx,200.f),h=hue/60.f,f=h-std::floor(h);
    const float p=v*(1-s),q=v*(1-s*f),t=v*(1-s*(1-f));
    switch(int(std::floor(h))%6){
    case 0:c.r=v;c.g=t;c.b=p;break;case 1:c.r=q;c.g=v;c.b=p;break;case 2:c.r=p;c.g=v;c.b=t;break;
    case 3:c.r=p;c.g=q;c.b=v;break;case 4:c.r=t;c.g=p;c.b=v;break;default:c.r=v;c.g=p;c.b=q;break;}
    return c;
}

// Letters as strokes on a unit box (x right, y down), each a polyline; arcs are short polylines.
struct Point{float x,y;};
using Stroke=std::vector<Point>;
std::vector<Stroke> arc(float cx,float cy,float rx,float ry,float from,float to,Stroke start={}){
    constexpr float kPi=3.14159265f;Stroke s=std::move(start);
    for(int k=0;k<=10;++k){const float t=(from+(to-from)*k/10.f)*kPi/180.f;s.push_back({cx+rx*std::cos(t),cy+ry*std::sin(t)});}
    return {s};
}
std::vector<Stroke> letter(char c){
    switch(c){
    case 'A':return {{{0.f,1.f},{0.5f,0.f},{1.f,1.f}},{{0.2f,0.64f},{0.8f,0.64f}}};
    case 'X':return {{{0.f,0.f},{1.f,1.f}},{{1.f,0.f},{0.f,1.f}}};
    case 'Y':return {{{0.f,0.f},{0.5f,0.5f},{1.f,0.f}},{{0.5f,0.5f},{0.5f,1.f}}};
    case 'T':return {{{0.f,0.f},{1.f,0.f}},{{0.5f,0.f},{0.5f,1.f}}};
    case 'K':return {{{0.f,0.f},{0.f,1.f}},{{1.f,0.f},{0.f,0.62f}},{{0.33f,0.42f},{1.f,1.f}}};
    case 'C':return arc(0.5f,0.5f,0.5f,0.5f,-50,-310);
    case 'B':{auto top=arc(0.62f,0.24f,0.38f,0.24f,-90,90,{{0.f,0.f}});auto low=arc(0.6f,0.74f,0.4f,0.26f,-90,90,{{0.f,0.48f}});
        top[0].push_back({0.f,0.48f});low[0].push_back({0.f,1.f});return {{{0.f,0.f},{0.f,1.f}},top[0],low[0]};}
    }
    return {};
}
float width(char c){return c=='B' || c=='C' || c=='K'?0.72f:0.86f;}
float segmentDistance(Point p,Point a,Point b){
    const float dx=b.x-a.x,dy=b.y-a.y,l=dx*dx+dy*dy;
    const float t=l>0?std::clamp(((p.x-a.x)*dx+(p.y-a.y)*dy)/l,0.f,1.f):0.f;
    return std::hypot(p.x-a.x-t*dx,p.y-a.y-t*dy);
}
// A run of letters placed in pixels: cell (left, top) of the first, height, stroke width, gap between letters.
struct Text{std::string_view text;float left,top,height,stroke,gap;};
float textDistance(const Text &t,Point p){
    float best=1e9f,x=t.left;
    for(const char c:t.text){
        const float w=width(c)*t.height,inner=t.stroke/2;
        // The strokes' centres keep half a stroke inside the letter's box.
        const float sx=w-2*inner,sy=t.height-2*inner;
        for(const auto &s:letter(c))for(size_t k=0;k+1<s.size();++k)
            best=std::min(best,segmentDistance(p,{x+inner+s[k].x*sx,t.top+inner+s[k].y*sy},{x+inner+s[k+1].x*sx,t.top+inner+s[k+1].y*sy}));
        x+=w+t.gap;
    }
    return best;
}
float textWidth(const Text &t){float w=0;for(const char c:t.text)w+=width(c)*t.height;return w+t.gap*float(t.text.size()-1);}
// The share of pixel (x, y) within `grow` pixels of the text's strokes (4 x 4 samples).
float coverage(const Text &t,int x,int y,float grow=0){
    int in=0;
    for(int j=0;j<4;++j)for(int i=0;i<4;++i)
        if(textDistance(t,{x+(i+0.5f)/4,y+(j+0.5f)/4})<=t.stroke/2+grow)++in;
    return in/16.f;
}

struct Rect{int x,y,w,h;};
enum class Button:uint8_t{Blank,Cross,Circle,Square,Triangle};
struct Icon{Rect box;Button button;};
// A page: its key, size, format, the texel hash of `checked` (the USA disc's pixels), then its parts.
struct Disc{Rect box;Button button;};
struct Plate{Rect letter,digit;char replacement;};   // L1 -> LB: the digit's place takes the new letter
struct Label{Rect box;std::string_view text;float height;};
struct Page{
    TextureKey key;uint32_t width,height,format;Rect checked;uint64_t hash;
    std::vector<Disc> discs;   // one set: each button's background is the others' (median) at its pixels
    // Recolour a button to the Xbox colour when the art colours it as its own PlayStation colour: in every picture of
    // an 8-bit page, in the button's own palette part of a 4-bit page (ownParts: cross, circle, square, triangle).
    bool recolour=false;std::array<int,4> ownParts{-1,-1,-1,-1};
    std::vector<Plate> plates;std::vector<Label> labels;
};
const std::vector<Page> &pages(){
    static const std::vector<Page> table={
        // The system page: the help line's buttons (blank, circle, cross, triangle, square at y 184, 24 square), each
        // coloured by its own palette part (5 red, 6 blue, 7 green, 8 pink); L1 / R1 / L2 / R2 plates and SELECT.
        {.key={0x00494853,0x41},.width=256,.height=256,.format=0x14,.checked={104,184,152,72},.hash=0x76859eaa4864df3full,
         .discs={{{136,184,24,24},Button::Blank},{{160,184,24,24},Button::Circle},{{184,184,24,24},Button::Cross},
                 {{208,184,24,24},Button::Triangle},{{232,184,24,24},Button::Square}},
         .recolour=true,.ownParts={6,5,8,7},
         .plates={{{170,213,11,13},{186,213,13,14},'B'},{{217,214,12,12},{234,213,13,14},'B'},
                  {{170,237,11,13},{186,237,13,14},'T'},{{217,238,12,12},{234,237,13,14},'T'}},
         .labels={{{104,220,56,12},"BACK",9.f}}},
        // The camp menu's party cards: engraved discs (21 square), themed by their part.
        {.key={0x00494853,0x3e},.width=512,.height=256,.format=0x14,.checked={440,0,48,48},.hash=0x831b9795d916bf5eull,
         .discs={{{441,1,21,21},Button::Square},{{465,1,21,21},Button::Cross},{{441,25,21,21},Button::Triangle},{{465,25,21,21},Button::Circle}}},
        // The battle HUD's party slots: glossy discs in their PlayStation colours (24 square).
        {.key={0x6972756b,0x11c},.width=256,.height=256,.format=0x13,.checked={0,0,106,28},.hash=0x9ad39d528d9f0405ull,
         .discs={{{2,2,24,24},Button::Square},{{28,2,24,24},Button::Cross},{{54,2,24,24},Button::Triangle},{{80,2,24,24},Button::Circle}},
         .recolour=true},
        // Soul Crush's prompts: all four in its pink (36 square), kept pink.
        {.key={0x6972756b,0x146},.width=256,.height=256,.format=0x14,.checked={178,0,78,78},.hash=0x07bfafc9a715ae45ull,
         .discs={{{180,2,36,36},Button::Square},{{218,2,36,36},Button::Cross},{{180,40,36,36},Button::Triangle},{{218,40,36,36},Button::Circle}}}};
    return table;
}
const Page *pageOf(const TextureKey &key){
    for(const auto &p:pages())if(p.key.tag==key.tag && p.key.index==(key.index&0xffff))return &p;
    return nullptr;
}
bool disc(const Page &p,const NativeTextureAsset &asset){
    if(asset.width!=p.width || asset.height!=p.height || asset.format!=p.format || asset.texels.size()!=size_t(p.width)*p.height)return false;
    uint64_t h=0xcbf29ce484222325ull;
    for(int y=p.checked.y;y<p.checked.y+p.checked.h;++y)for(int x=p.checked.x;x<p.checked.x+p.checked.w;++x){h^=asset.texels[size_t(y)*p.width+x];h*=0x100000001b3ull;}
    return h==p.hash;
}
char xboxLetter(Button b){return b==Button::Cross?'A':b==Button::Circle?'B':b==Button::Square?'X':'Y';}
float xboxHue(Button b){return b==Button::Cross?105.f:b==Button::Circle?2.f:b==Button::Square?212.f:48.f;}
// The PlayStation colour's hue (cross blue, circle red, square pink, triangle green) and how far a colour may be from it.
bool ownColour(Button b,const Colour &c){
    const float mx=std::max({c.r,c.g,c.b}),mn=std::min({c.r,c.g,c.b});
    if(mx<=0 || (mx-mn)/mx<0.2f)return false;
    float h;const float d=mx-mn;
    if(mx==c.r)h=60*std::fmod((c.g-c.b)/d+6,6.f);else if(mx==c.g)h=60*((c.b-c.r)/d+2);else h=60*((c.r-c.g)/d+4);
    const float want=b==Button::Cross?240.f:b==Button::Circle?0.f:b==Button::Square?300.f:130.f;
    const float off=std::abs(std::fmod(h-want+540,360.f)-180);
    return off<40;
}

void replaceDiscs(const Page &p,unsigned part,std::vector<uint32_t> &rgba){
    const auto at=[&](int x,int y)->uint32_t &{return rgba[size_t(y)*p.width+x];};
    for(size_t i=0;i<p.discs.size();++i){
        const auto &d=p.discs[i];if(d.button==Button::Blank)continue;
        const Disc *blank=nullptr;for(const auto &o:p.discs)if(o.button==Button::Blank && o.box.w==d.box.w && o.box.h==d.box.h)blank=&o;
        const int w=d.box.w,h=d.box.h;
        std::vector<Colour> source(size_t(w)*h),background(source.size());std::vector<float> differs(source.size());
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            const size_t k=size_t(y)*w+x;source[k]=unpack(at(d.box.x+x,d.box.y+y));
            // The other buttons' pixels here, as the median per channel: a pixel only this button's symbol covers is the
            // disc behind it (the symbols overlap each other in few pixels).
            std::vector<Colour> others;
            for(size_t j=0;j<p.discs.size();++j)if(j!=i){
                const auto &o=p.discs[j].box;if(x<o.w && y<o.h)others.push_back(unpack(at(o.x+x,o.y+y)));}
            const auto median=[&](float Colour::*f){std::vector<float> v;for(const auto &c:others)v.push_back(c.*f);std::sort(v.begin(),v.end());
                const size_t n=v.size();return n%2?v[n/2]:(v[n/2-1]+v[n/2])/2;};
            background[k]={median(&Colour::r),median(&Colour::g),median(&Colour::b),median(&Colour::a)};
            // Where two other symbols cross, the median is a symbol's: the least coloured of the others is the disc.
            const auto chroma=[](const Colour &c){return std::max({c.r,c.g,c.b})-std::min({c.r,c.g,c.b});};
            // The battle page's coloured symbols on grey discs: the least coloured of all four is the disc.
            if(chroma(background[k])>12 || p.format==0x13){others.push_back(source[k]);for(const auto &c:others)if(chroma(c)<chroma(background[k]))background[k]=c;}
            // A set with a blank button (the system page's): that is the disc.
            if(blank)background[k]=unpack(at(blank->box.x+x,blank->box.y+y));
            differs[k]=distance(source[k],background[k]);
        }
        // The battle page: a pixel every button colours (symbols crossing in all four) takes its grey neighbours' mean.
        if(p.format==0x13)for(int pass=0;pass<3;++pass){auto next=background;
            const auto chroma=[](const Colour &c){return std::max({c.r,c.g,c.b})-std::min({c.r,c.g,c.b});};
            for(int y=0;y<h;++y)for(int x=0;x<w;++x){const size_t k=size_t(y)*w+x;if(chroma(background[k])<=12)continue;
                Colour sum;int n=0;
                for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){const int sx=x+dx,sy=y+dy;if(sx<0 || sy<0 || sx>=w || sy>=h)continue;
                    const auto &c=background[size_t(sy)*w+sx];if(chroma(c)>12)continue;sum.r+=c.r;sum.g+=c.g;sum.b+=c.b;sum.a+=c.a;++n;}
                if(n)next[k]={sum.r/n,sum.g/n,sum.b/n,sum.a/n};}
            background=std::move(next);}
        // The symbol's pixels: those unlike the disc behind, and their neighbours (its soft edge).
        std::vector<uint8_t> symbol(source.size());
        for(int y=0;y<h;++y)for(int x=0;x<w;++x)for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
            const int sx=x+dx,sy=y+dy;if(sx>=0 && sy>=0 && sx<w && sy<h && differs[size_t(sy)*w+sx]>40)symbol[size_t(y)*w+x]=1;}
        // Its colour: the third of its pixels most unlike the disc.
        std::vector<size_t> ranked;for(size_t k=0;k<source.size();++k)if(differs[k]>40)ranked.push_back(k);
        if(ranked.empty())continue;
        std::sort(ranked.begin(),ranked.end(),[&](size_t a,size_t b){return differs[a]>differs[b];});
        Colour ink;const size_t n=std::max<size_t>(1,ranked.size()/3);
        for(size_t k=0;k<n;++k){const auto &c=source[ranked[k]];ink.r+=c.r;ink.g+=c.g;ink.b+=c.b;ink.a+=c.a;}
        ink={ink.r/n,ink.g/n,ink.b/n,ink.a/n};
        const int own=p.ownParts[size_t(d.button)-1];
        // The button's own part colours it as its PlayStation colour: the Xbox colour there whatever the symbol's ink.
        const bool ownPart=p.recolour && p.format==0x14 && int(part)==own;
        if(p.recolour && ((p.format==0x13 && ownColour(d.button,ink)) || ownPart))ink=withHue(ink,xboxHue(d.button),true);
        const float size=float(std::min(w,h)),height=std::round(size*0.48f),stroke=std::max(1.6f,size*0.085f+0.3f);
        const char c=xboxLetter(d.button);
        Text t{std::string_view(&c,1),0,0,height,stroke,0};
        t.left=d.box.x+w/2.f-textWidth(t)/2;t.top=d.box.y+h/2.f-height/2;
        Text shade=t;shade.left+=0.8f;shade.top+=0.8f;
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            const size_t k=size_t(y)*w+x;Colour out=symbol[k] || differs[k]>12 || p.format==0x13?background[k]:source[k];
            const float s=coverage(shade,d.box.x+x,d.box.y+y),cov=coverage(t,d.box.x+x,d.box.y+y);
            if(s>0)out=mix(out,Colour{out.r*0.35f,out.g*0.35f,out.b*0.35f,out.a},s*0.7f);
            if(cov>0){const float a=out.a;out=mix(out,ink,cov);out.a=std::max(a,ink.a*cov);}
            if(ownPart && cov<1)out=mix(withHue(out,xboxHue(d.button),false,true),out,cov);   // the rim's colour too
            at(d.box.x+x,d.box.y+y)=pack(out);
        }
    }
}
// Inverse-distance fill of a rectangle from the pixels around it (the plate's face behind a digit).
void fill(const Page &p,std::vector<uint32_t> &rgba,const Rect &r){
    std::vector<std::pair<Point,Colour>> edge;
    for(int x=r.x-1;x<=r.x+r.w;++x)for(const int y:{r.y-1,r.y+r.h})if(x>=0 && y>=0 && x<int(p.width) && y<int(p.height))edge.push_back({{float(x),float(y)},unpack(rgba[size_t(y)*p.width+x])});
    for(int y=r.y;y<r.y+r.h;++y)for(const int x:{r.x-1,r.x+r.w})if(x>=0 && x<int(p.width))edge.push_back({{float(x),float(y)},unpack(rgba[size_t(y)*p.width+x])});
    for(int y=r.y;y<r.y+r.h;++y)for(int x=r.x;x<r.x+r.w;++x){
        Colour sum;float total=0;
        for(const auto &[q,c]:edge){const float dx=q.x-x,dy=q.y-y,wgt=1/((dx*dx+dy*dy)*(dx*dx+dy*dy));sum.r+=c.r*wgt;sum.g+=c.g*wgt;sum.b+=c.b*wgt;sum.a+=c.a*wgt;total+=wgt;}
        rgba[size_t(y)*p.width+x]=pack({sum.r/total,sum.g/total,sum.b/total,sum.a/total});
    }
}
// The letters' colour in a rectangle: the quarter of its pixels least like the rest's median.
Colour inkOf(const Page &p,const std::vector<uint32_t> &rgba,const Rect &r,bool bright){
    std::vector<Colour> px;for(int y=r.y;y<r.y+r.h;++y)for(int x=r.x;x<r.x+r.w;++x){const auto c=unpack(rgba[size_t(y)*p.width+x]);if(c.a>32)px.push_back(c);}
    if(px.empty())return {};
    std::sort(px.begin(),px.end(),[&](const Colour &a,const Colour &b){return bright?luminance(a)>luminance(b):luminance(a)<luminance(b);});
    Colour sum;const size_t n=std::max<size_t>(1,px.size()/4);
    for(size_t k=0;k<n;++k){sum.r+=px[k].r;sum.g+=px[k].g;sum.b+=px[k].b;sum.a+=px[k].a;}
    return {sum.r/n,sum.g/n,sum.b/n,sum.a/n};
}
void replacePlates(const Page &p,std::vector<uint32_t> &rgba){
    for(const auto &plate:p.plates){
        // The letter's ink: the plate's L or R, its upright stroke (the two columns inside its outline).
        Colour ink;int n=0;
        for(int y=plate.letter.y+2;y<plate.letter.y+plate.letter.h-2;++y)for(int x=plate.letter.x+1;x<plate.letter.x+3;++x){
            const auto c=unpack(rgba[size_t(y)*p.width+x]);ink.r+=c.r;ink.g+=c.g;ink.b+=c.b;ink.a+=c.a;++n;}
        ink={ink.r/n,ink.g/n,ink.b/n,ink.a/n};
        fill(p,rgba,plate.digit);
        const char c=plate.replacement;
        Text t{std::string_view(&c,1),0,0,12.f,2.f,0};
        t.left=plate.digit.x+plate.digit.w/2.f-textWidth(t)/2;t.top=plate.digit.y+1.f;
        for(int y=plate.digit.y;y<plate.digit.y+plate.digit.h;++y)for(int x=plate.digit.x;x<plate.digit.x+plate.digit.w;++x){
            const float cov=coverage(t,x,y);if(cov<=0)continue;
            auto &v=rgba[size_t(y)*p.width+x];Colour out=unpack(v);const float a=out.a;out=mix(out,ink,cov);out.a=std::max(a,ink.a*cov);v=pack(out);}
    }
}
void replaceLabels(const Page &p,std::vector<uint32_t> &rgba){
    for(const auto &l:p.labels){
        // Letters in the label's light colour with its dark outline, on nothing.
        const Colour light=inkOf(p,rgba,l.box,true),dark=inkOf(p,rgba,l.box,false);
        for(int y=l.box.y;y<l.box.y+l.box.h;++y)for(int x=l.box.x;x<l.box.x+l.box.w;++x)rgba[size_t(y)*p.width+x]=0;
        Text t{l.text,float(l.box.x)+2,float(l.box.y)+1,l.height,2.f,1.6f};
        for(int y=l.box.y;y<l.box.y+l.box.h;++y)for(int x=l.box.x;x<l.box.x+l.box.w;++x){
            const float edge=coverage(t,x,y,1.f),cov=coverage(t,x,y);if(edge<=0)continue;
            Colour out=dark;out.a*=edge;out=mix(out,light,cov);out.a=std::max(out.a,light.a*cov);
            rgba[size_t(y)*p.width+x]=pack(out);}
    }
}
}
ButtonIcons buttonIcons(){return ButtonIcons(style.load(std::memory_order_relaxed));}
void setButtonIcons(ButtonIcons s){style.store(uint8_t(s),std::memory_order_relaxed);}
int buttonIconsChoice(){return choice.load(std::memory_order_relaxed);}
void loadButtonIconsChoice(int c){choice.store(std::clamp(c,0,2),std::memory_order_relaxed);}
void setButtonIconsChoice(int c){loadButtonIconsChoice(c);saveDisplaySettings();}
bool hasPadIcons(const TextureKey &key){return pageOf(key)!=nullptr;}
void applyPadIcons(const NativeTextureAsset &asset,unsigned part,std::vector<uint32_t> &rgba){
    if(buttonIcons()!=ButtonIcons::Xbox)return;
    const Page *p=pageOf(asset.key);
    if(!p || rgba.size()!=size_t(p->width)*p->height || !disc(*p,asset))return;
    replaceDiscs(*p,part,rgba);replacePlates(*p,rgba);replaceLabels(*p,rgba);
}
}
