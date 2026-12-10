// Languages from the player's other VP2 discs: see native_language.h.
#include "native_language.h"
#include "native_language_files.h"
#include "native_env.h"

#include "bozo/libs/cd.h"
#include "bozo/runtime.h"

#include <algorithm>
#include <cstdio>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <stdexcept>
#include <fstream>
#include <map>
#include <mutex>

namespace vp2s {
namespace {

constexpr uint32_t kTableOnDisc=0x200000,kTableBytes=0x9000,kFiles=0xC00;
constexpr uint32_t kTableInRam=0x1ca63c,kSizesInRam=0x3000;   // the decrypted table (sizes after the starts)
constexpr uint32_t kSectorMask=0xFFFFFF;

std::mutex chosenLock;
std::string chosen;

struct Added{std::vector<std::pair<uint32_t,uint32_t>> entries;bool failed=false;};   // per voice bank: (sector, sectors)

bool readWord(Runtime *rt,uint32_t at,uint32_t &out){
    const auto *p=rt->memory.hostPointer(at,4);if(!p)return false;std::memcpy(&out,p,4);return true;}
bool writeWord(Runtime *rt,uint32_t at,uint32_t word){
    auto *p=rt->memory.hostPointer(at,4);if(!p)return false;std::memcpy(p,&word,4);return true;}

}

std::vector<std::pair<uint32_t,uint32_t>> readDiscFileTable(const std::string &image){
    std::ifstream in(image,std::ios::binary);std::vector<uint32_t> t(kTableBytes/4);
    if(!in.seekg(kTableOnDisc) || !in.read(reinterpret_cast<char*>(t.data()),kTableBytes))return {};
    // The XOR stream the boot code (0x11ec40) decrypts it with.
    constexpr uint32_t seed=0x49287491;uint32_t x=seed;
    for(uint32_t i=0;i<kFiles;++i){t[i]^=x;x^=x<<1;t[kFiles+i]^=x;const uint32_t y=~x^seed;t[2*kFiles+i]^=y;x=y^(y<<2)^seed;}
    std::vector<std::pair<uint32_t,uint32_t>> out(kFiles);
    for(uint32_t i=0;i<kFiles;++i)out[i]={t[i]&kSectorMask,t[kFiles+i]&kSectorMask};
    return out;
}

const std::vector<uint16_t> &voiceBankFiles(){
    static const std::vector<uint16_t> files=[]{std::vector<uint16_t> v;
        for(uint16_t f=685;f<=714;++f)v.push_back(f);
        for(uint16_t f=1482;f<=1566;++f)v.push_back(f);
        for(uint16_t f:{1582,1591,1592,1597,1598,1599,1600,1609,1613,1614,1615,1616,1617,1621,1639,1640,1641,1642,1645,1656,1662,1663,
                        1664,1666,1670,1702})v.push_back(f);
        return v;}();
    return files;
}

void setVoiceDisc(const std::string &image){std::lock_guard lock(chosenLock);chosen=image;}
std::string voiceDisc(){std::lock_guard lock(chosenLock);return chosen;}

namespace {
std::vector<LanguageDisc> found;
std::filesystem::path settingsFile;
std::string voiceCode="en",textCode="en";   // under chosenLock
void saveLanguageSettings(){
    if(settingsFile.empty())return;
    std::ofstream out(settingsFile);
    out<<"# VP2 languages from your other discs (put them next to the USA disc).\nvoices="<<voiceLanguage()<<"\ntext="<<textLanguage()<<"\n";
}
}

LanguageDisc identifyLanguageDisc(const std::filesystem::path &image){
    // SYSTEM.CNF lies in the first sectors of these discs: its BOOT2 line names the region's executable.
    static const std::pair<const char *,LanguageDisc> kDiscs[]={{"SLES_546.45",{"","fr","French"}},{"SLES_546.46",{"","de","German"}},
        {"SLES_546.47",{"","it","Italian"}},{"SLES_546.48",{"","es","Spanish"}},{"SLPM_664.19",{"","ja","Japanese"}}};
    std::ifstream in(image,std::ios::binary);std::string head(0x300000,'\0');
    if(!in.read(head.data(),std::streamsize(head.size())))return {};
    const auto boot=head.find("BOOT2");if(boot==std::string::npos)return {};
    const std::string line=head.substr(boot,48);
    for(const auto &[exe,disc]:kDiscs)if(line.find(exe)!=std::string::npos){LanguageDisc d=disc;d.path=image.string();d.executable=exe;return d;}
    return {};
}

void findLanguageDiscs(const std::vector<std::filesystem::path> &folders){
    found.clear();std::error_code error;
    for(const auto &folder:folders)for(const auto &entry:std::filesystem::directory_iterator(folder,error)){
        if(!entry.is_regular_file(error))continue;
        auto ext=entry.path().extension().string();for(auto &c:ext)c=char(std::tolower(static_cast<unsigned char>(c)));
        if(ext!=".iso")continue;
        auto disc=identifyLanguageDisc(entry.path());
        if(disc.code.empty() || languageDisc(disc.code))continue;
        std::fprintf(stderr,"[vp2s:language] %s disc: %s\n",disc.name.c_str(),disc.path.c_str());
        found.push_back(std::move(disc));
    }
}
const std::vector<LanguageDisc> &languageDiscs(){return found;}
const LanguageDisc *languageDisc(const std::string &code){
    for(const auto &d:found)if(d.code==code)return &d;
    return nullptr;
}

bool japaneseVoicesOffered(){return languageDisc("ja")!=nullptr;}
std::string voiceLanguage(){std::lock_guard lock(chosenLock);return voiceCode;}
void setVoiceLanguage(const std::string &code){
    const auto *disc=code=="ja"?languageDisc("ja"):nullptr;
    {std::lock_guard lock(chosenLock);voiceCode=disc?"ja":"en";chosen=disc?disc->path:std::string();}
    std::fprintf(stderr,"[vp2s:language] voices: %s\n",disc?"ja":"en");
    saveLanguageSettings();
}
bool textDiscKnown(const LanguageDisc &d){
    return std::any_of(std::begin(kLanguageTextFiles),std::end(kLanguageTextFiles),[&](const LanguageTextFiles &l){return d.executable==l.executable;});
}
std::vector<const LanguageDisc *> textLanguagesOffered(){
    std::vector<const LanguageDisc *> out;for(const auto &d:found)if(textDiscKnown(d))out.push_back(&d);
    return out;
}
std::string textLanguage(){std::lock_guard lock(chosenLock);return textCode;}
void setTextLanguage(const std::string &code){
    const auto *disc=code=="en"?nullptr:languageDisc(code);
    if(disc && !textDiscKnown(*disc))disc=nullptr;
    {std::lock_guard lock(chosenLock);textCode=disc?disc->code:"en";}
    std::fprintf(stderr,"[vp2s:language] text: %s (from the next start)\n",disc?disc->code.c_str():"en");
    saveLanguageSettings();
}
void loadLanguageSettings(const std::filesystem::path &file){
    std::ifstream in(file);std::string line,voices="en",text="en";
    const auto trim=[](std::string v){while(!v.empty() && (v.back()=='\r' || v.back()==' '))v.pop_back();return v;};
    while(std::getline(in,line)){if(line.rfind("voices=",0)==0)voices=trim(line.substr(7));
        else if(line.rfind("text=",0)==0)text=trim(line.substr(5));}
    settingsFile.clear();setVoiceLanguage(voices);setTextLanguage(text);settingsFile=file;   // applied, not written back
    // The text is laid from the start only (the system font is read at boot): the choice read now is this run's.
    if(const auto *disc=languageDisc(textLanguage()))setTextDisc(disc->path);
}

namespace {
// ---- Text: the other disc's own files, served from sectors past the USA image ----
constexpr uint32_t kVirtualBase=0x800000;   // the first sector of the served files (the table keeps 24 bits)
struct Piece{uint32_t from,length;uint64_t usaByte;};   // a chain identical on the USA disc: its USA identity
// anchors: (USA byte, other disc byte) pairs in the file, ascending: the chain starts and ends (paired in order when both
// files hold as many chains, else the identical ones), so a USA offset into the file maps onto the other disc's.
// patches: bytes laid over the other disc's file (a chain of the USA disc in the slot of the other disc's, or one rebuilt
// from both: tools/language_text_files.py). rebuilt: (virtual byte of a rebuilt chain, mask of its parts from the USA
// chain, the USA chain's byte), so those parts keep their USA identity.
struct Patch{uint32_t from;std::vector<uint8_t> bytes;};
struct Rebuilt{uint64_t chain;uint32_t mask;uint64_t usaChain;};
struct TextFile{uint16_t file;uint32_t lbn,sectors,addonLbn;std::vector<Piece> pieces;std::vector<std::pair<uint32_t,uint32_t>> anchors;
                std::vector<Patch> patches;bool usaBase=false;};   // usaBase: read from the USA disc (addonLbn is its LBN)
// A text block whose ids are laid out again in USA order (tools/language_text_files.py renumbered): the other disc's
// string count, and its blocks (USA id, other id, count; kRemoved: USA strings it lacks, else strings the USA lacks).
constexpr uint32_t kRemoved=0x8000;
struct IdBlock{uint32_t usaId,otherId,count;};
struct IdLayout{uint16_t chain,part,strings;std::vector<IdBlock> blocks;};
struct Renumber{uint64_t chain;uint32_t part;IdLayout layout;};
struct TextLayer{std::string path,usaPath;std::vector<TextFile> files;std::vector<Rebuilt> rebuilt;std::vector<Renumber> renumbered;bool failed=false;};
std::string chosenText;   // under chosenLock
std::map<std::string,TextLayer> textLayers;
TextLayer *activeText=nullptr;   // the game's thread only
std::string tableLaidFor;        // the text disc whose files the game's table holds now
std::ifstream textImage;std::string textImagePath;
std::ifstream usaTextImage;std::string usaTextImagePath;   // for the files served from the USA disc

std::vector<uint8_t> readFile(std::ifstream &in,std::pair<uint32_t,uint32_t> place){
    std::vector<uint8_t> bytes(size_t(place.second)*2048);
    if(!in.seekg(std::streamoff(place.first)*2048) || !in.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size())))return {};
    return bytes;
}
uint32_t u32(const std::vector<uint8_t> &b,size_t at){uint32_t v;std::memcpy(&v,b.data()+at,4);return v;}
// SLZ / SLE chains as tools/extract.py finds them: (start, end) of each whole chain.
std::vector<std::pair<uint32_t,uint32_t>> chains(const std::vector<uint8_t> &b){
    std::vector<std::pair<uint32_t,uint32_t>> out;
    const auto plausible=[&](size_t at){
        if(at+16>b.size() || b[at]!='S' || b[at+1]!='L' || (b[at+2]!='Z' && b[at+2]!='E') || b[at+3]>3)return false;
        const uint32_t comp=u32(b,at+4),decomp=u32(b,at+8),next=u32(b,at+12);
        if(!(comp>0 && comp<=(16u<<20) && decomp>0 && decomp<=(64u<<20)) || comp>decomp+64)return false;
        return !next || (16+comp<=next && next<=16+comp+4096);};
    for(size_t p=0;p+16<=b.size();){
        if(!plausible(p)){++p;continue;}
        size_t q=p;bool ok=true;
        while(true){const uint32_t comp=u32(b,q+4),next=u32(b,q+12);
            if(q+16+comp>b.size()){ok=false;break;}
            if(!next)break;
            q+=next;if(!plausible(q)){ok=false;break;}}
        if(!ok){++p;continue;}
        const size_t end=q+16+u32(b,q+4);out.push_back({uint32_t(p),uint32_t(end)});p=end;
    }
    return out;
}
uint64_t fnv(const uint8_t *p,size_t n){uint64_t h=0xcbf29ce484222325ull;for(size_t i=0;i<n;++i){h^=p[i];h*=0x100000001b3ull;}return h^n;}

