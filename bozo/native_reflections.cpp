#include "native_reflections.h"
#include "native_reflection_floors.h"
#include "bozo/render/gl.h"
#include "bozo/render/png_write.h"
#include "bozo/render/texture_replace.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <format>
#include <future>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
namespace vp2s {
namespace {
using bozo::render::Material;using bozo::render::Renderer;using bozo::render::Screen;
namespace gl=bozo::render::gl;
// Diagnostic: VP2S_REFLECTION_SURVEY=<folder> prints each texture of the picture's largest level plane once, with its share of
// the picture (all its meshes together), and writes it there as <identity>.png: how native_reflection_floors.h is made.
// Waters, and all else that is level and blended, each on its own: the share in its plane and, for a surface with waves, in all.
const bool kTraced=std::getenv("VP2S_REFLECTION_TRACE")!=nullptr;   // prints whether a water has the game's own reflection
const char *surveyFolder(){static const char *const v=std::getenv("VP2S_REFLECTION_SURVEY");return v && *v?v:nullptr;}
float dot(const float *a,const float *b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
void cross(const float *a,const float *b,float *out){out[0]=a[1]*b[2]-a[2]*b[1];out[1]=a[2]*b[0]-a[0]*b[2];out[2]=a[0]*b[1]-a[1]*b[0];}
bool sceneDraw(const Renderer::Batch &b){
    const auto &m=b.material;return !m.target && m.depthTest && m.depthWrite && m.textured && !m.fromFrame && !m.lines && b.count>=3;
}
uint64_t identityOf(const Renderer::Batch &batch){   // present thread only
    static std::unordered_map<uint64_t,uint64_t> seen;   // by Texture::version, new for every decode
    const auto &t=batch.texture;if(!t || !t->asset || t->rgba.empty())return 0;
    if(const auto at=seen.find(t->version);at!=seen.end())return at->second;
    if(seen.size()>8192)seen.clear();
    return seen[t->version]=bozo::render::textureIdentity(*t);
}
bool reflective(const Renderer::Batch &b){return sceneDraw(b) && (surveyFolder() || reflectiveFloor(identityOf(b)));}
bool blendedDraw(const Renderer::Batch &b){   // water: over the bed, no depth of its own
    const auto &m=b.material;return !m.target && m.depthTest && !m.depthWrite && m.textured && !m.fromFrame && !m.lines && b.count>=3;
}
uint64_t surveyed=0;   // the survey of waters: the only texture that counts now
bool water(const Renderer::Batch &b){return blendedDraw(b) && (surveyed?identityOf(b)==surveyed:reflectiveWater(identityOf(b))!=nullptr);}
}
static std::vector<ReflectiveFloor> &added(bool waters){
    const auto listed=[](const char *name){
        std::vector<ReflectiveFloor> out;const char *at=std::getenv(name);
        while(at && *at){
            char *end=nullptr;ReflectiveFloor f;f.texture=std::strtoull(at,&end,16);if(end==at)break;
            for(float *value:{&f.strength,&f.spread,&f.waves,&f.solid})if(*end==':')*value=std::strtof(end+1,&end);
            out.push_back(f);at=*end==','?end+1:nullptr;}
        return out;};
    static std::vector<ReflectiveFloor> lists[2]={listed("VP2S_REFLECTION_FLOORS"),listed("VP2S_REFLECTION_WATERS")};
    return lists[waters];
}
void addReflectiveFloor(uint64_t id,float strength,float spread){added(false).push_back({id,strength,spread});}
void addReflectiveWater(uint64_t id,float strength,float spread,float waves,float solid){added(true).push_back({id,strength,spread,waves,solid});}
template<size_t N> static const ReflectiveFloor *find(const ReflectiveFloor (&table)[N],bool waters,uint64_t id){
    if(!id)return nullptr;
    for(const auto &f:added(waters))if(f.texture==id)return &f;
    const auto at=std::lower_bound(std::begin(table),std::end(table),id,[](const ReflectiveFloor &f,uint64_t v){return f.texture<v;});
    return at!=std::end(table) && at->texture==id?at:nullptr;
}
const ReflectiveFloor *reflectiveFloor(uint64_t id){return find(kReflectiveFloors,false,id);}
const ReflectiveFloor *reflectiveWater(uint64_t id){return find(kReflectiveWaters,true,id);}
std::optional<ReflectionView> reflectionView(const float *m,const Screen &screen){
    const float x[3]={m[0],m[4],m[8]},y[3]={m[1],m[5],m[9]},z[3]={m[2],m[6],m[10]},w[3]={m[3],m[7],m[11]};
    const float ww=dot(w,w);if(!(ww>1e-12f))return std::nullopt;   // not a perspective
    ReflectionView v;v.cx=screen.originX+screen.width/2;v.cy=screen.originY+screen.height/2;
    float fx[3],fy[3];for(int i=0;i<3;++i){fx[i]=x[i]-v.cx*w[i];fy[i]=y[i]-v.cy*w[i];}
    v.fx=std::sqrt(dot(fx,fx)/ww);v.fy=std::sqrt(dot(fy,fy)/ww);
    const float b=dot(z,w)/ww;v.b=b*screen.gsZScale;v.a=(m[14]-b*m[15])*screen.gsZScale;
    if(!(v.fx>1) || !(v.fy>1) || !(v.a>0))return std::nullopt;
    return v;
}
bool samePlane(const ReflectionPlane &a,const ReflectionPlane &b){return dot(a.n,b.n)>.99f && std::fabs(a.d-b.d)<8-.1f*a.d;}
std::optional<ReflectionPlane> reflectionPlane(const Renderer::Frame &frame,size_t end,const ReflectionView &v,const BatchMatrix &matrixOf,
                                               const ReflectionPlane *last,bool waters){
    struct Level {float n[3],at[3],area;size_t batch;};   // a triangle: its normal, its centre, what is seen of it
    // On a coarse grid over the picture, the nearest one a cell: a hidden storey below would outweigh the floor above it.
    constexpr int kColumns=96,kRows=64;struct Cell {float z=1e30f;int level=-1;};
    static thread_local std::vector<Level> levels;static thread_local std::vector<Cell> cells;levels.clear();cells.assign(kColumns*kRows,{});
    const float hx=frame.screen.width/2,hy=frame.screen.height/2,dx=2*hx/kColumns,dy=2*hy/kRows;
    for(size_t i=0;i<end && i<frame.batches.size();++i){
        const auto &b=frame.batches[i];if(!(waters?water(b):reflective(b)))continue;
        const float *m=matrixOf(i);
        for(uint32_t k=0;k+2<b.count && size_t(b.first)+k+2<frame.vertices.size();k+=3){
            float p[3][3],x0=1e30f,y0=1e30f,x1=-1e30f,y1=-1e30f;int ahead=0;
            for(int c=0;c<3;++c){
                const auto &q=frame.vertices[b.first+k+c];const float w=m[3]*q.x+m[7]*q.y+m[11]*q.z+m[15];
                const float x=m[0]*q.x+m[4]*q.y+m[8]*q.z+m[12]-v.cx*w,y=m[1]*q.x+m[5]*q.y+m[9]*q.z+m[13]-v.cy*w;
                p[c][0]=x/v.fx;p[c][1]=-y/v.fy;p[c][2]=w;if(!(w>1))continue;
                ++ahead;x0=std::min(x0,x/w);x1=std::max(x1,x/w);y0=std::min(y0,y/w);y1=std::max(y1,y/w);
            }
            if(!ahead)continue;
            if(ahead<3){x0=y0=-1e30f;x1=y1=1e30f;}   // one reaching behind the eye
            float e[3],f[3];for(int c=0;c<3;++c){e[c]=p[1][c]-p[0][c];f[c]=p[2][c]-p[0][c];}
            Level t;cross(e,f,t.n);
            const float l=std::sqrt(dot(t.n,t.n));if(!(l>1e-3f))continue;
            const float up=t.n[1]<0?-l:l;for(auto &c:t.n)c/=up;
            if(t.n[1]<.35f || dot(t.n,p[0])>=0)continue;   // a wall, or a floor seen from below
            // The cells it covers, where no level surface found so far is nearer.
            const int left=int(std::ceil((std::max(x0,-hx)+hx)/dx-.5f)),right=int(std::floor((std::min(x1,hx)+hx)/dx-.5f));
            const int top=int(std::ceil((std::max(y0,-hy)+hy)/dy-.5f)),bottom=int(std::floor((std::min(y1,hy)+hy)/dy-.5f));
            float edge[3][3];for(int c=0;c<3;++c)cross(p[c],p[(c+1)%3],edge[c]);
            const float d=dot(t.n,p[0]);bool any=false;
            for(int y=std::max(top,0);y<=std::min(bottom,kRows-1);++y)for(int x=std::max(left,0);x<=std::min(right,kColumns-1);++x){
                const float r[3]={((x+.5f)*dx-hx)/v.fx,-((y+.5f)*dy-hy)/v.fy,1},a0=dot(edge[0],r),a1=dot(edge[1],r),a2=dot(edge[2],r);
                if(!(a0>=0 && a1>=0 && a2>=0) && !(a0<=0 && a1<=0 && a2<=0))continue;
                const float z=d/dot(t.n,r);auto &cell=cells[y*kColumns+x];
                if(z>1 && z<cell.z){cell.z=z;cell.level=int(levels.size());any=true;}
            }
            if(!any)continue;
            for(int c=0;c<3;++c)t.at[c]=(p[0][c]+p[1][c]+p[2][c])/3;
            t.area=0;t.batch=i;levels.push_back(t);
        }
    }
    for(const auto &c:cells)if(c.level>=0)levels[c.level].area+=dx*dy;
    std::erase_if(levels,[](const Level &t){return t.area<=0;});
    if(levels.empty())return std::nullopt;
    // The plane most of them lie in, of those of the largest ones (rubble, steps and slopes have the same textures).
    const auto larger=[](const Level &a,const Level &b){return a.area>b.area;};
    const size_t tried=std::min<size_t>(levels.size(),24);std::partial_sort(levels.begin(),levels.begin()+tried,levels.end(),larger);
    const auto in=[](const Level &t,const ReflectionPlane &p){return dot(t.n,p.n)>.999f && std::fabs(dot(p.n,t.at)-p.d)<1+t.at[2]*.001f;};
    ReflectionPlane best;float most=0,score=0;
    for(size_t i=0;i<tried;++i){
        const auto &t=levels[i];const ReflectionPlane p{{t.n[0],t.n[1],t.n[2]},dot(t.n,t.at)};float area=0;
        for(const auto &o:levels)if(in(o,p))area+=o.area;
        if(const float s=last && samePlane(p,*last)?area*1.5f:area;s>score){score=s;most=area;best=p;}
    }
    ReflectionPlane out;float n[3]={},d=0;
    for(const auto &t:levels)if(in(t,best))for(int c=0;c<3;++c)n[c]+=t.n[c]*t.area;
    const float l=std::sqrt(dot(n,n));if(!(l>0))return std::nullopt;
    for(int c=0;c<3;++c)out.n[c]=n[c]/l;
    for(const auto &t:levels)if(in(t,best))d+=dot(out.n,t.at)*t.area;
    if(surveyed && waters){
        float all=0;for(const auto &t:levels)all+=t.area;
        const auto &b=frame.batches[levels[0].batch];const auto &t=*b.texture;auto px=t.rgba;for(auto &c:px)c|=0xff000000u;
        static std::set<uint64_t> seen;const float share=100/(4*hx*hy);
        if(all*share>.5f && seen.insert(surveyed).second){
            std::fprintf(stderr,"[vp2s:water] %016llx %ux%u %.1f%% of %.1f%%, %zu triangles\n",(unsigned long long)surveyed,t.width,t.height,most*share,all*share,levels.size());
            bozo::render::writePng(std::format("{}/w{:016x}.png",surveyFolder(),surveyed),reinterpret_cast<const uint8_t *>(px.data()),t.width,t.height);}
    }
    if(const char *folder=surveyFolder();folder && !waters){
        static std::set<uint64_t> seen;std::unordered_map<uint64_t,std::pair<float,size_t>> shares;
        for(const auto &t:levels)if(in(t,best)){auto &share=shares[identityOf(frame.batches[t.batch])];share.first+=t.area/(4*hx*hy);share.second=t.batch;}
        for(const auto &[id,share]:shares)if(id && share.first>.03f && seen.insert(id).second){
            const auto &t=*frame.batches[share.second].texture;auto px=t.rgba;for(auto &c:px)c|=0xff000000u;
            std::fprintf(stderr,"[vp2s:floor] %016llx %ux%u %.0f%%\n",(unsigned long long)id,t.width,t.height,share.first*100);
            bozo::render::writePng(std::format("{}/{:016x}.png",folder,id),reinterpret_cast<const uint8_t *>(px.data()),t.width,t.height);}
    }
    out.d=d/most;return out;
}
static void surveyWaters(const Renderer::Frame &frame){
    static unsigned frames=0;if(++frames%16)return;
    std::optional<ReflectionView> view;std::set<uint64_t> ids;
    for(const auto &b:frame.batches){if(!view && sceneDraw(b))view=reflectionView(b.matrix,frame.screen);if(blendedDraw(b))ids.insert(identityOf(b));}
    ids.erase(0);
    if(view)for(const auto id:ids){surveyed=id;reflectionPlane(frame,frame.batches.size(),*view,[&](size_t i){return frame.batches[i].matrix;},nullptr,true);}
    surveyed=0;
}
ReflectionPoints reflectionPoints(const Renderer::Frame &frame){
    if(surveyFolder())surveyWaters(frame);
    ReflectionPoints points;const bool shaded=ambientOcclusion();if(!floorReflections() && !surveyFolder() && !shaded)return points;
    bool any=shaded;size_t end=0,scene=0,run=0,longRun=0,wet=0;
    for(;end<frame.batches.size();++end){
        const auto &b=frame.batches[end];const auto &m=b.material;
        if(m.fromFrame && m.target && scene)break;   // the frame's own image passes begin: the 3D is done
        if(!sceneDraw(b)){run=0;if(water(b))wet=end+1;continue;}
        any=any || reflective(b);scene=end+1;if(++run>=30)longRun=end+1;
    }
    // Effects (explosions, smoke, dust) write no depth: drawn before the reflection they would lie on the wall behind them
    // in it. A few models come after them, so the scene ends with its last long run of models.
    const size_t point=longRun?longRun:scene;
    if(any && scene)points.floor=point;   // the number of batches: after the last one
    if(wet && (floorReflections() || surveyFolder()))points.water=wet;   // over the water, under what is drawn after it
    return points;
}
// Many lakes have their reflection already: the PS2 draws the shore a second time, upside down below the water. Another one over
// it would show double. Such a lake has whole meshes below its plane whose every point is the image of one above with the same
// texture (measured in 24 maps: 660 to 2200 points of them where there is a reflection, at most 48 where there is none).
bool mirroredBelow(const std::vector<ReflectionPoint> &points,float reach){
    constexpr float kNear=8;struct Key {uint64_t texture;int x,y,z;bool operator==(const Key &) const=default;};
    struct Hash {size_t operator()(const Key &k) const {return size_t(k.texture^uint64_t(uint32_t(k.x))*0x9E3779B97F4A7C15ull^uint64_t(uint32_t(k.y))*0xC2B2AE3D27D4EB4Full^uint64_t(uint32_t(k.z))*0x165667B19E3779F9ull);}};
    const auto cell=[](float v){return int(std::floor(v/kNear));};
    std::unordered_set<Key,Hash> above;std::unordered_set<uint64_t> textures;
    const auto far=[&](const ReflectionPoint &p){return !(std::fabs(p.x)<reach && std::fabs(p.y)<reach && std::fabs(p.z)<reach);};
    for(const auto &p:points)if(p.y>2*kNear && !far(p)){above.insert({p.texture,cell(p.x),cell(p.y),cell(p.z)});textures.insert(p.texture);}
    size_t images=0;
    for(size_t i=0,end;i<points.size();i=end){
        size_t below=0,found=0;for(end=i;end<points.size() && points[end].mesh==points[i].mesh;++end){
            const auto &p=points[end];if(!(p.y<-2*kNear) || far(p))continue;
            ++below;if(!textures.contains(p.texture))continue;
            bool hit=false;for(int k=0;k<27 && !hit;++k)hit=above.contains({p.texture,cell(p.x)+k%3-1,cell(-p.y)+k/3%3-1,cell(p.z)+k/9-1});
            found+=hit;}
        if(below>=48 && found*10>=below*9)images+=below;
    }
    return images>=250;
}
namespace {
constexpr const char *kFullScreen="#version 330\nout vec2 uv;\nvoid main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);uv=p;gl_Position=vec4(p*2.0-1.0,0.0,1.0);}\n";
// The reflective floors' own triangles, so the rest of the same level (carpets, grass) stays as it is.
constexpr const char *kFloor=R"(#version 330
layout(location = 0) in vec3 aPos;
uniform vec4 uMatrix[4], uScreen; out float vW;
void main(){ vec4 c=uMatrix[0]*aPos.x+uMatrix[1]*aPos.y+uMatrix[2]*aPos.z+uMatrix[3]; vW=c.w; gl_Position=vec4((c.x-uScreen.x*c.w)/uScreen.z*2.0-c.w,c.w-(c.y-uScreen.y*c.w)/uScreen.w*2.0,0.0,c.w); }
)";
constexpr const char *kCommon=R"(#version 330
uniform sampler2D uColour, uDepth, uReflection;
uniform vec4 uView;   // fx, fy, a, b
uniform vec4 uSize;   // the screen in GS pixels, the depth range, the strength
uniform vec4 uPlane;
uniform vec4 uTexel;  // one texel of the reflection, the blur's direction
uniform float uReach; // how far a mirror ray goes
float viewW(vec2 u){ float z=(1.0-textureLod(uDepth,u,0.0).r)*uSize.z; return z<1.0?1e6:uView.z/max(z-uView.w,1.0); }
vec3 ray(vec2 u){ return vec3((u-0.5)*uSize.xy/uView.xy,1.0); }
vec2 toScreen(vec3 p){ return p.xy*uView.xy/(p.z*uSize.xy)+0.5; }
// The point the depth texel at u shows, at that texel's own place: a floor seen edge on is units deeper half a texel on.
vec3 seen(vec2 u){ vec2 s=vec2(textureSize(uDepth,0)); u=(floor(u*s)+0.5)/s; return ray(u)*viewW(u); }
float onFloor(vec2 u){ vec3 p=seen(u); return p.z<5e5&&abs(dot(uPlane.xyz,p)-uPlane.w)<1.5+p.z*0.002?1.0:0.0; }
float luma(vec2 u){ return dot(textureLod(uColour,u,0.0).rgb,vec3(0.3,0.59,0.11)); }
)";
// One mirror ray a pixel, walked in even steps on the screen (48, then halved to the crossing). Alpha: the distance it
// went, for the blur, times the floor's spread (a solid water: how much of an image there is); below 0: no reflective floor here. No random offsets: they would crawl as the camera moves.
constexpr const char *kTrace=R"(uniform vec4 uFloor; in float vW; out vec4 o;   // strength, spread, solid
void main(){
    vec2 uv=gl_FragCoord.xy*uTexel.xy; o=vec4(0.0,0.0,0.0,-1.0); float s=uReach/1200.0;
#ifdef WATER
    if(vW>viewW(uv))discard;   // behind something
#else
    if(onFloor(uv)<0.5)return;
#endif
    vec3 v=ray(uv),n=uPlane.xyz; float z=uPlane.w/dot(n,v); if(z<=0.0)return;
    vec3 P=v*z,R=reflect(normalize(v),n),O=P+n*0.6*s; o.a=uFloor.z>0.0?0.0:0.25*uFloor.y;
    float len=uReach; if(R.z<0.0)len=min(len,(O.z-20.0*s)/-R.z); if(len<=0.0)return;
    vec3 E=O+R*len; vec2 a=toScreen(O),d=toScreen(E)-a; float c=1.0;
    if(d.x>0.0)c=min(c,(1.0-a.x)/d.x); else if(d.x<0.0)c=min(c,-a.x/d.x);
    if(d.y>0.0)c=min(c,(1.0-a.y)/d.y); else if(d.y<0.0)c=min(c,-a.y/d.y);
    float ia=1.0/O.z,ib=1.0/E.z,last=0.0; const int N=48;
    for(int i=1;i<=N;++i){
        float t=c*float(i)/float(N),q=1.0/mix(ia,ib,t),before=1.0/mix(ia,ib,last),behind=q-viewW(a+d*t);
        if(behind>0.0&&behind<max(abs(q-before)*1.5,14.0*s)){
            float lo=last,hi=t; for(int k=0;k<5;++k){ float m=0.5*(lo+hi); if(1.0/mix(ia,ib,m)>viewW(a+d*m))hi=m; else lo=m; }
            vec2 h=a+d*hi;
#ifdef WATER
            float at=1.0/mix(ia,ib,hi); if(at-viewW(h)>abs(q-before)*0.1+at*0.003){ last=t; continue; }   // it went by behind an edge
#endif
            if(onFloor(h)<0.5){
                float far=length(ray(h)/mix(ia,ib,hi)-O); vec2 f=smoothstep(vec2(0.0),vec2(0.08),h)*smoothstep(vec2(0.0),vec2(0.08),1.0-h);
                float much=f.x*f.y*(1.0-smoothstep(700.0*s,uReach,far))*uFloor.x;
                o=vec4(textureLod(uColour,h,0.0).rgb*much,uFloor.z>0.0?much:far/uReach*uFloor.y); return; } }
        last=t; } }
)";
// Then every other level surface seen on that floor takes its part out: a carpet a hair above it, or on it exactly.
constexpr const char *kCover=R"(in float vW; out vec4 o;
void main(){
    vec2 uv=gl_FragCoord.xy*uTexel.xy; vec3 p=ray(uv)*vW,n=cross(dFdx(p),dFdy(p));
    if(abs(dot(n,uPlane.xyz))<0.97*length(n)||abs(dot(uPlane.xyz,seen(uv)-p))>0.3+vW*0.5*uSize.y/(uView.y*float(textureSize(uDepth,0).y)))discard;   // within a pixel of the frame
    o=vec4(0.0,0.0,0.0,-1.0); }
)";
constexpr const char *kBlur=R"(uniform float uSolid; in vec2 uv; out vec4 o;   // a solid water's one blur, else 0
void main(){
    vec4 c=textureLod(uReflection,uv,0.0); o=c; if(c.a<0.0)return;
    float z=uPlane.w/dot(uPlane.xyz,ray(uv)),r=clamp(0.030*(uSolid>0.0?uSolid:c.a)*uReach*uView.y/(z*uSize.y)/uTexel.y,0.6,12.0),w=0.0; vec4 s=vec4(0.0);
    for(int i=-5;i<=5;++i){ vec4 t=textureLod(uReflection,uv+uTexel.zw*uTexel.xy*(float(i)*r/5.0),0.0); float g=t.a<0.0?0.0:exp(-float(i*i)/9.0); s+=t*g; w+=g; }
    o=s/max(w,1e-4); }
)";
// Over the frame, premultiplied: the floor a little darker, then the reflection, stronger at grazing angles and bent by
// the texture's own relief.
constexpr const char *kApply=R"(in vec2 uv; out vec4 o;
// 0 where the floor gets no light at all (the game fades rooms to black): it must not shine there. The brightest of the floor around
// counts, so a black vein or tile in a lit floor still reflects.
float lit(vec2 u){
    float most=0.0;
    for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){ vec2 a=u+vec2(float(x)*0.006,float(y)*0.01); if(onFloor(a)>0.5){ vec3 c=textureLod(uColour,a,0.0).rgb; most=max(most,max(c.r,max(c.g,c.b))); } }
    return smoothstep(0.004,0.03,most); }
