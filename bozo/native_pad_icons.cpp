#include "native_pad_icons.h"
#include "native_env.h"
#include "native_widescreen.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <string>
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
    case 'B':{auto top=arc(0.62f,0.24f,0.38f,0.24f,-90,90,{{0.f,0.f}});auto low=arc(0.6f,0.74f,0.4f,0.26f,-90,90,{{0.f,0.48f}});
        top[0].push_back({0.f,0.48f});low[0].push_back({0.f,1.f});return {{{0.f,0.f},{0.f,1.f}},top[0],low[0]};}
    }
    return {};
}
float width(char c){return c=='B'?0.72f:0.86f;}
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
// The share of pixel (x, y) the text's strokes cover (4 x 4 samples).
float coverage(const Text &t,int x,int y){
    int in=0;
    for(int j=0;j<4;++j)for(int i=0;i<4;++i)
        if(textDistance(t,{x+(i+0.5f)/4,y+(j+0.5f)/4})<=t.stroke/2)++in;
    return in/16.f;
}

struct Rect{int x,y,w,h;};
enum class Button:uint8_t{Blank,Cross,Circle,Square,Triangle};
struct Icon{Rect box;Button button;};
// A page: its key, size, format, the texel hash of `checked` (the USA disc's pixels), then its parts.
struct Disc{Rect box;Button button;};
struct Page{
    TextureKey key;uint32_t width,height,format;Rect checked;uint64_t hash;
    std::vector<Disc> discs;   // one set: each button's background is the others' (median) at its pixels
    // Recolour a button to the Xbox colour when the art colours it as its own PlayStation colour: in every picture of
    // an 8-bit page, in the button's own palette part of a 4-bit page (ownParts: cross, circle, square, triangle).
    bool recolour=false;std::array<int,4> ownParts{-1,-1,-1,-1};
    bool systemPage=false;   // rebuilt in its palette indices first (rebuiltSystemPage)
};
const std::vector<Page> &pages(){
    static const std::vector<Page> table={
        // The system page: the help line's buttons (blank, circle, cross, triangle, square at y 184, 24 square), each
        // coloured by its own palette part (5 red, 6 blue, 7 green, 8 pink); L1 / R1 / L2 / R2 plates, SELECT, and the
        // L3 / R3 sticks (y 126..160).
        {.key={0x00494853,0x41},.width=256,.height=256,.format=0x14,.checked={104,126,152,130},.hash=0xdea05265c91966f3ull,
         .discs={{{136,184,24,24},Button::Blank},{{160,184,24,24},Button::Circle},{{184,184,24,24},Button::Cross},
                 {{208,184,24,24},Button::Triangle},{{232,184,24,24},Button::Square}},
         .recolour=true,.ownParts={6,5,8,7},.systemPage=true},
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

// `original`: the picture as the game's art has it; `rgba`: the picture to change (the system page's already rebuilt,
// its discs blank).
void replaceDiscs(const Page &p,unsigned part,const std::vector<uint32_t> &original,std::vector<uint32_t> &rgba){
    const auto at=[&](int x,int y)->uint32_t &{return rgba[size_t(y)*p.width+x];};
    const auto was=[&](int x,int y){return unpack(original[size_t(y)*p.width+x]);};
    for(size_t i=0;i<p.discs.size();++i){
        const auto &d=p.discs[i];if(d.button==Button::Blank)continue;
        const int w=d.box.w,h=d.box.h;
        std::vector<Colour> source(size_t(w)*h),background(source.size());std::vector<float> differs(source.size());
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            const size_t k=size_t(y)*w+x;source[k]=was(d.box.x+x,d.box.y+y);
            // The other buttons' pixels here, as the median per channel: a pixel only this button's symbol covers is the
            // disc behind it (the symbols overlap each other in few pixels).
            std::vector<Colour> others;
            for(size_t j=0;j<p.discs.size();++j)if(j!=i){
                const auto &o=p.discs[j].box;if(x<o.w && y<o.h)others.push_back(was(o.x+x,o.y+y));}
            const auto median=[&](float Colour::*f){std::vector<float> v;for(const auto &c:others)v.push_back(c.*f);std::sort(v.begin(),v.end());
                const size_t n=v.size();return n%2?v[n/2]:(v[n/2-1]+v[n/2])/2;};
            background[k]={median(&Colour::r),median(&Colour::g),median(&Colour::b),median(&Colour::a)};
            // Where two other symbols cross, the median is a symbol's: the least coloured of the others is the disc.
            const auto chroma=[](const Colour &c){return std::max({c.r,c.g,c.b})-std::min({c.r,c.g,c.b});};
            // The battle page's coloured symbols on grey discs: the least coloured of all four is the disc.
            if(chroma(background[k])>12 || p.format==0x13){others.push_back(source[k]);for(const auto &c:others)if(chroma(c)<chroma(background[k]))background[k]=c;}
            // The system page: its rebuilt disc.
            if(p.systemPage)background[k]=unpack(at(d.box.x+x,d.box.y+y));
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
            const size_t k=size_t(y)*w+x;Colour out=symbol[k] || differs[k]>12 || p.format==0x13 || p.systemPage?background[k]:source[k];
            const float s=coverage(shade,d.box.x+x,d.box.y+y),cov=coverage(t,d.box.x+x,d.box.y+y);
            if(s>0)out=mix(out,Colour{out.r*0.35f,out.g*0.35f,out.b*0.35f,out.a},s*0.7f);
            if(cov>0){const float a=out.a;out=mix(out,ink,cov);out.a=std::max(a,ink.a*cov);}
            at(d.box.x+x,d.box.y+y)=pack(out);
        }
    }
}

// The system page (00494853:41) rebuilt in its palette indices, so that every palette part (each theme, each button's
// own colour) shows it as the game's art would:
// - each button's disc: the blank disc's layout in that button's own indices (each blank index takes the index the
//   button has most often there). The buttons' discs use different indices for the same shading (a disc is drawn in
//   its own part, where only its own indices give the dark disc), so a disc taken from the other buttons' pixels came
//   out pale in a button's own part;
// - the L1 / R1 / L2 / R2 plates: the digit taken out (the plates share one face: a pixel one plate's glyph covers is
//   another's face) and B or T drawn in the plates' font (R's and L's strokes: face f, left edge c, shade 7, under e);
// - SELECT: BACK in the label font (START's A, SELECT's C, B and K drawn in their strokes), outlined as the font is.
namespace systempage {
constexpr std::string_view kPlateB[]={
    "77a7a77a7...",
    "cffffffff8a.",
    "cfca77a7aff.",
    "cf7.....afc.",
    "cfccccacefe.",
    "cfffffff8c..",
    "cfca77a7aff.",
    "cf7......afc",
    "cf7......7fa",
    "cf7......cfc",
    "cfccccccacef",
    "cffffffffe8.",
    "ceeeeeeeee.."};
constexpr std::string_view kPlateT[]={
    "77a7a77a7a7",
    "cffffffffff",
    "a7a7cf7a7a7",
    "....cf7....",
    "....cf7....",
    "....cf7....",
    "....cf7....",
    "....cf7....",
    "....cf7....",
    "....cf7....",
    "....cf7....",
    "....cf7....",
    "....cee...."};
constexpr std::string_view kLabelB[]={
    "8ffff87.",
    "ef7778fb",
    "8f...7fa",
    "8f...afe",
    "effffff5",
    "8f7778fb",
    "8f...7fa",
    "ef...afe",
    "8ffffff8",
    "b77797d."};
constexpr std::string_view kLabelK[]={
    "ce...7e8",
    "8f..7fa.",
    "8f.7fa..",
    "ef7fa...",
    "8fffa...",
    "8fafe...",
    "ef.7fa..",
    "8f..7fa.",
    "8f...7f8",
    "b7....7d"};
int hex(char c){return c>='a'?c-'a'+10:c-'0';}
std::vector<uint8_t> rebuild(const std::vector<uint8_t> &from,const std::array<uint32_t,256> &palette){
    constexpr int W=256;
    std::vector<int> I(from.begin(),from.end());
    const auto o=[&](int x,int y){return int(from[size_t(y)*W+x]);};
    const auto px=[&](int x,int y)->int &{return I[size_t(y)*W+x];};
    // Discs (x, own part: circle 5, cross 6, triangle 7, square 8). The mapping is counted on the disc only: the
    // symbol's pixels (coloured in its own part) and their neighbours are left out, else a blank index the symbol
    // mostly covers took the symbol's index.
    for(const auto [x0,own]:{std::array<int,2>{160,5},{184,6},{208,7},{232,8}}){
        const auto coloured=[&](int x,int y){const uint32_t c=palette[size_t(own)*16+o(x0+x,184+y)];
            const int r=c&0xff,g=(c>>8)&0xff,b=(c>>16)&0xff;return std::max({r,g,b})-std::min({r,g,b})>40;};
        std::array<std::array<int,16>,16> count{},all{};std::array<std::array<int,16>,16> first{};
        for(auto &f:first)f.fill(1<<30);
        for(int y=0;y<24;++y)for(int x=0;x<24;++x){
            bool near=false;
            for(int v=std::max(0,y-1);v<=std::min(23,y+1);++v)for(int u=std::max(0,x-1);u<=std::min(23,x+1);++u)near|=coloured(u,v);
            const int b=o(136+x,184+y),v=o(x0+x,184+y);++all[b][v];if(!near)++count[b][v];first[b][v]=std::min(first[b][v],y*24+x);}
        std::array<int,16> map;
        for(int b=0;b<16;++b){
            const auto &n=std::any_of(count[b].begin(),count[b].end(),[](int c){return c>0;})?count[b]:all[b];
            map[b]=b;int best=0;
            for(int v=0;v<16;++v)if(n[v]>best || (n[v]==best && best && first[b][v]<first[b][map[b]])){best=n[v];map[b]=v;}}
        for(int y=0;y<24;++y)for(int x=0;x<24;++x)px(x0+x,184+y)=map[o(136+x,184+y)];
    }
    // Plates.
    const auto glyph=[](int v){return v==0xc || v==0xf || v==7 || v==0xa || v==8 || v==0xe;};
    for(const int dy:{0,24})for(const auto [x0,x1,at]:{std::array<int,3>{183,202,184},std::array<int,3>{230,251,233}}){
        for(int y=213+dy;y<227+dy;++y)for(int x=x0;x<x1;++x){
            if(!glyph(o(x,y)))continue;
            const int ox=x>=230?x-48:x+48,oy=dy?y-24:y+24;int v=-1;
            for(const auto [cx,cy]:{std::array<int,2>{x,oy},{ox,y},{ox,oy}})if(!glyph(o(cx,cy))){v=o(cx,cy);break;}
            px(x,y)=v;
        }
        for(int y=213+dy;y<227+dy;++y)for(int x=x0;x<x1;++x){
            if(px(x,y)>=0)continue;
            for(int d=1;d<10 && px(x,y)<0;++d)for(const int cx:{x-d,x+d})if(px(cx,y)>=0 && !glyph(o(cx,y))){px(x,y)=px(cx,y);break;}
        }
        const auto &art=dy?kPlateT:kPlateB;
        for(int r=0;r<13;++r)for(int c=0;c<int(art[r].size());++c)if(art[r][c]!='.')px(at+c,213+dy+r)=hex(art[r][c]);
    }
    // L3 / R3 -> LS / RS: the 3's lower half is the S's; its rows 136..140 (the middle stroke and the upper right
    // side) become the S's upper left side and its diagonal, in the font's levels (as part 14 shows them: b white,
    // e and 9 light edges, c and f grey). The 3's other pixels there take the cap's from beside them.
    {
        const auto bright=[](int v){return v==0xb || v==0xe || v==9 || v==0xc || v==0xf;};
        // Each 3's left and right strokes (L3: x 211 and 215, R3: 242 and 247; 3 wide).
        for(const auto [l,r]:{std::array<int,2>{211,215},{242,247}}){
            std::array<std::vector<std::pair<int,int>>,5> S;   // (x, index) per row 136..140
            S[0]={{l,9},{l+1,0xb},{l+2,9}};
            S[1]={{l,0xc},{l+1,0xb},{l+2,0xb},{l+3,0xf}};
            for(int x=l+1;x<=r;++x)S[2].push_back({x,x==l+1?9:x==r?0xf:0xb});
            for(int x=l+2;x<=r+2;++x)S[3].push_back({x,x==l+2?0xf:0xb});
            S[4]={{r,9},{r+1,0xb},{r+2,0xb}};
            for(int k=0;k<5;++k){
                const int y=136+k;
                for(int x=l-1;x<=r+3;++x){
                    if(!bright(o(x,y)))continue;
                    int v=-1;for(int d=1;d<8 && v<0;++d)for(const int u:{x-d,x+d})if(!bright(o(u,y))){v=o(u,y);break;}
                    px(x,y)=v<0?0xa:v;
                }
                for(const auto [x,v]:S[k])px(x,y)=v;
            }
        }
    }
    // The label.
    struct Glyph{std::vector<std::string> rows;};
    const auto copy=[&](int x0,int x1,std::initializer_list<int> ys){Glyph g;
        for(const int y:ys){std::string r;for(int x=x0;x<x1;++x){const int v=o(x,y);r+=v<=4?'.':"0123456789abcdef"[v];}g.rows.push_back(r);}
        return g;};
    const auto art=[](const auto &rows){Glyph g;for(const auto r:rows)g.rows.emplace_back(r);return g;};
    const std::array<Glyph,4> word={art(kLabelB),copy(128,137,{245,246,247,248,249,249,250,251,252,253}),
        copy(140,149,{221,222,223,224,225,226,227,228,229,230}),art(kLabelK)};
    constexpr int bx0=104,by0=219,bx1=160,by1=232,gap=1;
    int total=gap*3;for(const auto &g:word)total+=int(g.rows[0].size());
    std::vector<uint8_t> face(size_t(W)*256);
    for(int y=by0;y<by1;++y)for(int x=bx0;x<bx1;++x)px(x,y)=0;
    int x=bx0+(bx1-bx0-total)/2;
    for(const auto &g:word){
        for(int r=0;r<int(g.rows.size());++r)for(int c=0;c<int(g.rows[r].size());++c)
            if(g.rows[r][c]!='.'){px(x+c,221+r)=hex(g.rows[r][c]);face[size_t(221+r)*W+x+c]=1;}
        x+=int(g.rows[0].size())+gap;
    }
    // The font's outline: 4 within two pixels of a letter, fading to 3 and 2.
    for(int y=by0;y<by1;++y)for(int x=bx0;x<bx1;++x){
        if(face[size_t(y)*W+x])continue;
        float d=1e9f;
        for(int v=y-3;v<=y+3;++v)for(int u=x-3;u<=x+3;++u)if(v>=0 && v<256 && u>=0 && u<W && face[size_t(v)*W+u])d=std::min(d,std::hypot(float(u-x),float(v-y)));
        px(x,y)=d<=2.f?4:d<=2.3f?3:d<=2.9f?2:0;
    }
    return std::vector<uint8_t>(I.begin(),I.end());
}
}
const std::vector<uint8_t> &rebuiltSystemPage(const NativeTextureAsset &asset){
    static std::mutex lock;static std::vector<std::pair<uint64_t,std::vector<uint8_t>>> cache;
    std::lock_guard guard(lock);
    for(const auto &[id,t]:cache)if(id==asset.identity)return t;
    cache.emplace_back(asset.identity,systempage::rebuild(asset.texels,asset.palette));
    return cache.back().second;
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
    const std::vector<uint32_t> original=rgba;
    if(p->systemPage){
        // Each index's colour in this picture, from a pixel that has it.
        const auto &rebuilt=rebuiltSystemPage(asset);
        std::array<uint32_t,16> colour{};std::array<bool,16> known{};
        for(size_t k=0;k<rgba.size();++k){const auto v=asset.texels[k]&15;if(!known[v]){known[v]=true;colour[v]=original[k];}}
        for(size_t k=0;k<rgba.size();++k)if(rebuilt[k]!=asset.texels[k] && known[rebuilt[k]&15])rgba[k]=colour[rebuilt[k]&15];
    }
    replaceDiscs(*p,part,original,rgba);
}
}