// One chain's chunks: (start, 16 + compressed bytes) each; a chunk's next field is that rounded up to 4 (0 on the last).
std::vector<std::pair<uint32_t,uint32_t>> chunks(const std::vector<uint8_t> &b,uint32_t at){
    std::vector<std::pair<uint32_t,uint32_t>> out;
    for(uint32_t q=at;;){if(q+16>b.size())return {};
        const uint32_t comp=u32(b,q+4),next=u32(b,q+12);out.push_back({q,16+comp});
        if(q+16+comp>b.size())return {};
        if(!next)return out;
        q+=next;}
}
// A chain rebuilt from the other disc's chunks and, for the parts in mask, the USA chain's (empty: they do not pair).
std::vector<uint8_t> rebuildChain(const std::vector<uint8_t> &o,uint32_t oAt,const std::vector<uint8_t> &u,uint32_t uAt,uint32_t mask){
    const auto mine=chunks(o,oAt),theirs=chunks(u,uAt);
    if(mine.empty() || mine.size()!=theirs.size())return {};
    std::vector<uint8_t> out;
    for(size_t j=0;j<mine.size();++j){
        const bool usa=mask>>std::min<size_t>(j,15)&1;   // bit 15: every part from 15 on
        const auto &[src,len]=usa?theirs[j]:mine[j];const auto &b=usa?u:o;
        const size_t at=out.size();out.insert(out.end(),b.begin()+src,b.begin()+src+len);
        const uint32_t next=j+1<mine.size()?(len+3)&~3u:0;std::memcpy(out.data()+at+12,&next,4);
        out.resize(at+(next?next:len),0);
    }
    return out;
}
struct Swap{uint16_t chain,usaChain,mask;};   // the other disc's chain rank, the USA chain's that takes its place, its parts
struct TextEntry{uint16_t file;std::vector<Swap> swaps;std::vector<IdLayout> ids;};