void main(){
    vec2 p=1.0/vec2(textureSize(uDepth,0));
    float m=uSize.w*0.25*(onFloor(uv+p*vec2(0.25,0.25))+onFloor(uv+p*vec2(-0.25,0.25))+onFloor(uv+p*vec2(0.25,-0.25))+onFloor(uv+p*vec2(-0.25,-0.25)));
    if(m<=0.0)discard;
    m*=lit(uv);
    vec2 g=vec2(luma(uv+vec2(p.x,0.0))-luma(uv-vec2(p.x,0.0)),luma(uv+vec2(0.0,p.y))-luma(uv-vec2(0.0,p.y)));
    vec2 q=(uv+g*0.012)/uTexel.xy-0.5,f=fract(q),b=(floor(q)+0.5)*uTexel.xy; vec3 s=vec3(0.0); float w=0.0;
    for(int i=0;i<4;++i){ vec2 e=vec2(float(i&1),float(i>>1)); vec4 t=textureLod(uReflection,b+e*uTexel.xy,0.0);
        float k=t.a<0.0?0.0:mix(1.0-f.x,f.x,e.x)*mix(1.0-f.y,f.y,e.y); s+=t.rgb*k; w+=k; }
    if(w<=0.0)discard;
    float grazing=pow(1.0-clamp(dot(-normalize(ray(uv)),uPlane.xyz),0.0,1.0),5.0),joint=mix(0.55,1.0,smoothstep(0.01,0.10,luma(uv)));
    m*=smoothstep(0.0,0.6,w); o=vec4(s/w*(0.36+0.20*grazing)*joint*m,0.05*m); }
)";
// Water: as the floor's, but its place comes from its plane (the depth there is the bed's), its relief from small waves fixed to
// the water, and it reflects more the flatter it is looked at. They stand still with the game: their time is the frame's.
constexpr const char *kWater=R"(uniform vec4 uAcross, uAlong, uWave; in vec2 uv; out vec4 o;   // the water's own axes; the time, the waves' height, solid
float plane(vec2 u){ return uPlane.w/dot(uPlane.xyz,ray(u)); }
float over(vec2 u){ float z=plane(u); return z>0.0&&z<viewW(u)?1.0:0.0; }
vec2 wave(vec2 q,vec2 k,float speed){ float a=dot(q,k)+uWave.x*speed,f=fwidth(dot(q,k)); return k/length(k)*cos(a)*(1.0-smoothstep(0.7,2.2,f)); }
void main(){
    vec2 p=1.0/vec2(textureSize(uDepth,0)); vec3 v=ray(uv)*plane(uv);
    vec2 q=vec2(dot(uAcross.xyz,v)+uAcross.w,dot(uAlong.xyz,v)+uAlong.w);
    vec2 g=wave(q,vec2(0.011,0.052),1.3)+wave(q,vec2(-0.023,0.037),-1.1)+0.7*wave(q,vec2(0.061,0.071),1.9)+0.6*wave(q,vec2(-0.083,0.049),-2.3);
    float m=uSize.w*0.25*(over(uv+p*vec2(0.25,0.25))+over(uv+p*vec2(-0.25,0.25))+over(uv+p*vec2(0.25,-0.25))+over(uv+p*vec2(-0.25,-0.25)));
    if(m<=0.0)discard;
    vec2 t=(uv+g*vec2(0.35,1.0)*uWave.y)/uTexel.xy-0.5,f=fract(t),b=(floor(t)+0.5)*uTexel.xy; vec3 s=vec3(0.0); float w=0.0,much=0.0;
    for(int i=0;i<4;++i){ vec2 e=vec2(float(i&1),float(i>>1)); vec4 c=textureLod(uReflection,b+e*uTexel.xy,0.0);
        float k=c.a<0.0?0.0:mix(1.0-f.x,f.x,e.x)*mix(1.0-f.y,f.y,e.y); s+=c.rgb*k; much+=c.a*k; w+=k; }
    if(w<=0.0)discard;
    float grazing=pow(1.0-clamp(dot(-normalize(ray(uv)),uPlane.xyz),0.0,1.0),2.0);
    s/=w; m*=smoothstep(0.0,0.6,w)*mix(0.30,0.95,grazing);
    o=vec4(s*m,m*(uWave.z>0.0?much/w:smoothstep(0.0,0.15,dot(s,vec3(0.3,0.59,0.11))))); }   // and hides its bed as much
)";
constexpr float kWaterReach=2500,kWaveHeight=.006f,kRippleThrow=7;   // in the water's own units; in heights of the picture
// Water with waves: drawn on its own mesh, for the edge it has at the shore. The image is a level water's, thrown aside by the slope
// at each point: a smooth surface (a cubic B-spline) through the mesh's heights, else the reflection would break at each triangle.
constexpr const char *kWaves=R"(uniform vec4 uAcross, uAlong, uWave, uGrid, uRipple; uniform sampler2D uHeights; in float vW; out vec4 o;   // uWave: the throw, the unit, a pixel; uGrid: the first point, the step, the strength; uRipple: the time, the ripples' throw
vec2 wave(vec2 q,vec2 k,float speed){ float a=dot(q,k)+uRipple.x*speed,f=fwidth(dot(q,k)); return k/length(k)*cos(a)*(1.0-smoothstep(0.7,2.2,f)); }
vec4 weights(float t){ float s=1.0-t; return vec4(s*s*s,4.0-6.0*t*t+3.0*t*t*t,4.0-6.0*s*s+3.0*s*s*s,t*t*t)/6.0; }
vec4 slopes(float t){ float s=1.0-t; return vec4(-0.5*s*s,1.5*t*t-2.0*t,-1.5*s*s+2.0*s,0.5*t*t); }
vec2 slope(vec2 q){
    vec2 g=(q-uGrid.xy)/uGrid.z,b=floor(g),f=g-b,r=vec2(0.0); ivec2 last=textureSize(uHeights,0)-1;
    vec4 wx=weights(f.x),wy=weights(f.y),dx=slopes(f.x),dy=slopes(f.y);
    for(int y=0;y<4;++y)for(int x=0;x<4;++x){ float h=texelFetch(uHeights,clamp(ivec2(b)+ivec2(x-1,y-1),ivec2(0),last),0).r; r+=h*vec2(dx[x]*wy[y],wx[x]*dy[y]); }
    return r/uGrid.z; }