bool buildText(TextLayer &layer,const std::vector<std::pair<uint32_t,uint32_t>> &usa,const std::string &usaImage,const std::vector<TextEntry> &files){
    const auto table=readDiscFileTable(layer.path);if(table.empty())return false;
    std::ifstream us(usaImage,std::ios::binary),other(layer.path,std::ios::binary);
    uint32_t next=kVirtualBase;size_t mapped=0,chainsSeen=0,swapped=0;
    for(const auto &entry:files){const uint16_t f=entry.file;
        if(f>=table.size() || !table[f].second || f>=usa.size())continue;
        const auto u=readFile(us,usa[f]);auto o=readFile(other,table[f]);
        if(o.empty() || u==o)continue;
        // The USA file with the other disc's text chains laid over its own (tools/language_text_files.py usa_based:
        // files whose chains the discs order differently, as French 1481 with the chapter titles): every other byte and
        // offset stays the USA disc's, so it keeps its identity but where the text lies.
        if(!entry.swaps.empty() && std::all_of(entry.swaps.begin(),entry.swaps.end(),[](const Swap &s){return s.mask==0xffff;})){
            const auto uc=chains(u),oc=chains(o);bool ok=true;
            TextFile t{f,next,usa[f].second,usa[f].first,{}};t.usaBase=true;
            for(const auto &[k,r,mask]:entry.swaps){
                if(k>=oc.size() || r>=uc.size() || oc[k].second-oc[k].first>uc[r].second-uc[r].first){ok=false;break;}
                std::vector<uint8_t> bytes(uc[r].second-uc[r].first,0);
                std::memcpy(bytes.data(),o.data()+oc[k].first,oc[k].second-oc[k].first);
                t.patches.push_back({uc[r].first,std::move(bytes)});
                for(const auto &a:entry.ids)if(a.chain==k)layer.renumbered.push_back({uint64_t(next)*2048+uc[r].first,a.part,a});}
            if(!ok){std::fprintf(stderr,"[vp2s:language] file %u: its text does not fit the USA file, kept English\n",unsigned(f));
                std::erase_if(layer.renumbered,[&](const Renumber &r){return r.chain>>11>=next;});continue;}
            std::sort(t.patches.begin(),t.patches.end(),[](const Patch &a,const Patch &b){return a.from<b.from;});
            const uint64_t base=uint64_t(usa[f].first)*2048,end=uint64_t(usa[f].second)*2048;uint64_t at=0;
            for(const auto &p:t.patches){if(p.from>at)t.pieces.push_back({uint32_t(at),uint32_t(p.from-at),base+at});at=p.from+p.bytes.size();}
            if(end>at)t.pieces.push_back({uint32_t(at),uint32_t(end-at),base+at});
            chainsSeen+=oc.size();mapped+=uc.size()-t.patches.size();
            t.anchors.push_back({0,0});
            next+=usa[f].second;++swapped;layer.files.push_back(std::move(t));continue;}
        TextFile t{f,next,table[f].second,table[f].first,{}};
        if(!entry.swaps.empty()){
            // The other disc's chains that are not text take the USA chain with the same parts (whole, or the parts in
            // the mask), laid in their slot so every offset in the file stays the other disc's.
            const auto uc=chains(u),oc=chains(o);bool ok=true;
            for(const auto &[k,r,mask]:entry.swaps){if(!ok)break;
                if(k>=oc.size() || r>=uc.size()){ok=false;break;}
                const uint32_t slot=(k+1<oc.size()?oc[k+1].first:uint32_t(o.size()))-oc[k].first;
                std::vector<uint8_t> bytes=mask?rebuildChain(o,oc[k].first,u,uc[r].first,mask)
                                              :std::vector<uint8_t>(u.begin()+uc[r].first,u.begin()+uc[r].second);
                if(bytes.empty() || bytes.size()>slot){ok=false;break;}
                if(mask)layer.rebuilt.push_back({uint64_t(next)*2048+oc[k].first,mask,uint64_t(usa[f].first)*2048+uc[r].first});
                t.patches.push_back({oc[k].first,std::move(bytes)});}
            if(!ok){std::fprintf(stderr,"[vp2s:language] file %u: its chains do not pair with the USA disc's, kept English\n",unsigned(f));
                std::erase_if(layer.rebuilt,[&](const Rebuilt &r){return r.chain>>11>=next;});continue;}
            for(const auto &p:t.patches)std::memcpy(o.data()+p.from,p.bytes.data(),p.bytes.size());
            ++swapped;
        }
        const auto uc=chains(u),oc=chains(o);
        for(const auto &a:entry.ids){
            if(o.size()>=8 && !std::memcmp(o.data(),"mcps2lib",8))layer.renumbered.push_back({uint64_t(next)*2048,a.part,a});
            else if(a.chain<oc.size())layer.renumbered.push_back({uint64_t(next)*2048+oc[a.chain].first,a.part,a});}
        next+=table[f].second;
        std::multimap<uint64_t,uint32_t> known;for(const auto &[a,e]:uc)known.emplace(fnv(u.data()+a,e-a),a);
        for(const auto &[a,e]:oc){++chainsSeen;
            const auto [lo,hi]=known.equal_range(fnv(o.data()+a,e-a));
            for(auto it=lo;it!=hi;++it)if(it->second+(e-a)<=u.size() && !std::memcmp(u.data()+it->second,o.data()+a,e-a)){
                t.pieces.push_back({a,e-a,uint64_t(usa[f].first)*2048+it->second});++mapped;break;}}
        t.anchors.push_back({0,0});
        // Chains paired by rank only where both discs order them alike (every identical chain at its own rank).
        bool ordered=uc.size()==oc.size();
        for(const auto &p:t.pieces){if(!ordered)break;
            const auto at=std::find_if(oc.begin(),oc.end(),[&](const auto &c){return c.first==p.from;});
            ordered=at!=oc.end() && uc[size_t(at-oc.begin())].first==uint32_t(p.usaByte-uint64_t(usa[f].first)*2048);}
        if(ordered)for(size_t i=0;i<uc.size();++i){t.anchors.push_back({uc[i].first,oc[i].first});t.anchors.push_back({uc[i].second,oc[i].second});}
        else for(const auto &p:t.pieces){const uint32_t at=uint32_t(p.usaByte-uint64_t(usa[f].first)*2048);
            t.anchors.push_back({at,p.from});t.anchors.push_back({at+p.length,p.from+p.length});}
        std::sort(t.anchors.begin(),t.anchors.end());
        layer.files.push_back(std::move(t));
    }
    std::fprintf(stderr,"[vp2s:language] text from %s: %zu files (%zu with USA chains laid in), %zu of %zu chains keep their USA identity\n",
                 layer.path.c_str(),layer.files.size(),swapped,mapped,chainsSeen);
    return !layer.files.empty();
}
}

void setTextDisc(const std::string &image){std::lock_guard lock(chosenLock);chosenText=image;}
std::string textDisc(){std::lock_guard lock(chosenLock);return chosenText;}

namespace {
// VP2S_TEXT_FILES=<n,n,...> (tests) replaces the lists of tools/language_text_files.py.
const std::vector<uint16_t> &testTextFiles(){
    static const std::vector<uint16_t> files=[]{std::vector<uint16_t> v;
        if(const char *list=std::getenv("VP2S_TEXT_FILES")){for(const char *p=list;*p;){char *e=nullptr;const long n=std::strtol(p,&e,10);
            if(e==p)break;if(n>0 && n<0xC00)v.push_back(uint16_t(n));p=*e?e+1:e;}}
        return v;}();
    return files;
}
}
namespace {
// native_language_files.h: per file, file, n, then n (chain rank, USA chain rank, part mask) triples.
std::vector<TextEntry> entries(const LanguageTextFiles &l){
    std::vector<TextEntry> out;
    for(uint32_t i=0;i+2<=l.count;){TextEntry e{l.files[i],{},{}};const uint32_t n=l.files[i+1];i+=2;
        for(uint32_t k=0;k<n && i+3<=l.count;++k,i+=3)e.swaps.push_back({l.files[i],l.files[i+1],l.files[i+2]});
        for(uint32_t k=0;k+5<=l.renumberedCount;){const uint32_t n=l.renumbered[k+4];
            if(l.renumbered[k]==e.file){IdLayout ids{l.renumbered[k+1],l.renumbered[k+2],l.renumbered[k+3],{}};
                for(uint32_t b=0;b<n && k+5+3*b+3<=l.renumberedCount;++b)
                    ids.blocks.push_back({l.renumbered[k+5+3*b],l.renumbered[k+6+3*b],l.renumbered[k+7+3*b]});
                e.ids.push_back(std::move(ids));}
            k+=5+3*n;}
        out.push_back(std::move(e));}
    return out;
}
std::vector<TextEntry> textEntries(const std::string &image){
    std::vector<TextEntry> out;
    if(!testTextFiles().empty()){for(const auto f:testTextFiles())out.push_back({f,{}});return out;}
    const auto disc=identifyLanguageDisc(image);
    for(const auto &l:kLanguageTextFiles)if(disc.executable==l.executable)return entries(l);
    return out;
}
}
// The files whose text the disc changes (its executable names its list).
std::vector<uint16_t> textFiles(const std::string &image){
    std::vector<uint16_t> v;for(const auto &e:textEntries(image))v.push_back(e.file);return v;
}
// Every file a text disc may lay: put back to the USA disc's when no text disc is chosen.
const std::vector<uint16_t> &anyTextFiles(){
    static const std::vector<uint16_t> files=[]{std::vector<uint16_t> v=testTextFiles();
        for(const auto &l:kLanguageTextFiles)for(const auto &e:entries(l))v.push_back(e.file);
        std::sort(v.begin(),v.end());v.erase(std::unique(v.begin(),v.end()),v.end());return v;}();
    return files;
}