void main(){
    vec2 uv=gl_FragCoord.xy*uWave.zw,p=1.0/vec2(textureSize(uDepth,0)); float m=0.0;
    for(int i=0;i<4;++i)m+=vW<viewW(uv+p*(vec2(float(i&1),float(i>>1))-0.5)*0.5)?0.25*uSize.w:0.0;
    if(m<=0.0)discard;
    vec3 v=ray(uv)*vW,across=uAcross.xyz*uWave.y,along=uAlong.xyz*uWave.y;
    // The game's waves are broad: alone they would bend the image like jelly. Small ripples riding on them break it up as water does.
    vec2 q=vec2(dot(uAcross.xyz,v)+uAcross.w,dot(uAlong.xyz,v)+uAlong.w),g=slope(q)*uWave.x,c=q+g*0.5;
    g+=uRipple.y*(wave(c,vec2(0.017,0.083),1.3)+wave(c,vec2(-0.041,0.067),-1.1)+0.7*wave(c,vec2(0.097,0.121),1.9)+0.6*wave(c,vec2(-0.139,0.091),-2.3)+0.5*wave(c,vec2(0.061,0.233),2.9));
    vec3 moved=v-(0.35*g.x*across+g.y*along)*uWave.y;
    vec2 to=moved.z>1.0?toScreen(moved)-toScreen(v):vec2(0.0); to*=min(1.0,0.12/max(length(to),1e-5));
    vec2 t=(uv+to)/uTexel.xy-0.5,f=fract(t),b=(floor(t)+0.5)*uTexel.xy; vec3 s=vec3(0.0); float w=0.0;
    for(int i=0;i<4;++i){ vec2 e=vec2(float(i&1),float(i>>1)); vec4 c=textureLod(uReflection,b+e*uTexel.xy,0.0);
        float k=c.a<0.0?0.0:mix(1.0-f.x,f.x,e.x)*mix(1.0-f.y,f.y,e.y); s+=c.rgb*k; w+=k; }
    if(w<=0.0)discard;
    float grazing=pow(1.0-clamp(dot(-normalize(v),uPlane.xyz),0.0,1.0),2.0);
    s/=w; m*=smoothstep(0.0,0.6,w)*mix(0.04,0.80,grazing);
    o=vec4(s*m,m*uGrid.w*0.7*smoothstep(0.0,0.15,dot(s,vec3(0.3,0.59,0.11)))); }
)";
struct Passes {
    gl::GLuint wavesApply=0,heights=0,trace=0,cover=0,blur=0,apply=0,waterTrace=0,waterApply=0,vao=0,halfColour=0,halfDepth=0,halfFbo=0,image[2]={},fbo[2]={};
    int w=0,h=0;bool failed=false;
};
gl::GLuint shaderProgram(const char *vertex,const std::string &fragment){
    const auto &g=gl::api();const auto id=g.CreateProgram();gl::GLint ok=0;
    for(const auto &[kind,text]:{std::pair{gl::kVertexShader,std::string(vertex)},std::pair{gl::kFragmentShader,fragment}}){
        const auto s=g.CreateShader(kind);const char *source=text.c_str();g.ShaderSource(s,1,&source,nullptr);g.CompileShader(s);
        g.GetShaderiv(s,gl::kCompileStatus,&ok);
        if(!ok){char log[1024]={};g.GetShaderInfoLog(s,sizeof log-1,nullptr,log);std::fprintf(stderr,"[vp2s:reflections] shader: %s\n",log);}
        g.AttachShader(id,s);g.DeleteShader(s);
    }
    g.LinkProgram(id);g.GetProgramiv(id,gl::kLinkStatus,&ok);
    if(!ok){g.DeleteProgram(id);return 0;}
    return id;
}
void image(gl::GLuint &t,int w,int h,gl::GLint format,gl::GLenum layout,gl::GLenum type,gl::GLint filter,const void *data=nullptr){
    const auto &g=gl::api();if(!t)g.GenTextures(1,&t);
    g.BindTexture(gl::kTexture2D,t);g.TexImage2D(gl::kTexture2D,0,format,w,h,0,layout,type,data);
    g.TexParameteri(gl::kTexture2D,gl::kTextureMinFilter,filter);g.TexParameteri(gl::kTexture2D,gl::kTextureMagFilter,filter);
    g.TexParameteri(gl::kTexture2D,gl::kTextureWrapS,gl::kClampToEdge);g.TexParameteri(gl::kTexture2D,gl::kTextureWrapT,gl::kClampToEdge);
}
// What the last batch left on is off for a pass of ours; the engine sets its own again afterwards (Renderer::setDrawInFrame). Each
// of its clears names its colour, which ours changes.
void plainState(){
    const auto &g=gl::api();
    for(const gl::GLenum c:{0x0BE2 /* blend */,0x0B71 /* depth test */,0x0C11 /* scissor */,0x0B44 /* cull face */,0x0B90 /* stencil test */})g.Disable(c);
    g.ColorMask(1,1,1,1);
}
}
// Whether the water in the picture has its reflection drawn by the game: looked at once a second, on a thread of its own, until it
// has (what is out of the picture is not drawn, so it may turn up as the camera moves). -1: not known yet.
static int gameReflects(const Renderer::Frame &frame,const ReflectionPlane &plane,const ReflectionView &v,const BatchMatrix &matrixOf,float unit,bool anew){
    using Clock=std::chrono::steady_clock;static std::future<bool> job;static int known=-1;static bool stale=false;static Clock::time_point asked;
    if(anew){known=-1;stale=job.valid();asked={};}
    if(job.valid() && job.wait_for(std::chrono::seconds(0))==std::future_status::ready){const bool found=job.get();
        if(kTraced)std::fprintf(stderr,"[vp2s:water] %s%s\n",found?"the game has mirrored it":"no reflection of the game's",stale?" (of the water before)":"");
        if(!stale)known=found;
        stale=false;}
    if(known==1 || job.valid() || Clock::now()-asked<std::chrono::seconds(1))return known;
    asked=Clock::now();std::vector<ReflectionPoint> points;points.reserve(frame.vertices.size());
    // The plane's own axes: heights over it, and two along it.
    float side[3]={plane.n[1],-plane.n[0],0},front[3];const float l=std::sqrt(dot(side,side));if(!(l>.01f))return known;
    for(auto &c:side)c/=l;
    cross(plane.n,side,front);
    for(size_t i=0;i<frame.batches.size();++i){
        const auto &b=frame.batches[i];const auto &m=b.material;if(m.target || !m.depthTest || !m.textured || m.fromFrame || m.lines)continue;
        const auto id=identityOf(b);const float *a=matrixOf(i);if(!id || !(a[3]*a[3]+a[7]*a[7]+a[11]*a[11]>1e-12f))continue;
        for(uint32_t k=0;k<b.count && size_t(b.first)+k<frame.vertices.size();++k){
            const auto &q=frame.vertices[b.first+k];const float w=a[3]*q.x+a[7]*q.y+a[11]*q.z+a[15];
            const float p[3]={(a[0]*q.x+a[4]*q.y+a[8]*q.z+a[12]-v.cx*w)/v.fx,-(a[1]*q.x+a[5]*q.y+a[9]*q.z+a[13]-v.cy*w)/v.fy,w};
            points.push_back({id,uint32_t(i),dot(side,p)/unit,(dot(plane.n,p)-plane.d)/unit,dot(front,p)/unit});}
    }
    job=std::async(std::launch::async,[points=std::move(points)]{return mirroredBelow(points,20000);});
    return known;
}
// The heights of a water with waves: the points of a square grid, in its own space (up is -y), for a texture.
struct WaveGrid {float x=0,z=0,step=0,level=0;int w=0,h=0;std::vector<float> heights;};
static bool waveGrid(const Renderer::Frame &frame,size_t point,WaveGrid &grid){
    float x0=1e30f,x1=-1e30f,z0=1e30f,z1=-1e30f,step=1e30f;double sum=0;size_t n=0;
    const auto each=[&](auto &&use){for(size_t i=0;i<point;++i)if(const auto &b=frame.batches[i];water(b))
        for(uint32_t k=0;k<b.count && size_t(b.first)+k<frame.vertices.size();++k)use(frame.vertices[b.first+k],k);};
    float px=0,pz=0;
    each([&](const bozo::render::Vertex &v,uint32_t k){x0=std::min(x0,v.x);x1=std::max(x1,v.x);z0=std::min(z0,v.z);z1=std::max(z1,v.z);sum+=v.y;++n;
        if(k%3)for(const float d:{std::fabs(v.x-px),std::fabs(v.z-pz)})if(d>1)step=std::min(step,d);
        px=v.x;pz=v.z;});
    if(n<3 || !(step<1e29f))return false;
    grid.w=int(std::lround((x1-x0)/step))+1;grid.h=int(std::lround((z1-z0)/step))+1;if(grid.w<2 || grid.h<2 || grid.w>512 || grid.h>512)return false;
    grid.x=x0;grid.z=z0;grid.step=step;grid.level=float(sum/double(n));grid.heights.assign(size_t(grid.w)*grid.h,-grid.level);
    each([&](const bozo::render::Vertex &v,uint32_t){grid.heights[size_t(std::lround((v.z-z0)/step))*grid.w+size_t(std::lround((v.x-x0)/step))]=-v.y;});
    return true;
}
// Ambient occlusion: how much of the room around it a point sees, from the picture's depth, at half its size. Units: the game's (a
// character is about 170 high). Beyond kAmbientFar nothing, and from a third of it on less and less: the fog is over it there.
constexpr float kAmbientRadius=60,kAmbientFar=6000;
constexpr const char *kAmbient=R"(uniform vec4 uAmbient; out vec4 o;   // radius, far; o: the light left, the distance
void main(){
    // The middle of a depth pixel: on the edge between two, rounding would take one or the other, in stripes.
    vec2 p=1.0/vec2(textureSize(uDepth,0)),uv=(floor(gl_FragCoord.xy)*2.0+0.5)*p; vec3 c=seen(uv); o=vec4(1.0,min(c.z,6e4),0.0,1.0);
    if(c.z>uAmbient.y)return;
    vec3 l=c-seen(uv-vec2(p.x,0.0)),r=seen(uv+vec2(p.x,0.0))-c,d=c-seen(uv-vec2(0.0,p.y)),u=seen(uv+vec2(0.0,p.y))-c;
    vec3 n=normalize(cross(abs(l.z)<abs(r.z)?l:r,abs(d.z)<abs(u.z)?d:u)); if(dot(n,c)>0.0)n=-n;
    vec2 reach=uAmbient.x*uView.xy/(c.z*uSize.xy); reach*=min(1.0,0.12/reach.y); float R=uAmbient.x;
    ivec2 at=ivec2(gl_FragCoord.xy)&3; int k=((at.x^at.y)&1)*8+(at.y&1)*4+(((at.x^at.y)>>1)&1)*2+((at.y>>1)&1);
    float turn=float(k)*0.3926991,sum=0.0; const int N=14;
    for(int i=0;i<N;++i){
        float t=(float(i)+0.25+float(k)/32.0)/float(N),a=float(i)*2.3999632+turn; vec3 v=seen(uv+vec2(cos(a),sin(a))*t*reach)-c; float q=dot(v,v);
        sum+=max(0.0,dot(n,v)/sqrt(q+1e-3)-0.32)*max(0.0,1.0-q/(R*R)); }
    o.r=pow(max(0.0,1.0-sum*3.4/float(N)),1.6); }
)";
constexpr const char *kAmbientBlur=R"(uniform vec4 uAmbient; in vec2 uv; out vec4 o;
void main(){
    // 1/z is even across a flat surface on the screen, however steeply it is seen: what leaves that line is another surface.
    vec2 e=uTexel.zw*uTexel.xy; vec4 c=textureLod(uReflection,uv,0.0); float z=1.0/c.g,l=z-1.0/textureLod(uReflection,uv-e,0.0).g,r=1.0/textureLod(uReflection,uv+e,0.0).g-z,step=abs(l)<abs(r)?l:r,s=0.0,w=0.0;
    for(int i=-3;i<=3;++i){ vec4 t=textureLod(uReflection,uv+e*float(i),0.0); float k=exp(-abs(1.0/t.g-z-step*float(i))*c.g*c.g/(uAmbient.x*0.12+c.g*0.002)-float(i*i)*0.05); s+=t.r*k; w+=k; }
    o=vec4(s/w,c.g,0.0,1.0); }
)";
constexpr const char *kAmbientApply=R"(uniform vec4 uAmbient; in vec2 uv; out vec4 o;
void main(){
    float z=viewW(uv); if(z>uAmbient.y)discard;
    vec2 q=uv/uTexel.xy-0.5,f=fract(q),b=(floor(q)+0.5)*uTexel.xy; float s=0.0,w=0.0;
    for(int i=0;i<4;++i){ vec2 e=vec2(float(i&1),float(i>>1)); vec4 t=textureLod(uReflection,b+e*uTexel.xy,0.0);
        float k=(mix(1.0-f.x,f.x,e.x)*mix(1.0-f.y,f.y,e.y)+0.01)*exp(-abs(t.g-z)/(uAmbient.x*0.1+z*0.004))+1e-5; s+=t.r*k; w+=k; }
    float a=mix(1.0,s/w,(1.0-smoothstep(uAmbient.y*0.35,uAmbient.y,z))*(1.0-0.92*smoothstep(0.15,0.36,luma(uv))));   // light surfaces, and fog, light each other
    o=vec4(vec3(a),1.0); }
)";
// Whether a batch's own matrix is a turn and one scale: only then does it tell the camera's focal lengths.
static bool turnOnly(const float *m,const ReflectionView &v){
    float x[3],y[3],w[3];for(int i=0;i<3;++i){w[i]=m[i*4+3];x[i]=(m[i*4]-v.cx*w[i])/v.fx;y[i]=(m[i*4+1]-v.cy*w[i])/v.fy;}
    float c[3]={};for(int i=0;i<3;++i)c[i]=x[i]*x[i]+y[i]*y[i]+w[i]*w[i];   // the axes' own scales
    const float most=std::max({c[0],c[1],c[2]});return std::min({c[0],c[1],c[2]})>.99f*most && std::fabs(dot(x,y))+std::fabs(dot(x,w))+std::fabs(dot(y,w))<.01f*most;
}
static void drawAmbient(const Renderer::Frame &frame,size_t point,const BatchMatrix &matrixOf,unsigned source,unsigned target,int w,int h){
    struct {gl::GLuint shade=0,blur=0,apply=0,vao=0,depth=0,colour=0,depthFbo=0,image[2]={},fbo[2]={};int w=0,h=0;bool failed=false;} static p;
    if(p.failed || w<16 || h<16)return;
    // The camera most of the scene is drawn with: the sky's is often one of its own, and comes first.
    struct Seen {ReflectionView view;size_t points;};std::vector<Seen> cameras;
    for(size_t i=0;i<point;++i)if(const auto &b=frame.batches[i];sceneDraw(b)){const float *m=matrixOf(i);const auto v=reflectionView(m,frame.screen);if(!v || !turnOnly(m,*v))continue;
        const auto same=[&](const Seen &c){return std::fabs(c.view.fx-v->fx)<.01f*v->fx && std::fabs(c.view.a-v->a)<.01f*v->a;};
        const auto at=std::find_if(cameras.begin(),cameras.end(),same);
        if(at!=cameras.end())at->points+=b.count;else cameras.push_back({*v,b.count});}
    if(cameras.empty())return;
    const ReflectionView *view=&std::max_element(cameras.begin(),cameras.end(),[](const Seen &x,const Seen &y){return x.points<y.points;})->view;
    const auto &g=gl::api();plainState();const int by=h>1600?2:1,dw=w/by,dh=h/by,aw=dw/2,ah=dh/2;
    if(!p.shade){
        p.shade=shaderProgram(kFullScreen,std::string(kCommon)+kAmbient);p.blur=shaderProgram(kFullScreen,std::string(kCommon)+kAmbientBlur);p.apply=shaderProgram(kFullScreen,std::string(kCommon)+kAmbientApply);
        g.GenVertexArrays(1,&p.vao);g.GenFramebuffers(1,&p.depthFbo);g.GenFramebuffers(2,p.fbo);p.failed=!p.shade || !p.blur || !p.apply;}
    if(!p.failed && (p.w!=dw || p.h!=dh)){
        p.w=dw;p.h=dh;const auto complete=[&]{if(g.CheckFramebufferStatus(gl::kFramebuffer)!=gl::kFramebufferComplete)p.failed=true;};
        image(p.colour,dw,dh,gl::kRgba8,gl::kRgba,gl::kUnsignedByte,gl::kLinear);image(p.depth,dw,dh,gl::kDepth24Stencil8,gl::kDepthStencil,gl::kUnsignedInt248,gl::kNearest);
        g.BindFramebuffer(gl::kFramebuffer,p.depthFbo);g.FramebufferTexture2D(gl::kFramebuffer,gl::kColorAttachment0,gl::kTexture2D,p.colour,0);
        g.FramebufferTexture2D(gl::kFramebuffer,gl::kDepthStencilAttachment,gl::kTexture2D,p.depth,0);complete();
        for(int i=0;i<2;++i){image(p.image[i],aw,ah,0x881A /* RGBA16F */,gl::kRgba,gl::kFloat,gl::kNearest);
            g.BindFramebuffer(gl::kFramebuffer,p.fbo[i]);g.FramebufferTexture2D(gl::kFramebuffer,gl::kColorAttachment0,gl::kTexture2D,p.image[i],0);complete();}
    }
    if(p.failed){std::fprintf(stderr,"[vp2s:ambient] not drawn on this GPU\n");g.BindFramebuffer(gl::kFramebuffer,target);return;}
    g.DepthMask(gl::kTrue);g.BindFramebuffer(gl::kReadFramebuffer,source);g.BindFramebuffer(gl::kDrawFramebuffer,p.depthFbo);
    g.BlitFramebuffer(0,0,w,h,0,0,dw,dh,gl::kColorBufferBit,gl::kLinear);g.BlitFramebuffer(0,0,w,h,0,0,dw,dh,gl::kDepthBufferBit,gl::kNearest);g.DepthMask(gl::kFalse);g.BindVertexArray(p.vao);
    const auto pass=[&](gl::GLuint program,gl::GLuint to,int width,int height,gl::GLuint from,float dx,float dy){
        g.BindFramebuffer(gl::kFramebuffer,to);g.Viewport(0,0,width,height);g.UseProgram(program);
        g.ActiveTexture(gl::kTexture0);g.BindTexture(gl::kTexture2D,p.colour);g.ActiveTexture(gl::kTexture0+1);g.BindTexture(gl::kTexture2D,p.depth);g.ActiveTexture(gl::kTexture0+2);g.BindTexture(gl::kTexture2D,from);
        const auto at=[&](const char *name){return g.GetUniformLocation(program,name);};g.Uniform1i(at("uColour"),0);g.Uniform1i(at("uDepth"),1);g.Uniform1i(at("uReflection"),2);
        const float v[4]={view->fx,view->fy,view->a,view->b},s[4]={frame.screen.width,frame.screen.height,frame.screen.depthMax,1},t[4]={1.f/aw,1.f/ah,dx,dy},a[4]={kAmbientRadius,kAmbientFar,0,0};
        g.Uniform4fv(at("uView"),1,v);g.Uniform4fv(at("uSize"),1,s);g.Uniform4fv(at("uTexel"),1,t);g.Uniform4fv(at("uAmbient"),1,a);g.DrawArrays(gl::kTriangles,0,3);};
    pass(p.shade,p.fbo[0],aw,ah,0,0,0);pass(p.blur,p.fbo[1],aw,ah,p.image[0],1,0);pass(p.blur,p.fbo[0],aw,ah,p.image[1],0,1);
    g.Enable(gl::kBlend);g.BlendEquation(gl::kFuncAdd);g.BlendFuncSeparate(gl::kZero,0x0300 /* source colour */,gl::kZero,gl::kOne);
    pass(p.apply,target,w,h,p.image[0],0,0);
}
// vertices: the vertex array with the frame's points.
static void drawReflections(const Renderer::Frame &frame,size_t point,const BatchMatrix &matrixOf,gl::GLuint vertices,unsigned source,unsigned target,int w,int h,bool waters){
    if(!floorReflections() && !surveyFolder())return;
    static Passes p;if(p.failed || w<8 || h<8)return;
    std::optional<ReflectionView> view;const float *own=nullptr;const ReflectiveFloor *kind=nullptr;
    for(size_t i=0;i<point && !view;++i)if(waters?water(frame.batches[i]):reflective(frame.batches[i])){own=matrixOf(i);view=reflectionView(own,frame.screen);if(waters)kind=reflectiveWater(identityOf(frame.batches[i]));}
    if(!view)return;
    // Another floor than a moment ago (a storey up, a cut): its reflection comes in over a quarter of a second.
    using Clock=std::chrono::steady_clock;struct Shown {std::optional<ReflectionPlane> last;Clock::time_point seen,since;bool held=false;};
    static Shown shown[2];auto &[last,seen,since,held]=shown[waters];
    const auto now=Clock::now();if(now-seen>std::chrono::milliseconds(500))last.reset();
    float rows[3][4]={},unit=1;   // the water's own space to the view's: a turn and one scale
    if(waters){
        unit=std::sqrt(own[3]*own[3]+own[7]*own[7]+own[11]*own[11]);
        for(int i=0;i<4;++i){const float ow=own[i*4+3];rows[0][i]=(own[i*4]-view->cx*ow)/view->fx;rows[1][i]=-(own[i*4+1]-view->cy*ow)/view->fy;rows[2][i]=ow;}
    }
    static WaveGrid grid;const bool waves=kind && kind->waves>0;std::optional<ReflectionPlane> plane;
    if(!waves)plane=reflectionPlane(frame,point,*view,matrixOf,last?&*last:nullptr,waters);
    else if(waveGrid(frame,point,grid)){
        plane.emplace();for(int c=0;c<3;++c){plane->n[c]=-rows[c][1]/unit;plane->d-=rows[c][1]/unit*(rows[c][1]*grid.level+rows[c][3]);}
        if(plane->d>=0)return;   // seen from below
    }
    if(!plane || !floorReflections())return;
    const bool anew=!last || !samePlane(*plane,*last);
    if(!last)since={};else if(anew)since=now;
    last=plane;seen=now;float reach=1200,across[4]={},along[4]={},wave[4]={};
    if(waters){
        // x and z along it, out of the view: the matrix is a turn and one scale, so its inverse is its transpose.
        for(int i=0;i<3;++i){across[i]=rows[i][0]/(unit*unit);along[i]=rows[i][2]/(unit*unit);across[3]-=across[i]*rows[i][3];along[3]-=along[i]*rows[i][3];}
        reach=kWaterReach*unit;wave[0]=float(std::fmod(frame.time,6283.1853));wave[1]=kWaveHeight;wave[2]=kind->solid;
        if(gameReflects(frame,*plane,*view,matrixOf,unit,anew)!=0){held=true;return;}
        if(held){since=now;held=false;}
    }
    const float strength=std::min(1.f,std::chrono::duration<float>(now-since).count()*4);
    const auto &g=gl::api();plainState();const int w2=w/2,h2=h/2,w4=w/4,h4=h/4;
    if(!p.trace){
        p.trace=shaderProgram(kFloor,std::string(kCommon)+kTrace);p.cover=shaderProgram(kFloor,std::string(kCommon)+kCover);
        p.blur=shaderProgram(kFullScreen,std::string(kCommon)+kBlur);
        p.apply=shaderProgram(kFullScreen,std::string(kCommon)+kApply);
        p.waterTrace=shaderProgram(kFloor,std::string(kCommon)+"#define WATER\n"+kTrace);p.waterApply=shaderProgram(kFullScreen,std::string(kCommon)+kWater);
        p.wavesApply=shaderProgram(kFloor,std::string(kCommon)+kWaves);
        g.GenVertexArrays(1,&p.vao);g.GenFramebuffers(1,&p.halfFbo);g.GenFramebuffers(2,p.fbo);
        p.failed=!p.trace || !p.cover || !p.blur || !p.apply || !p.waterTrace || !p.waterApply || !p.wavesApply;
    }
    if(!p.failed && (p.w!=w2 || p.h!=h2)){
        p.w=w2;p.h=h2;
        const auto complete=[&]{if(g.CheckFramebufferStatus(gl::kFramebuffer)!=gl::kFramebufferComplete)p.failed=true;};
        image(p.halfColour,w2,h2,gl::kRgba8,gl::kRgba,gl::kUnsignedByte,gl::kLinear);
        image(p.halfDepth,w2,h2,gl::kDepth24Stencil8,gl::kDepthStencil,gl::kUnsignedInt248,gl::kNearest);
        g.BindFramebuffer(gl::kFramebuffer,p.halfFbo);
        g.FramebufferTexture2D(gl::kFramebuffer,gl::kColorAttachment0,gl::kTexture2D,p.halfColour,0);
        g.FramebufferTexture2D(gl::kFramebuffer,gl::kDepthStencilAttachment,gl::kTexture2D,p.halfDepth,0);complete();
        for(int i=0;i<2;++i){image(p.image[i],w4,h4,0x881A /* RGBA16F */,gl::kRgba,gl::kFloat,gl::kLinear);
            g.BindFramebuffer(gl::kFramebuffer,p.fbo[i]);g.FramebufferTexture2D(gl::kFramebuffer,gl::kColorAttachment0,gl::kTexture2D,p.image[i],0);complete();}
    }
    if(p.failed){std::fprintf(stderr,"[vp2s:reflections] not drawn on this GPU\n");g.BindFramebuffer(gl::kFramebuffer,target);return;}
    g.DepthMask(gl::kTrue);g.BindFramebuffer(gl::kReadFramebuffer,source);g.BindFramebuffer(gl::kDrawFramebuffer,p.halfFbo);
    g.BlitFramebuffer(0,0,w,h,0,0,w2,h2,gl::kColorBufferBit,gl::kLinear);
    g.BlitFramebuffer(0,0,w,h,0,0,w2,h2,gl::kDepthBufferBit,gl::kNearest);g.DepthMask(gl::kFalse);
    const auto bind=[&](int unit,gl::GLuint t){g.ActiveTexture(gl::kTexture0+unit);g.BindTexture(gl::kTexture2D,t);};
    bind(0,p.halfColour);bind(1,p.halfDepth);
    const auto pass=[&](gl::GLuint program,gl::GLuint to,int width,int height,gl::GLuint reflection,float dx,float dy){
        g.BindFramebuffer(gl::kFramebuffer,to);g.Viewport(0,0,width,height);bind(2,reflection);g.UseProgram(program);
        const auto at=[&](const char *name){return g.GetUniformLocation(program,name);};
        g.Uniform1i(at("uColour"),0);g.Uniform1i(at("uDepth"),1);g.Uniform1i(at("uReflection"),2);
        const float v[4]={view->fx,view->fy,view->a,view->b},s[4]={frame.screen.width,frame.screen.height,frame.screen.depthMax,strength};
        const float n[4]={plane->n[0],plane->n[1],plane->n[2],plane->d},t[4]={1.f/w4,1.f/h4,dx,dy};
        g.Uniform4fv(at("uView"),1,v);g.Uniform4fv(at("uSize"),1,s);g.Uniform4fv(at("uPlane"),1,n);g.Uniform4fv(at("uTexel"),1,t);g.Uniform1f(at("uReach"),reach);
    };
    const float screen[4]={frame.screen.originX,frame.screen.originY,frame.screen.width,frame.screen.height};
    g.BindVertexArray(vertices);
    for(const bool floor:{true,false}){
        if(waters && !floor)break;   // what lies on water is in front of it
        const auto program=waters?p.waterTrace:floor?p.trace:p.cover;pass(program,p.fbo[0],w4,h4,0,0,0);
        if(floor){g.ClearColor(0,0,0,-1);g.Clear(gl::kColorBufferBit);}
        g.Uniform4fv(g.GetUniformLocation(program,"uScreen"),1,screen);const auto matrix=g.GetUniformLocation(program,"uMatrix"),floors=g.GetUniformLocation(program,"uFloor");
        for(size_t i=0;i<point;++i)if(const auto &b=frame.batches[i];waters?water(b):sceneDraw(b) && reflective(b)==floor){
            if(floor){const auto id=identityOf(b);const auto *own=waters?reflectiveWater(id):reflectiveFloor(id);const float v[4]={own?own->strength:1.f,own?own->spread:1.f,waters && own?own->solid:0.f,0};g.Uniform4fv(floors,1,v);}
            g.Uniform4fv(matrix,4,matrixOf(i));g.DrawArrays(gl::kTriangles,gl::GLint(b.first),gl::GLsizei(b.count));}
    }
    g.BindVertexArray(p.vao);
    const float solid=waters && kind->solid>0?.25f*kind->spread:0.f;
    for(int i=0;i<2;++i){pass(p.blur,p.fbo[1-i],w4,h4,p.image[i],float(1-i),float(i));g.Uniform1f(g.GetUniformLocation(p.blur,"uSolid"),solid);g.DrawArrays(gl::kTriangles,0,3);}
    g.Enable(gl::kBlend);g.BlendEquation(gl::kFuncAdd);g.BlendFuncSeparate(gl::kOne,gl::kOneMinusSrcAlpha,gl::kZero,gl::kOne);
    const auto apply=waves?p.wavesApply:waters?p.waterApply:p.apply;
    const float ripple[4]={wave[0],kRippleThrow,0,0};
    if(waves){wave[0]=kind->waves;wave[1]=unit;wave[2]=1.f/w;wave[3]=1.f/h;}
    pass(apply,target,w,h,p.image[0],0,0);
    if(waters)for(const auto &[name,value]:{std::pair{"uAcross",across},std::pair{"uAlong",along},std::pair{"uWave",wave}})g.Uniform4fv(g.GetUniformLocation(apply,name),1,value);
    if(waves){
        const float at[4]={grid.x,grid.z,grid.step,kind->strength};g.Uniform4fv(g.GetUniformLocation(apply,"uRipple"),1,ripple);g.Uniform4fv(g.GetUniformLocation(apply,"uGrid"),1,at);g.Uniform4fv(g.GetUniformLocation(apply,"uScreen"),1,screen);
        g.Uniform1i(g.GetUniformLocation(apply,"uHeights"),3);g.ActiveTexture(gl::kTexture0+3);
        image(p.heights,grid.w,grid.h,0x822E /* R32F */,0x1903 /* RED */,gl::kFloat,gl::kNearest,grid.heights.data());
        g.BindVertexArray(vertices);const auto matrix=g.GetUniformLocation(apply,"uMatrix");
        for(size_t i=0;i<point;++i)if(const auto &b=frame.batches[i];water(b)){g.Uniform4fv(matrix,4,matrixOf(i));g.DrawArrays(gl::kTriangles,gl::GLint(b.first),gl::GLsizei(b.count));}
        return;}
    g.DrawArrays(gl::kTriangles,0,3);
}
void drawEffectsInFrames(Renderer &renderer){
    static ReflectionPoints at;   // the frame's being drawn: both are called on the present thread, one after the other
    renderer.setDrawInFrame(
        [](void *,const Renderer::Frame &frame,std::vector<size_t> &points){at=reflectionPoints(frame);for(const size_t p:{at.floor,at.water})if(p!=SIZE_MAX)points.push_back(p);},
        [](void *,const Renderer::FrameDrawing &d){
            const BatchMatrix matrixOf=[&d](size_t batch){return d.matrix(batch);};
            gl::GLint vertices=0;gl::api().GetIntegerv(0x85B5 /* vertex array binding */,&vertices);
            if(d.point==at.floor && ambientOcclusion())drawAmbient(d.frame,d.point,matrixOf,d.source,d.target,d.width,d.height);
            for(const bool water:{false,true})if(d.point==(water?at.water:at.floor))
                drawReflections(d.frame,d.point,matrixOf,gl::GLuint(vertices),d.source,d.target,d.width,d.height,water);
        },nullptr);
}
}