namespace {
// A USA byte offset into a served file, on the other disc (past the last anchor at or before it, the bytes run alike).
uint32_t otherOffset(const TextFile &t,uint32_t usaOffset){
    auto it=std::upper_bound(t.anchors.begin(),t.anchors.end(),std::pair<uint32_t,uint32_t>{usaOffset,~0u});
    if(it==t.anchors.begin())return usaOffset;
    --it;return std::min<uint32_t>(it->second+(usaOffset-it->first),t.sectors*2048);
}
// Where a part starting at a USA offset starts on the other disc: parts start in the padding before their first chain,
// so they follow the next anchor (USA 0x1e8800 before the chain at 0x1e8970 is 0x1e9000 before 0x1e9170 in French
// file 1195), as the ends follow the last one.
uint32_t otherStart(const TextFile &t,uint32_t usaOffset){
    auto it=std::lower_bound(t.anchors.begin(),t.anchors.end(),std::pair<uint32_t,uint32_t>{usaOffset,0});
    if(it==t.anchors.end() || it->second<it->first-usaOffset)return otherOffset(t,usaOffset);
    return it->second-(it->first-usaOffset);
}
// The field overlay's (mod003) file list at 0x482800: 16-byte records {bytes to read, file - 1 (low 16 bits), kind,
// flags} after a 0x20-byte head; a record's flags low byte counts its parts in the table at 0x484e70 ({byte offset,
// bytes} into the same file, 8 bytes each, taken in record order). Both are USA file layouts (a file's leading part, or
// all of it, then its parts), and the game sizes its buffers and reads by them, so a served file whose text grew needs
// the other disc's: file 1195's MAP block ends at 0x1e8674 on the USA disc, 0x1e8828 on the French one, and its part at
// 0x5f2800 is at 0x5f3000 there. The overlay is recognised by its whole USA list and parts once; then every word of a
// served file still holding the USA value is given the other disc's, whenever the overlay is (re)loaded.
constexpr uint32_t kFieldList=0x482800,kFieldListBytes=0x2660,kFieldParts=0x2670,kFieldBytes=0x4288;
constexpr uint64_t kFieldHash=0x7fce2da57b26d3b3ull;
struct SizePatch{uint32_t at,usa,other;};
std::vector<SizePatch> sizePatches;const TextLayer *sizePatchesFor=nullptr;
}

void patchTextSizes(Runtime *rt){
    if(!activeText || !rt)return;
    auto *list=rt->memory.hostPointer(kFieldList,kFieldBytes);if(!list)return;
    uint32_t w=0,first=0;std::memcpy(&w,list,4);std::memcpy(&first,list+0x24,4);
    if(w!=0x486b50u || first!=0x1au)return;   // the field overlay's head and first record: it is not loaded
    if(sizePatchesFor!=activeText){
        if(fnv(list,kFieldBytes)!=kFieldHash)return;
        sizePatches.clear();
        uint32_t part=kFieldParts;
        for(uint32_t at=0x20;at+16<=kFieldListBytes;at+=16){
            uint32_t bytes=0,id=0,flags=0;std::memcpy(&bytes,list+at,4);std::memcpy(&id,list+at+4,4);std::memcpy(&flags,list+at+12,4);
            const uint32_t file=(id&0xffffu)+1,parts=flags&0xffu;
            for(const auto &t:activeText->files)if(t.file==file){
                if(const uint32_t other=otherOffset(t,bytes);other!=bytes)sizePatches.push_back({at,bytes,other});
                for(uint32_t k=0;k<parts && part+8*k+8<=kFieldBytes;++k){
                    uint32_t off=0,n=0;std::memcpy(&off,list+part+8*k,4);std::memcpy(&n,list+part+8*k+4,4);
                    const uint32_t from=otherStart(t,off)&~2047u,to=otherOffset(t,off+n);
                    if(from!=off)sizePatches.push_back({part+8*k,off,from});
                    if(to-from!=n)sizePatches.push_back({part+8*k+4,n,to-from});
                }
                break;}
            part+=8*parts;
        }
        sizePatchesFor=activeText;
        std::fprintf(stderr,"[vp2s:language] field file list: %zu offsets and byte counts follow the text disc\n",sizePatches.size());
    }
    for(const auto &p:sizePatches){std::memcpy(&w,list+p.at,4);if(w==p.usa)std::memcpy(list+p.at,&p.other,4);}
}

std::optional<uint64_t> languagePartChain(uint64_t chain,uint32_t part){
    if(!activeText || chain<uint64_t(kVirtualBase)*2048)return std::nullopt;
    for(const auto &r:activeText->rebuilt)if(r.chain==chain)return (r.mask>>std::min<uint32_t>(part,15)&1)?std::optional<uint64_t>(r.usaChain):std::nullopt;
    return std::nullopt;
}

bool languageOwnChain(uint64_t chain){return activeText && chain>=uint64_t(kVirtualBase)*2048;}

void renumberLanguageText(uint64_t chain,uint32_t part,uint8_t *bytes,size_t size){
    if(!activeText || !bytes || size<0x80 || std::memcmp(bytes,"mcps2lib",8))return;
    for(const auto &r:activeText->renumbered){
        if(r.chain!=chain || r.part!=part)continue;
        const IdLayout &l=r.layout;
        uint32_t base=0;std::memcpy(&base,bytes+0x28,4);if(base>size || base<0x80)return;
        // The (id, offset) table at 0x80: ids 1..n in order, the offsets ascending as the disc lays them. One that is
        // not (already laid out again, as a block restored from a state) is left alone.
        std::vector<uint32_t> offsets;
        for(uint32_t at=0x80;at+8<=base;at+=8){uint32_t id,off;std::memcpy(&id,bytes+at,4);std::memcpy(&off,bytes+at+4,4);
            if(!id && !off && !offsets.empty())break;
            if(id!=offsets.size()+1 || (!offsets.empty() && off<offsets.back()))return;
            offsets.push_back(off);}
        if(offsets.size()!=l.strings)return;
        // USA ids in order; a USA string the other disc lacks takes the next one there; its own extra strings go last.
        std::vector<uint32_t> order,extra;uint32_t o=1;
        for(const auto &b:l.blocks){
            while(order.size()+1<b.usaId && o<=offsets.size())order.push_back(offsets[o++-1]);
            if(order.size()+1!=b.usaId || o!=b.otherId)return;
            const uint32_t n=b.count&~kRemoved;
            if(b.count&kRemoved){for(uint32_t k=0;k<n;++k)order.push_back(offsets[std::min<size_t>(o,offsets.size())-1]);}
            else{if(o+n-1>offsets.size())return;for(uint32_t k=0;k<n;++k)extra.push_back(offsets[o++-1]);}}
        while(o<=offsets.size())order.push_back(offsets[o++-1]);
        order.insert(order.end(),extra.begin(),extra.end());
        if(0x80+8*order.size()>base)return;
        for(uint32_t k=0;k<order.size();++k){const uint32_t id=k+1;std::memcpy(bytes+0x80+8*k,&id,4);std::memcpy(bytes+0x80+8*k+4,&order[k],4);}
        if(0x80+8*order.size()+8<=base)std::memset(bytes+0x80+8*order.size(),0,8);
        if(static const bool trace=VP2S_ENV("VP2S_BOZO_TRACE_LANGUAGE")!=nullptr;trace)
            std::fprintf(stderr,"[vp2s:language] text %010llx part %u: %zu ids laid out in USA order (%zu blocks)\n",(unsigned long long)chain,part,order.size(),l.blocks.size());
        return;
    }
}

std::string runningTextLanguage(){
    static std::string path,code="en";
    const std::string now=textDisc();   // this run's text disc (laid at its first read)
    if(now!=path){path=now;code=now.empty()?"en":identifyLanguageDisc(now).code;if(code.empty())code="en";}
    return code;
}

bool textTablePending(){const auto want=textDisc();return !want.empty() && want!=tableLaidFor;}

std::optional<LanguageRead> languageRead(uint32_t lbn,uint32_t sectors){
    if(!activeText || lbn<kVirtualBase)return std::nullopt;
    for(const auto &t:activeText->files){
        if(lbn<t.lbn || lbn>=t.lbn+t.sectors)continue;
        if(textImagePath!=activeText->path){textImage=std::ifstream(activeText->path,std::ios::binary);textImagePath=activeText->path;}
        if(t.usaBase && usaTextImagePath!=activeText->usaPath){usaTextImage=std::ifstream(activeText->usaPath,std::ios::binary);usaTextImagePath=activeText->usaPath;}
        auto &image=t.usaBase?usaTextImage:textImage;
        if(static const bool trace=VP2S_ENV("VP2S_BOZO_TRACE_LANGUAGE")!=nullptr;trace)std::fprintf(stderr,"[vp2s:language] read file %u +%u sectors %u\n",t.file,lbn-t.lbn,sectors);
        LanguageRead r;r.bytes.assign(size_t(sectors)*2048,0);
        const uint32_t from=lbn-t.lbn,n=std::min(sectors,t.sectors-from);
        image.clear();
        if(!image.seekg(std::streamoff(t.addonLbn+from)*2048) || !image.read(reinterpret_cast<char*>(r.bytes.data()),std::streamsize(n)*2048))
            throw std::runtime_error("language disc read failed: "+(t.usaBase?activeText->usaPath:activeText->path));
        const uint64_t lo=uint64_t(from)*2048,hi=lo+uint64_t(n)*2048;
        for(const auto &p:t.patches){const uint64_t a=std::max<uint64_t>(lo,p.from),b=std::min<uint64_t>(hi,uint64_t(p.from)+p.bytes.size());
            if(a<b)std::memcpy(r.bytes.data()+(a-lo),p.bytes.data()+(a-p.from),size_t(b-a));}
        for(const auto &p:t.pieces){const uint64_t a=std::max<uint64_t>(lo,p.from),b=std::min<uint64_t>(hi,uint64_t(p.from)+p.length);
            if(a<b)r.pieces.push_back({uint32_t(a-lo),uint32_t(b-a),p.usaByte+(a-p.from)});}
        return r;
    }
    return std::nullopt;
}

bool applyLanguages(Runtime *rt,bozo::libs::DiscImage &disc,const std::string &usaImage){
    static std::vector<std::pair<uint32_t,uint32_t>> usa;static bool usaRead=false;
    static std::map<std::string,Added> added;
    std::string want,wantText;{std::lock_guard lock(chosenLock);want=chosen;wantText=chosenText;}
    if(!rt || !disc.isOpen())return true;
    if(!usaRead){usaRead=true;usa=readDiscFileTable(usaImage);}
    if(usa.empty())return want.empty() && wantText.empty();
    const auto &voices=voiceBankFiles();
    Added *from=nullptr;
    if(!want.empty()){
        auto [it,fresh]=added.try_emplace(want);from=&it->second;
        if(fresh){
            const auto table=readDiscFileTable(want);std::ifstream in(want,std::ios::binary);
            for(const uint16_t f:voices){
                if(table.size()<=f || !table[f].second){from->failed=true;break;}
                const auto bytes=readFile(in,table[f]);if(bytes.empty()){from->failed=true;break;}
                from->entries.push_back({disc.addData(bytes),table[f].second});}
            if(from->failed)std::fprintf(stderr,"[vp2s:language] %s: not a VP2 disc with voice banks, the USA voices stay\n",want.c_str());
            else std::fprintf(stderr,"[vp2s:language] voices from %s: %zu banks added\n",want.c_str(),from->entries.size());
        }
        if(from->failed)from=nullptr;
    }
    activeText=nullptr;
    if(!wantText.empty()){
        auto [it,fresh]=textLayers.try_emplace(wantText);
        if(fresh){it->second.path=wantText;it->second.usaPath=usaImage;it->second.failed=!buildText(it->second,usa,usaImage,textEntries(wantText));}
        if(!it->second.failed)activeText=&it->second;
    }
    // The files laid here: the voice banks and every text file. Each entry where it should be now.
    std::map<uint16_t,std::pair<uint32_t,uint32_t>> place;
    for(size_t k=0;k<voices.size();++k)place[voices[k]]=from?from->entries[k]:usa[voices[k]];
    for(const uint16_t f:anyTextFiles())if(!place.contains(f))place[f]=usa[f];
    if(activeText)for(const auto &t:activeText->files)place[t.file]={t.lbn,t.sectors};
    // Only a table that is the game's: each entry the USA disc's own or past the image (laid here, or by a session before:
    // a save state made with other languages). Two passes: all or nothing.
    std::vector<std::pair<uint32_t,uint32_t>> now;now.reserve(place.size());
    for(const auto &[f,where]:place){
        uint32_t start,size;
        if(!readWord(rt,kTableInRam+4*f,start) || !readWord(rt,kTableInRam+kSizesInRam+4*f,size))return true;
        const bool known=((start&kSectorMask)==usa[f].first && (size&kSectorMask)==usa[f].second) || (start&kSectorMask)>=disc.sectors();
        if(!known)return true;
        now.push_back({start,size});
    }
    size_t k=0;
    for(const auto &[f,where]:place){
        const auto [start,size]=now[k++];
        if((start&kSectorMask)!=where.first)writeWord(rt,kTableInRam+4*f,(start&~kSectorMask)|where.first);
        if((size&kSectorMask)!=where.second)writeWord(rt,kTableInRam+kSizesInRam+4*f,(size&~kSectorMask)|where.second);
    }
    tableLaidFor=activeText?activeText->path:std::string();
    return (from || want.empty()) && (activeText || wantText.empty());
}

}

namespace vp2s {
// The event text's glyph lookup (mod001 2e90b0): codes below 0x65 draw from the system font (file 8, code - 1), codes
// from 0x65 from the event's own font (code - 0x65). The European discs' mcps 2.01 moved that split to the event font's
// header (+0x50: 0x12d, their system font holding 224 glyphs): the split is read there. The USA fonts all hold 0x65.
namespace {
uint32_t eventGlyphBase(Runtime *rt,uint32_t font){
    uint32_t base=0,first=0;
    if(!readWord(rt,font&0x1ffffff,base) || !base)return 0x65;
    const auto *head=rt->memory.hostPointer(base&0x1ffffff,0x54);
    if(!head || std::memcmp(head,"mcps2lib",8))return 0x65;
    std::memcpy(&first,head+0x50,4);
    return first>=0x65 && first<0x4000?first:0x65;
}
}
// The title menu's feather (module 2, file 3: the cursor beside NEW GAME / LOAD GAME / SETTINGS). The code places it
// at x 438 (411.45 when the settings byte's bit 4 is set: 438 - 26.55) for the USA words; the European modules put
// it left of their wider words: x 376 / 394 / 400 / 382, minus 12.6 / 16.65 / 18 / 13.95 (fr / de / it / es: read
// from each disc's module). With a text disc, the x the three stores write (+0x564 when shown, +0x56c as the slide's
// target) is that disc's (user 2026-12-10: "The feather is on the word though").
namespace {
struct FeatherSite{uint32_t pc,word;};
constexpr FeatherSite kFeatherSites[]={{0x3702a0,0xe4550564},{0x370780,0xe4750564},{0x370b8c,0xe595056c}};
std::optional<bool> featherInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    const auto *site=std::find_if(std::begin(kFeatherSites),std::end(kFeatherSites),[&](const FeatherSite &s){return s.pc==pc;});
    if(site==std::end(kFeatherSites))return std::nullopt;
    uint32_t word=0;if(!c || !rt || !readWord(rt,pc,word) || word!=site->word)return std::nullopt;   // another overlay in the slot
    struct Place{const char *code;float x,shift;};
    static constexpr Place kPlaces[]={{"fr",376.f,12.6f},{"de",394.f,16.65f},{"it",400.f,18.f},{"es",382.f,13.95f}};
    if(!activeText)return false;
    const std::string code=runningTextLanguage();
    for(const auto &p:kPlaces)if(code==p.code){
        if(c->f[21]==438.f)c->f[21]=p.x;
        else if(c->f[21]==438.f-26.55f)c->f[21]=p.x-p.shift;
        break;}
    return false;
}
}

std::optional<bool> nativeLanguageInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(auto feather=featherInstruction(c,rt,pc))return feather;
    if(pc!=0x2e90c0 && pc!=0x2e90d8)return std::nullopt;
    if(!c || !rt)throw std::runtime_error("native language site has no CPU record");
    const uint32_t base=eventGlyphBase(rt,c->r[3].uw[0]);
    const int32_t code=c->r[5].sw[0];
    if(pc==0x2e90c0)c->r[1].ud[0]=code<int32_t(base)?1:0;                 // slti at, a1, 0x65
    else c->r[7].ud[0]=uint64_t(int64_t(code-int32_t(base)));             // addiu a3, a3, -0x64 (a3 = a1 - 1)
    return true;
}
}
