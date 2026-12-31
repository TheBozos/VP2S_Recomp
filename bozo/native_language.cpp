// Languages from the player's other VP2 discs: see native_language.h.
#include "decomp/guest_bytes.h"
#include "native_language.h"
#include "native_cheats.h"
#include "native_widescreen.h"
#include "native_language_files.h"
#include "native_language_parts.h"
#include "native_paths.h"
#include "native_env.h"
#include "native_glyphs.h"

#include "bozo/libs/cd.h"
#include "bozo/runtime.h"

#include <algorithm>
#include <cstdio>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <stdexcept>
#include <array>
#include <string_view>
#include <set>
#include "native_fis_convert.h"
#include <fstream>
#include <sstream>
#include <future>
#include <map>
#include <mutex>

namespace vp2s {
namespace {

constexpr uint32_t kTableOnDisc=0x200000,kTableBytes=0x9000,kFiles=0xC00;
constexpr uint32_t kTableInRam=0x1ca63c,kSizesInRam=0x3000;   // the decrypted table (sizes after the starts)
constexpr uint32_t kSectorMask=0xFFFFFF;

std::mutex chosenLock;
std::string chosen;

// Battle voices (issue #25: Japanese voices chosen, the battles still spoke English). Files 2138..2589 are one bank per
// fighter and situation, read whole at the file table's place and size, as the event banks. The lines all fighters share
// lie in big banks (1779, 2590, 2592, 2837 and every other file from 2783 to 2829), whose tables of line starts (inverted
// words, 2592's plain; {byte offset, id} pairs from +8, the end last) are members 64..91 of the battle interface's inner
// pack (file 1781, member 5): the request 36e750 takes a line's start and size from the table in memory.
constexpr uint32_t kSharedVoiceSite=0x36e9cc;
constexpr uint16_t kFighterVoicesFirst=2138,kFighterVoicesLast=2589;
constexpr uint32_t kBattlePack=1781,kBattleMember=5,kSharedVoicesFirst=64,kSharedVoicesLast=91;
struct SharedLine{uint32_t usaStart,start,sectors;};   // sectors: in the USA file, and in the other disc's
using SharedVoices=std::map<uint32_t,std::vector<SharedLine>>;   // per file, by USA start
uint32_t sharedVoiceFile(uint32_t member){
    constexpr uint32_t kFirst[]={2592,1779,2590,2837};
    return member<kSharedVoicesFirst+4?kFirst[member-kSharedVoicesFirst]:2783+2*(member-kSharedVoicesFirst-4);}
// The voice disc laid after the USA one: its first sector there, its file table, the lines of the shared banks.
struct Added{uint32_t base=0;std::vector<std::pair<uint32_t,uint32_t>> table;SharedVoices shared;bool failed=false;};
const Added *activeVoices=nullptr;   // the game's thread only
std::vector<std::pair<uint32_t,uint32_t>> usaFiles;   // the USA file table (applyLanguages)

// Through guestBytes: the file table is a moved record (decomp/moved.h).
bool readWord(Runtime *rt,uint32_t at,uint32_t &out){
    const auto *p=vp2s::guestBytes(rt,at,4);if(!p)return false;std::memcpy(&out,p,4);return true;}
bool writeWord(Runtime *rt,uint32_t at,uint32_t word){
    auto *p=vp2s::guestBytes(rt,at,4);if(!p)return false;std::memcpy(p,&word,4);return true;}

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
std::vector<std::filesystem::path> namedDiscs;   // language.ini's disc= lines, written back as they were
void saveLanguageSettings(){
    if(settingsFile.empty())return;
    std::ofstream out(settingsFile);
    out<<"# VP2 languages from your other discs: next to the USA disc, in discs\\ here, or named by disc= lines (the launcher's\n"
         "# Languages tab writes them).\nvoices="<<voiceLanguage()<<"\ntext="<<textLanguage()<<"\n";
    for(const auto &d:namedDiscs)out<<"disc="<<d.string()<<"\n";
}
std::string trimmed(std::string v){while(!v.empty() && (v.back()=='\r' || v.back()==' '))v.pop_back();return v;}
}

namespace {
// Fan translations built over the USA disc (its boot file is the USA one): known by a list the launcher makes on the
// player's PC (tools/language_text_files.py --list: code=, name=, image=, size=, files=, ids= lines), kept in
// <user>/languages/*.txt. The image is the one named there, of the size named there.
struct BattleRun{uint32_t at;std::vector<uint8_t> usa,own;};
struct CodeWord{uint32_t pc,usa,own;};
struct FanList{LanguageDisc disc;uint64_t size=0;std::vector<uint16_t> files,ids;std::vector<BattleRun> battle;std::vector<CodeWord> code;};
// battle_code=: pc:usa:own words, ';' between them.
std::vector<CodeWord> codeWords(const std::string &text){
    std::vector<CodeWord> v;std::stringstream in(text);std::string item;
    while(std::getline(in,item,';')){const auto a=item.find(':'),b=item.find(':',a+1);if(a==std::string::npos || b==std::string::npos)continue;
        v.push_back({uint32_t(std::stoul(item.substr(0,a),nullptr,16)),uint32_t(std::stoul(item.substr(a+1,b-a-1),nullptr,16)),
                     uint32_t(std::stoul(item.substr(b+1),nullptr,16))});}
    return v;
}
std::vector<uint8_t> hexBytes(const std::string &h){
    std::vector<uint8_t> v;for(size_t i=0;i+1<h.size();i+=2)v.push_back(uint8_t(std::stoul(h.substr(i,2),nullptr,16)));return v;
}
// battle=: at:usa:own runs, ';' between them (tools/language_text_files.py battle_module_edits).
std::vector<BattleRun> battleRuns(const std::string &text){
    std::vector<BattleRun> v;std::stringstream in(text);std::string item;
    while(std::getline(in,item,';')){const auto a=item.find(':'),b=item.find(':',a+1);if(a==std::string::npos || b==std::string::npos)continue;
        BattleRun r{uint32_t(std::stoul(item.substr(0,a),nullptr,16)),hexBytes(item.substr(a+1,b-a-1)),hexBytes(item.substr(b+1))};
        if(!r.usa.empty() && r.usa.size()==r.own.size())v.push_back(std::move(r));}
    return v;
}
std::vector<FanList> fanLists;
std::vector<uint16_t> numbers(const std::string &text){
    std::vector<uint16_t> v;
    for(const char *p=text.c_str();*p;){char *e=nullptr;const unsigned long n=std::strtoul(p,&e,10);if(e==p)break;
        v.push_back(uint16_t(n));p=*e?e+1:e;}
    return v;
}
bool sameFile(const std::filesystem::path &a,const std::filesystem::path &b){
    std::error_code error;
    if(std::filesystem::equivalent(a,b,error))return true;
    return std::filesystem::absolute(a,error).lexically_normal()==std::filesystem::absolute(b,error).lexically_normal();
}
}

void loadFanTranslations(const std::filesystem::path &folder){
    fanLists.clear();std::error_code error;
    for(const auto &entry:std::filesystem::directory_iterator(folder,error)){
        if(!entry.is_regular_file(error) || entry.path().extension()!=".txt")continue;
        std::ifstream in(entry.path());std::string line;FanList l;
        while(std::getline(in,line)){
            while(!line.empty() && (line.back()=='\r' || line.back()==' '))line.pop_back();
            const auto eq=line.find('=');if(line.empty() || line[0]=='#' || eq==std::string::npos)continue;
            const std::string key=line.substr(0,eq),value=line.substr(eq+1);
            if(key=="code")l.disc.code=value;else if(key=="name")l.disc.name=value;else if(key=="image")l.disc.path=value;
            else if(key=="size")l.size=std::strtoull(value.c_str(),nullptr,10);
            else if(key=="files")l.files=numbers(value);else if(key=="ids")l.ids=numbers(value);
            else if(key=="battle")l.battle=battleRuns(value);else if(key=="battle_code")l.code=codeWords(value);}
        if(l.disc.code.empty() || l.disc.path.empty() || l.files.empty()){
            std::fprintf(stderr,"[vp2s:language] %s: not a translation list\n",entry.path().string().c_str());continue;}
        if(std::filesystem::file_size(l.disc.path,error)!=l.size || error){
            std::fprintf(stderr,"[vp2s:language] %s: the image it was made from is gone or changed (%s): run the launcher's "
                         "Languages tab again\n",entry.path().string().c_str(),l.disc.path.c_str());continue;}
        l.disc.executable="fan:"+l.disc.code;
        std::fprintf(stderr,"[vp2s:language] %s translation: %s (%zu files)\n",l.disc.name.c_str(),l.disc.path.c_str(),l.files.size());
        fanLists.push_back(std::move(l));
    }
}

LanguageDisc identifyLanguageDisc(const std::filesystem::path &image){
    for(const auto &l:fanLists)if(sameFile(image,l.disc.path))return l.disc;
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

std::vector<std::filesystem::path> languageDiscFiles(const std::filesystem::path &settings){
    std::ifstream in(settings);std::string line;std::vector<std::filesystem::path> files;
    while(std::getline(in,line))if(line.rfind("disc=",0)==0){
        const auto value=trimmed(line.substr(5));
        if(!value.empty())files.push_back(std::filesystem::path(value));}
    return files;
}

void findLanguageDiscs(const std::vector<std::filesystem::path> &folders,const std::vector<std::filesystem::path> &files){
    found.clear();namedDiscs=files;std::error_code error;
    // The images named one by one first: the player's own choice wins over one lying in a folder.
    for(const auto &file:files){
        if(!std::filesystem::is_regular_file(file,error)){std::fprintf(stderr,"[vp2s:language] no disc at %s\n",file.string().c_str());continue;}
        auto disc=identifyLanguageDisc(file);
        if(disc.code.empty() || languageDisc(disc.code))continue;
        std::fprintf(stderr,"[vp2s:language] %s disc: %s\n",disc.name.c_str(),disc.path.c_str());
        found.push_back(std::move(disc));
    }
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
    if(std::any_of(fanLists.begin(),fanLists.end(),[&](const FanList &l){return d.executable==l.disc.executable;}))return true;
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
    while(std::getline(in,line)){if(line.rfind("voices=",0)==0)voices=trimmed(line.substr(7));
        else if(line.rfind("text=",0)==0)text=trimmed(line.substr(5));}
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
                std::vector<Patch> patches;bool usaBase=false;    // usaBase: read from the USA disc (addonLbn is its LBN)
                PartLayout usaLayout,layout;};   // both discs' chains and block heads (field list parts: placeParts)
// A text block whose ids are laid out again in USA order (tools/language_text_files.py renumbered): the other disc's
// string count, and its blocks (USA id, other id, count; kRemoved: USA strings it lacks, else strings the USA lacks).
constexpr uint32_t kRemoved=0x8000;
struct IdBlock{uint32_t usaId,otherId,count;};
struct IdLayout{uint16_t chain,part,strings;std::vector<IdBlock> blocks;};
struct Renumber{uint64_t chain;uint32_t part;IdLayout layout;};
struct TextLayer{std::string path,usaPath;std::vector<TextFile> files;std::vector<Rebuilt> rebuilt;std::vector<Renumber> renumbered;
                 std::vector<uint64_t> mixed;std::vector<std::pair<uint32_t,uint32_t>> mixedPictures;bool failed=false;
                 std::map<std::pair<uint32_t,uint32_t>,std::vector<uint8_t>> ownPictures;   // MixedPack::ownPictures
                 std::map<uint64_t,std::vector<uint8_t>> longText;   // packInto: whole parts by their chain
                 std::vector<std::pair<uint32_t,uint32_t>> usaTable;};   // usaTable: the USA disc's files (LBN, bytes)
// mixed: USA chains a mixed pack lays with the other disc's pictures (mixedPictures: their keys, the only ones converted)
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
// A block of a map file starts on a sector with a head {0, entries, first entry's offset, 0, tag ...}: the same first
// 16 bytes on every disc.
PartLayout partLayout(const std::vector<uint8_t> &b,const std::vector<std::pair<uint32_t,uint32_t>> &chains){
    PartLayout l;l.bytes=uint32_t(b.size());l.chains=chains;
    for(uint32_t at=0;at+64<=b.size();at+=2048){
        std::array<uint32_t,16> w;std::memcpy(w.data(),b.data()+at,64);
        if(!w[0] && !w[3] && w[1] && w[1]<0x1000 && w[2] && w[2]<0x10000 && !(w[2]&15))l.heads.emplace(at,w);}
    return l;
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
// ---- Encrypted packs (tools/vp2_archives.py): the entry table and the member stream, keyed by one byte per disc ----
struct PackEntry{uint32_t offset,id;};   // offset bit 31: the member is encrypted
struct Pack{uint8_t key=0;std::vector<PackEntry> entries;std::vector<std::vector<uint8_t>> members;};   // members in the clear
struct PackStream{
    uint32_t a,v,p;
    explicit PackStream(uint8_t k):a((k^0xF3u)*0x2AB7Du+0x33Eu),v((k^0xC7u)*3u),p(a*129u+0x1CBCu){}
    // One word: sh and the subtrahend from v, the mask from a and the previous clear word.
    uint32_t decrypt(uint32_t x){const uint32_t sh=uint32_t(int32_t(v)>>16)&31,t=a<<sh;a+=0x718331u;
        const uint32_t o=(x^p^t)-uint32_t(int32_t(v)>>1);v=v*1056777u+0x40001u;p=o;return o;}
    uint32_t encrypt(uint32_t o){const uint32_t sh=uint32_t(int32_t(v)>>16)&31,t=a<<sh;a+=0x718331u;
        const uint32_t x=(o+uint32_t(int32_t(v)>>1))^p^t;v=v*1056777u+0x40001u;p=o;return x;}
    template<class F>void run(uint8_t *b,size_t n,F f){for(size_t i=0;i+4<=n;i+=4){uint32_t w;std::memcpy(&w,b+i,4);w=f(w);std::memcpy(b+i,&w,4);}}
};
uint32_t tableMask(uint32_t &a){a=a*2053u+0x3619u;return a;}
// The pack's table found by its terminator {end of the file, 0} (the first word does not decode on every pack: the
// battle's file 1781), offsets rising from the table's end; tried with each key.
std::optional<Pack> openPack(const std::vector<uint8_t> &d){
    for(uint32_t k=0;k<256;++k){
        uint32_t a=(k^0x5Eu)*29u;std::vector<uint32_t> w;
        for(size_t i=0;i<512 && 8+4*i+4<=d.size();++i){w.push_back(u32(d,8+4*i)^tableMask(a));
            if(!(i&1) || i<3 || w[i])continue;
            const uint32_t end=w[i-1]&0x7fffffff;
            if(end>d.size() || d.size()-end>4096)continue;
            const uint32_t words=uint32_t(i+1);bool ok=(w[2]&0x7fffffff)>=8+4*words;
            for(size_t j=4;j<i && ok;j+=2)ok=(w[j]&0x7fffffff)>(w[j-2]&0x7fffffff);
            if(!ok)break;
            Pack p;p.key=uint8_t(k);
            if((w[0]&0x7fffffff)!=8+4*words)w[0]=0x80000000u|(8+4*words);   // undecodable: encrypted, as the stream needs
            for(size_t j=0;j+1<=i;j+=2)p.entries.push_back({w[j],w[j+1]});
            PackStream s(p.key);
            for(size_t j=0;j+1<p.entries.size();++j){const uint32_t from=p.entries[j].offset&0x7fffffff,to=p.entries[j+1].offset&0x7fffffff;
                if(to<from || to>d.size())return std::nullopt;
                std::vector<uint8_t> m(d.begin()+from,d.begin()+to);
                if(p.entries[j].offset&0x80000000)s.run(m.data(),m.size(),[&](uint32_t x){return s.decrypt(x);});
                p.members.push_back(std::move(m));}
            return p;}
    }
    return std::nullopt;
}
// SLZ type 2 (tools/slz.py _type2): a flag bit per item, set: a literal byte; clear: two bytes, a copy of n + 3 bytes
// from 12-bit distance back, or (n = 15) a run of one byte.
std::vector<uint8_t> slzType2(const uint8_t *src,size_t n,size_t size){
    std::vector<uint8_t> out;out.reserve(size);size_t i=0;uint32_t bits=0,left=0;
    while(out.size()<size){
        if(!left){if(i>=n)return {};bits=src[i++];left=8;}
        const bool literal=bits&1;bits>>=1;--left;
        if(literal){if(i>=n)return {};out.push_back(src[i++]);continue;}
        if(i+1>=n)return {};
        const uint32_t b0=src[i],b1=src[i+1],dist=b0|(b1&0xf)<<8,count=b1>>4;
        if(count<0xf){if(!dist || dist>out.size())return {};for(uint32_t k=0;k<count+3;++k)out.push_back(out[out.size()-dist]);}
        else if(dist<0x100){if(i+2>=n)return {};out.insert(out.end(),dist+0x13,src[i+2]);++i;}
        else out.insert(out.end(),(dist>>8)+3,uint8_t(b0));
        i+=2;
    }
    out.resize(size);return out;
}
// A one-chunk chain's part (type 2 only), or empty.
std::vector<uint8_t> chainPart(const std::vector<uint8_t> &b,size_t at){
    if(at+16>b.size() || std::memcmp(b.data()+at,"SLZ",3) || b[at+3]!=2 || u32(b,at+12))return {};
    const uint32_t comp=u32(b,at+4),size=u32(b,at+8);if(at+16+comp>b.size())return {};
    return slzType2(b.data()+at+16,comp,size);
}
// The bytes as a type 2 chunk for the game's own decoder, parsed for the fewest bits (a literal 9, a copy of 3..17 bytes
// from up to 4095 back or a run of 4..18 17, a run of 19..274 25). The battle's memory holds file 1781 at the USA size
// or a little more: a literal chain (870 KB more) read past 32 MB, a greedy one (20 KB more) broke the heap.
std::vector<uint8_t> literalChain(const std::vector<uint8_t> &d){
    std::vector<uint8_t> out(16,0);std::memcpy(out.data(),"SLZ\x02",4);
    const size_t n=d.size();constexpr size_t kHash=1<<16,kTries=64;
    std::vector<int32_t> head(kHash,-1),prev(n,-1);
    const auto hash=[&](size_t i){return ((uint32_t(d[i])<<16|uint32_t(d[i+1])<<8|d[i+2])*2654435761u)>>16;};
    for(size_t i=0;i+3<=n;++i){const auto h=hash(i);prev[i]=head[h];head[h]=int32_t(i);}
    // From the end: the cheapest way to finish from each byte; len 1 a literal, dist 0 a run.
    std::vector<uint32_t> cost(n+1,0);std::vector<uint16_t> len(n,1),dist(n,0);std::vector<uint16_t> run(n+1,0);
    for(size_t i=n;i-->0;){
        run[i]=uint16_t(i+1<n && d[i]==d[i+1]?std::min<uint32_t>(run[i+1]+1,274):1);
        cost[i]=9+cost[i+1];len[i]=1;
        for(size_t l=4;l<=std::min<size_t>(274,run[i]);++l){const uint32_t c=(l<=18?17:25)+cost[i+l];if(c<cost[i]){cost[i]=c;len[i]=uint16_t(l);dist[i]=0;}}
        if(i+3>n)continue;
        size_t tries=0;
        for(int32_t c=prev[i];c>=0 && i-size_t(c)<=4095 && tries<kTries;c=prev[c],++tries){
            size_t m=0;while(m<17 && i+m<n && d[size_t(c)+m]==d[i+m])++m;
            for(size_t l=3;l<=m;++l){const uint32_t k=17+cost[i+l];if(k<cost[i]){cost[i]=k;len[i]=uint16_t(l);dist[i]=uint16_t(i-size_t(c));}}
            if(m==17 && i-size_t(c)<16)break;}
    }
    size_t flagAt=0;uint32_t items=8;
    for(size_t i=0;i<n;i+=len[i]){
        if(items==8){flagAt=out.size();out.push_back(0);items=0;}
        const size_t l=len[i];
        if(l==1){out[flagAt]|=uint8_t(1u<<items);out.push_back(d[i]);}
        else if(dist[i]){out.push_back(uint8_t(dist[i]));out.push_back(uint8_t((dist[i]>>8)|(l-3)<<4));}
        else if(l<=18){out.push_back(d[i]);out.push_back(uint8_t(0xf0|(l-3)));}
        else{out.push_back(uint8_t(l-0x13));out.push_back(0xf0);out.push_back(d[i]);}
        ++items;
    }
    const uint32_t comp=uint32_t(out.size()-16),size=uint32_t(d.size());std::memcpy(out.data()+4,&comp,4);std::memcpy(out.data()+8,&size,4);
    out.resize((out.size()+15)&~size_t(15),0);return out;
}
// A clear pack's (key byte 0) entries {offset, id}, the end last, or empty.
std::vector<PackEntry> clearPack(const std::vector<uint8_t> &b){
    if(b.size()<16 || std::memcmp(b.data(),"p@Ck",4) || b[5])return {};
    uint16_t count;std::memcpy(&count,b.data()+6,2);if(8+8*(size_t(count)+1)>b.size())return {};
    std::vector<PackEntry> e;
    for(size_t j=0;j<=count;++j){e.push_back({u32(b,8+8*j),u32(b,12+8*j)});
        if((e.back().offset&0x7fffffff)>b.size() || (j && (e.back().offset&0x7fffffff)<(e[j-1].offset&0x7fffffff)))return {};}
    return e;
}
size_t renumberBlock(const IdLayout &l,uint8_t *bytes,size_t size);
// The battle interface's text (file 1781, member 5): a clear pack whose first chain holds one clear pack, the text block
// among its members. The USA member with that inner pack taken from the USA chain and given the other disc's text block
// (its ids laid out in USA order, appended at the end, the table pointing at it) and its pictures of the same size in
// place, so every other member keeps its USA offset (native meshes and particle materials go by offset); laid as a
// chain of literals. `chains`: (offset in the new member, offset in the USA member) of its chains.
// The pictures in the taken member's chains after its first (which mixTextMember lays from both discs): those chains stay
// the USA disc's, so the game registers the USA pictures (battle interface: 6972756b:15a, PLAYER / TARGET / Direct
// Assault!), while the first chain's sprite tables now place the other disc's words (JOUEUR / CIBLE / Assaut éclair !
// on its 6972756b:164). Paired by place (chain, then order in it) with the same size, the other disc's picture is
// converted for the USA key: the native renderer draws it in place of the USA one.
void laterChainPictures(const std::vector<uint8_t> &um,const std::vector<uint8_t> &om,std::map<std::pair<uint32_t,uint32_t>,std::vector<uint8_t>> &out){
    const auto ue=clearPack(um),oe=clearPack(om);
    if(ue.size()!=oe.size())return;
    const auto pictures=[](const std::vector<uint8_t> &v){std::vector<std::pair<std::pair<uint32_t,uint32_t>,size_t>> list;
        for(size_t at=0;at+0x20<=v.size();at+=0x10)if(!std::memcmp(v.data()+at,"FIS",4)){
            uint32_t t,i;std::memcpy(&t,v.data()+at+0x14,4);std::memcpy(&i,v.data()+at+0x18,4);list.push_back({{t,i},at});}
        return list;};
    for(size_t k=1;k+1<ue.size();++k){
        const uint32_t a=ue[k].offset&0x7fffffff,b=oe[k].offset&0x7fffffff;
        if(a+4>um.size() || b+4>om.size() || std::memcmp(um.data()+a,"SLZ",3) || std::memcmp(om.data()+b,"SLZ",3))continue;
        const auto u=chainPart(um,a),o=chainPart(om,b);
        if(u==o)continue;
        const auto up=pictures(u),op=pictures(o);
        if(up.size()!=op.size())continue;
        for(size_t n=0;n<up.size();++n){
            auto mine=convertFisTexture(o.data()+op[n].second,o.size()-op[n].second);
            const auto usa=convertFisTexture(u.data()+up[n].second,u.size()-up[n].second);
            if(!mine || !usa || mine->size()!=usa->size() || std::memcmp(mine->data(),usa->data(),12) || *mine==*usa)continue;   // same width, height, format
            out.emplace(up[n].first,std::move(*mine));}
    }
}
// The battle text's label letters: "scale 1.1, glyph n" (8a 80, two floats, the glyph, 8b 80), one per letter of the
// italic alphabet the target cursor's label is spelled with. The USA block has 52 (A-Z, a-z) at ids 0x271d..0x2750,
// the French one 115 (the same 52 first, then accented letters) at 0x2685..0x26f7, so the USA code asked for ids the
// French block lacks and drew the lookup's fallback (2f1880 answers 0x357bb8, glyphs 1..11: "0123456789-" over the
// target). A run of USA ids the other block lacks takes, letter for letter, the other block's run of the same kind of
// string that the USA block lacks: that run's last table slots are given the USA ids, so the table (searched by id)
// stays in order and the same size.
void labelLetters(const uint8_t *usa,size_t usaSize,std::vector<uint8_t> &block){
    struct Table{uint32_t at=0,count=0,strings=0;};
    const auto table=[](const uint8_t *b,size_t size)->std::optional<Table>{
        if(size<0x80 || std::memcmp(b,"mcps2lib",8))return std::nullopt;
        Table t;std::memcpy(&t.at,b+0x24,4);std::memcpy(&t.strings,b+0x28,4);std::memcpy(&t.count,b+0x54,4);
        if(t.at<0x80 || t.strings>size || t.at+8ull*t.count>t.strings)return std::nullopt;
        return t;};
    const auto ut=table(usa,usaSize),ot=table(block.data(),block.size());
    if(!ut || !ot)return;
    const auto entry=[](const uint8_t *b,const Table &t,uint32_t k){std::array<uint32_t,2> e;std::memcpy(e.data(),b+t.at+8*k,8);return e;};
    const auto text=[](const uint8_t *b,size_t size,const Table &t,uint32_t off)->std::string_view{
        if(size_t(t.strings)+off>=size)return {};
        const char *s=reinterpret_cast<const char *>(b+t.strings+off);return {s,strnlen(s,size-t.strings-off)};};
    const auto frame=[](std::string_view s){return s.size()>=13 && s.substr(0,2)=="\x8a\x80" && s.substr(s.size()-2)=="\x8b\x80";};
    std::set<uint32_t> usaIds,otherIds;
    for(uint32_t k=0;k<ut->count;++k)usaIds.insert(entry(usa,*ut,k)[0]);
    for(uint32_t k=0;k<ot->count;++k)otherIds.insert(entry(block.data(),*ot,k)[0]);
    // The USA run: consecutive frame ids the other block lacks.
    std::vector<uint32_t> run;
    for(uint32_t k=0;k<ut->count;++k){const auto e=entry(usa,*ut,k);
        if(otherIds.contains(e[0]) || !frame(text(usa,usaSize,*ut,e[1])))continue;
        if(!run.empty() && e[0]!=run.back()+1)break;
        run.push_back(e[0]);}
    // The other run: consecutive table slots of frames the USA block lacks.
    uint32_t first=0,count=0;
    for(uint32_t k=0;k<ot->count;++k){const auto e=entry(block.data(),*ot,k);
        const bool mine=!usaIds.contains(e[0]) && frame(text(block.data(),block.size(),*ot,e[1]));
        if(mine){if(!count)first=k;++count;}else if(count)break;}
    const uint32_t m=uint32_t(run.size());
    if(m<2 || count<m)return;
    const uint32_t before=first+count-m;   // the slot before the ids given: under the run's first id; the one after: over its last
    if((before>0 && entry(block.data(),*ot,before-1)[0]>=run.front()) ||
       (first+count<ot->count && entry(block.data(),*ot,first+count)[0]<=run.back()))return;
    std::vector<uint32_t> offsets(count);
    for(uint32_t k=0;k<count;++k)offsets[k]=entry(block.data(),*ot,first+k)[1];
    for(uint32_t k=0;k<m;++k){
        const uint32_t e[2]={run[k],offsets[k]};
        std::memcpy(block.data()+ot->at+8*(before+k),e,8);}
    if(VP2S_ENV("VP2S_BOZO_TRACE_LANGUAGE"))
        std::fprintf(stderr,"[vp2s:language] battle text: label letters %x..%x taken from the other disc's %u\n",run.front(),run.back(),count);
}
// The part packed into `room` bytes at most: whole when it fits, else its first part only, zeros after it at its full size,
// and the part itself in `whole` (laid in memory once the game has decoded the chain: layLanguageText). Empty: no room.
std::vector<uint8_t> packInto(const std::vector<uint8_t> &part,size_t room,std::vector<uint8_t> &whole,size_t *lost=nullptr){
    auto packed=literalChain(part);const size_t full=packed.size();
    for(size_t keep=part.size();packed.size()>room;whole=part){
        const size_t less=std::max<size_t>(0x100,packed.size()-room);
        if(keep<less+0x100)return {};
        keep-=less;auto cut=part;std::fill(cut.begin()+std::ptrdiff_t(keep),cut.end(),uint8_t(0));packed=literalChain(cut);}
    if(lost)*lost=full-packed.size();
    return packed;
}
std::optional<std::vector<uint8_t>> mixTextMember(const std::vector<uint8_t> &um,const std::vector<uint8_t> &om,const IdLayout *ids,
                                                  std::vector<std::pair<uint32_t,uint32_t>> &chains,
                                                  std::vector<std::pair<uint32_t,uint32_t>> &pictures,std::vector<uint8_t> &whole,size_t &cut){
    const auto ue=clearPack(um),oe=clearPack(om);
    if(ue.size()<2 || ue.size()!=oe.size())return std::nullopt;
    const uint32_t c0=ue[0].offset&0x7fffffff,c1=ue[1].offset&0x7fffffff;
    auto inner=chainPart(um,c0);const auto other=chainPart(om,oe[0].offset&0x7fffffff);
    const auto ie=clearPack(inner),je=clearPack(other);
    if(ie.size()<2 || ie.size()!=je.size())return std::nullopt;
    bool text=false;
    for(size_t j=0;j+1<ie.size();++j){
        const uint32_t a=ie[j].offset&0x7fffffff,b=ie[j+1].offset&0x7fffffff,c=je[j].offset&0x7fffffff,d=je[j+1].offset&0x7fffffff;
        if(b-a==d-c && !std::memcmp(inner.data()+a,other.data()+c,b-a))continue;
        if(d-c>=0x80 && !std::memcmp(other.data()+c,"mcps2lib",8)){
            std::vector<uint8_t> block(other.begin()+c,other.begin()+d);
            if(ids && !renumberBlock(*ids,block.data(),block.size()))return std::nullopt;
            labelLetters(inner.data()+a,b-a,block);
            std::memset(inner.data()+a,0,b-a);   // the USA block's slot: no longer pointed at, zeros compress to little
            const uint32_t at=uint32_t((inner.size()+0x3f)&~size_t(0x3f));inner.resize(at,0);inner.insert(inner.end(),block.begin(),block.end());
            const uint32_t entry=at|(ie[j].offset&0x80000000);std::memcpy(inner.data()+8+8*j,&entry,4);text=true;}
        else if(b-a==d-c && d-c>=0x1c && !std::memcmp(other.data()+c,"FIS",4)){std::memcpy(inner.data()+a,other.data()+c,b-a);
            pictures.push_back({u32(other,c+0x14),u32(other,c+0x18)});}
        else if(d-c>=0x10 && !std::memcmp(other.data()+c,"DTT",4) && !std::memcmp(inner.data()+a,"DTT",4)){
            // A sprite table: where each word lies in the pictures taken above (French "GARDE BRISÉE / ACHARNEMENT"
            // lies elsewhere than "GUARD BREAK"; the USA table cut the French words). Laid after the pack as the
            // text block is.
            std::memset(inner.data()+a,0,b-a);
            const uint32_t at=uint32_t((inner.size()+0x3f)&~size_t(0x3f));inner.resize(at,0);inner.insert(inner.end(),other.begin()+c,other.begin()+d);
            const uint32_t entry=at|(ie[j].offset&0x80000000);std::memcpy(inner.data()+8+8*j,&entry,4);}
        else if(VP2S_ENV("VP2S_BOZO_TRACE_LANGUAGE"))
            std::fprintf(stderr,"[vp2s:language] battle member %zu differs, kept USA: %u bytes (other %u), %02x%02x%02x%02x / %02x%02x%02x%02x\n",j,b-a,d-c,
                         inner[a],inner[a+1],inner[a+2],inner[a+3],other[c],other[c+1],other[c+2],other[c+3]);
    }
    if(!text)return std::nullopt;
    // The battle's memory holds the file at the USA size or a sector more: the Japanese names' glyphs took 99 sectors more
    // and every battle broke the heap.
    const auto chain=packInto(inner,c1-c0+2048,whole,&cut);
    if(chain.empty() || (whole.empty() && chainPart(chain,0)!=inner)){std::fprintf(stderr,"[vp2s:language] battle text: the rebuilt chain does not decode back, kept English\n");return std::nullopt;}
    std::vector<uint8_t> out(um.begin(),um.begin()+c0);out.insert(out.end(),chain.begin(),chain.end());
    const int64_t shift=int64_t(out.size())-c1;
    out.insert(out.end(),um.begin()+c1,um.end());
    for(size_t j=1;j<ue.size();++j){const uint32_t e=uint32_t(int64_t(ue[j].offset&0x7fffffff)+shift)|(ue[j].offset&0x80000000);std::memcpy(out.data()+8+8*j,&e,4);}
    for(size_t j=0;j+1<ue.size();++j){const uint32_t at=ue[j].offset&0x7fffffff;
        if(at+4<=um.size() && !std::memcmp(um.data()+at,"SLZ",3))chains.push_back({uint32_t(int64_t(at)+(j?shift:0)),at});}
    return out;
}
// The USA pack with the members in `take` from the other disc's (a text member as mixTextMember lays it), encrypted
// again under the USA key and the USA header (the game's code and the members it keeps stay the USA disc's): the file,
// where the table ends and the first taken member starts (the bytes between are the USA file's own), and the chains of
// the taken members that keep a USA identity: (offset in the file, offset in the USA file).
struct MixedPack{std::vector<uint8_t> bytes,whole;uint32_t start=0,first=0,uncut=0;   // uncut: its sectors were nothing cut (packInto)
                 std::vector<std::pair<uint32_t,uint32_t>> chains,pictures;
                 std::map<std::pair<uint32_t,uint32_t>,std::vector<uint8_t>> ownPictures;};   // laterChainPictures
std::optional<MixedPack> mixPack(const std::vector<uint8_t> &u,const std::vector<uint8_t> &o,uint16_t take,const IdLayout *ids){
    const auto up=openPack(u),op=openPack(o);
    if(!up || !op || up->entries.size()!=op->entries.size())return std::nullopt;
    for(size_t j=0;j<up->entries.size();++j)if(up->entries[j].id!=op->entries[j].id)return std::nullopt;
    MixedPack r;std::vector<std::vector<uint8_t>> members=up->members;
    std::vector<uint32_t> words;uint32_t at=up->entries[0].offset&0x7fffffff;size_t cut=0;
    for(size_t j=0;j+1<up->entries.size();++j){
        if(take>>std::min<size_t>(j,15)&1){if(!r.first)r.first=at;
            std::vector<std::pair<uint32_t,uint32_t>> chains;
            if(auto m=mixTextMember(up->members[j],op->members[j],ids,chains,r.pictures,r.whole,cut)){members[j]=std::move(*m);
                laterChainPictures(up->members[j],op->members[j],r.ownPictures);
                for(const auto &[mine,usa]:chains)r.chains.push_back({at+mine,(up->entries[j].offset&0x7fffffff)+usa});}
            else members[j]=op->members[j];}
        words.push_back(at|(up->entries[j].offset&0x80000000));words.push_back(up->entries[j].id);
        at+=uint32_t(members[j].size());}
    words.push_back(at);words.push_back(0);
    std::vector<uint8_t> out(u.begin(),u.begin()+12);   // header and the first table word as the USA file has them
    uint32_t a=(up->key^0x5Eu)*29u;tableMask(a);
    for(size_t i=1;i<words.size();++i){const uint32_t x=words[i]^tableMask(a);out.insert(out.end(),reinterpret_cast<const uint8_t*>(&x),reinterpret_cast<const uint8_t*>(&x)+4);}
    r.start=up->entries[0].offset&0x7fffffff;
    if(out.size()>r.start)return std::nullopt;
    out.insert(out.end(),u.begin()+out.size(),u.begin()+r.start);
    PackStream s(up->key);
    for(size_t j=0;j+1<up->entries.size();++j){auto &m=members[j];
        if(up->entries[j].offset&0x80000000)s.run(m.data(),m.size(),[&](uint32_t x){return s.encrypt(x);});
        out.insert(out.end(),m.begin(),m.end());}
    r.uncut=uint32_t((out.size()+cut+2047)/2048);
    out.resize((out.size()+2047)&~size_t(2047),0);
    r.bytes=std::move(out);return r;
}
struct Swap{uint16_t chain,usaChain,mask;};   // the other disc's chain rank, the USA chain's that takes its place, its parts
constexpr uint16_t kWholeUsa=0xffff;   // a triple (kWholeUsa, kWholeUsa, 0xffff): the USA file as it is
constexpr uint16_t kPackMembers=0xfffe;   // a triple (kPackMembers, members, 0xffff): mixPack with those members
struct TextEntry{uint16_t file;std::vector<Swap> swaps;std::vector<IdLayout> ids;};

// A one-chunk text chain longer than its room in the USA file: packed tighter (Spanish files 24 and 25: 9 bytes over); if
// that is not enough (German: 422 over), its first part only, zeros after it at its full size, and the whole block in
// `whole`, laid in memory as soon as the game has decoded the chain (layLanguageText). Empty: neither fits.
std::vector<uint8_t> fitTextChain(const std::vector<uint8_t> &file,size_t at,size_t room,std::vector<uint8_t> &whole){
    auto part=chainPart(file,at);if(part.size()<0x80 || std::memcmp(part.data(),"mcps2lib",8))return {};
    return packInto(part,room,whole);
}
bool buildText(TextLayer &layer,const std::vector<std::pair<uint32_t,uint32_t>> &usa,const std::string &usaImage,const std::vector<TextEntry> &files){
    const auto table=readDiscFileTable(layer.path);if(table.empty())return false;
    std::ifstream us(usaImage,std::ios::binary),other(layer.path,std::ios::binary);
    uint32_t next=kVirtualBase;size_t mapped=0,chainsSeen=0,swapped=0;layer.usaTable=usa;
    for(const auto &entry:files){const uint16_t f=entry.file;
        if(f>=table.size() || !table[f].second || f>=usa.size())continue;
        const auto u=readFile(us,usa[f]);auto o=readFile(other,table[f]);
        const bool whole=entry.swaps.size()==1 && entry.swaps[0].chain==kWholeUsa,pack=entry.swaps.size()==1 && entry.swaps[0].chain==kPackMembers;
        if(u.empty() || o.empty() || (u==o && !whole))continue;
        // An encrypted pack whose text member differs (the battle interface, file 1781, with the enemy and skill
        // names): the USA pack with that member laid from both discs (mixPack). The bytes up to it keep their USA
        // identity; the trace says when it is laid.
        if(pack){
            const IdLayout *ids=nullptr;for(const auto &a:entry.ids)if(a.chain==kPackMembers)ids=&a;
            auto mixed=mixPack(u,o,entry.swaps[0].usaChain,ids);
            if(!mixed){std::fprintf(stderr,"[vp2s:language] file %u: its pack does not pair with the USA disc's, kept English\n",unsigned(f));continue;}
            TextFile t{f,next,uint32_t(mixed->bytes.size()/2048),usa[f].first,{}};t.usaBase=true;
            if(mixed->first>mixed->start)t.pieces.push_back({mixed->start,mixed->first-mixed->start,uint64_t(usa[f].first)*2048+mixed->start});
            // The taken member's chains keep their USA identity (all parts): the inner pack's members lie where the
            // USA's do, and the native assets of the USA chain hold for it.
            for(const auto &[mine,theirs]:mixed->chains)
                {layer.rebuilt.push_back({uint64_t(next)*2048+mine,0xffff,uint64_t(usa[f].first)*2048+theirs});layer.mixed.push_back(uint64_t(usa[f].first)*2048+theirs);}
            if(VP2S_ENV("VP2S_BOZO_TRACE_LANGUAGE"))std::fprintf(stderr,"[vp2s:language] file %u: the USA pack with the text and pictures of this disc (%zu chains, %u sectors, USA %u)\n",unsigned(f),mixed->chains.size(),t.sectors,usa[f].second);
            if(!mixed->whole.empty() && !mixed->chains.empty())   // its first chain, the text (mixTextMember)
                layer.longText[uint64_t(usa[f].first)*2048+mixed->chains.front().second]=std::move(mixed->whole);
            layer.mixedPictures.insert(layer.mixedPictures.end(),mixed->pictures.begin(),mixed->pictures.end());
            layer.ownPictures.merge(mixed->ownPictures);
            if(VP2S_ENV("VP2S_BOZO_TRACE_LANGUAGE"))for(const auto &[k,v]:layer.ownPictures)
                std::fprintf(stderr,"[vp2s:language] file %u: picture %08x:%x drawn from this disc\n",unsigned(f),k.first,k.second);
            t.patches.push_back({0,std::move(mixed->bytes)});t.anchors.push_back({0,0});
            next+=std::max(t.sectors,mixed->uncut);++swapped;layer.files.push_back(std::move(t));continue;}
        // The USA file with the other disc's text chains laid over its own (tools/language_text_files.py usa_based:
        // files whose chains the discs order differently, as French 1481 with the chapter titles): every other byte and
        // offset stays the USA disc's, so it keeps its identity but where the text lies.
        if(!entry.swaps.empty() && std::all_of(entry.swaps.begin(),entry.swaps.end(),[](const Swap &s){return s.mask==0xffff;})){
            const auto uc=chains(u),oc=chains(o);bool ok=true;
            TextFile t{f,next,usa[f].second,usa[f].first,{}};t.usaBase=true;
            for(const auto &[k,r,mask]:entry.swaps){
                // kWholeUsa: the USA file as it is, laid among the served files because the game reads it in one span
                // with the next one (battle file 1780 before the battle interface 1781).
                if(k==kWholeUsa)continue;
                if(k>=oc.size() || r>=uc.size()){ok=false;break;}
                const size_t room=uc[r].second-uc[r].first;std::vector<uint8_t> bytes(o.begin()+oc[k].first,o.begin()+oc[k].second);
                if(bytes.size()>room){std::vector<uint8_t> whole;bytes=fitTextChain(o,oc[k].first,room,whole);
                    if(bytes.empty()){ok=false;break;}
                    if(!whole.empty())layer.longText[uint64_t(next)*2048+uc[r].first]=std::move(whole);}
                bytes.resize(room,0);
                t.patches.push_back({uc[r].first,std::move(bytes)});
                for(const auto &a:entry.ids)if(a.chain==k)layer.renumbered.push_back({uint64_t(next)*2048+uc[r].first,a.part,a});}
            if(!ok){std::fprintf(stderr,"[vp2s:language] file %u: its text does not fit the USA file, kept English\n",unsigned(f));
                std::erase_if(layer.renumbered,[&](const Renumber &r){return r.chain>>11>=next;});
                std::erase_if(layer.longText,[&](const auto &t){return t.first>>11>=next;});continue;}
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
        // The executable's checksums: a map file ends (after its last chain) with a header (u16 count at +6) and
        // (CRC-32, length) records of the code from 0x100000, which a map script checks; a mismatch arms an endless loop
        // some 300 frames later (field module 0x422b50 -> 0x423940, the loop at 0x384010). The other disc's records
        // name its own executable: the USA records go in their place (Japanese Villnore, files 24/25, froze at frame 8372).
        if(!uc.empty() && !oc.empty()){
            const uint32_t ut=uc.back().second,ot=oc.back().second;
            const auto count=[](const std::vector<uint8_t> &b,uint32_t at)->uint32_t{
                if(at+8>b.size())return 0;uint16_t n;std::memcpy(&n,b.data()+at+6,2);
                return n>=1 && n<=8 && at+8+8u*n<=b.size()?n:0;};
            const uint32_t n=count(u,ut);
            if(n && count(o,ot)==n && std::memcmp(u.data()+ut,o.data()+ot,8+8*n)){
                bool lengths=true;   // records of the same code (lengths near the USA ones), not other data
                for(uint32_t i=0;i<n;++i){uint32_t a,b;std::memcpy(&a,u.data()+ut+12+8*i,4);std::memcpy(&b,o.data()+ot+12+8*i,4);
                    lengths=lengths && a>=0x10000 && a<0x200000 && b>=0x10000 && b<0x200000;}
                if(lengths){t.patches.push_back({ot,std::vector<uint8_t>(u.begin()+ut,u.begin()+ut+8+8*n)});
                    if(VP2S_ENV("VP2S_BOZO_TRACE_LANGUAGE"))std::fprintf(stderr,"[vp2s:language] file %u: the USA executable's %u checksums\n",unsigned(f),n);}}}
        for(const auto &a:entry.ids){
            if(o.size()>=8 && !std::memcmp(o.data(),"mcps2lib",8))layer.renumbered.push_back({uint64_t(next)*2048,a.part,a});
            else if(a.chain<oc.size())layer.renumbered.push_back({uint64_t(next)*2048+oc[a.chain].first,a.part,a});}
        next+=table[f].second;
        std::multimap<uint64_t,uint32_t> known;for(const auto &[a,e]:uc)known.emplace(fnv(u.data()+a,e-a),a);
        for(const auto &[a,e]:oc){++chainsSeen;
            const auto [lo,hi]=known.equal_range(fnv(o.data()+a,e-a));
            for(auto it=lo;it!=hi;++it)if(it->second+(e-a)<=u.size() && !std::memcmp(u.data()+it->second,o.data()+a,e-a)){
                t.pieces.push_back({a,e-a,uint64_t(usa[f].first)*2048+it->second});++mapped;break;}}
        t.usaLayout=partLayout(u,uc);t.layout=partLayout(o,oc);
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
    if(VP2S_ENV("VP2S_BOZO_TRACE_LANGUAGE"))
        for(const auto &r:layer.renumbered)std::fprintf(stderr,"[vp2s:language] text %010llx part %u: its ids to lay out\n",(unsigned long long)r.chain,r.part);
    return !layer.files.empty();
}
}

void setTextDisc(const std::string &image){std::lock_guard lock(chosenLock);chosenText=image;}
std::string textDisc(){std::lock_guard lock(chosenLock);return chosenText;}

namespace {
// VP2S_TEXT_FILES=<n,n,...> (tests) replaces the lists of tools/language_text_files.py; <n>u: the USA file as it is
// (kept 0x8000 here).
const std::vector<uint16_t> &testTextFiles(){
    static const std::vector<uint16_t> files=[]{std::vector<uint16_t> v;
        if(const char *list=std::getenv("VP2S_TEXT_FILES")){for(const char *p=list;*p;){char *e=nullptr;const long n=std::strtol(p,&e,10);
            if(e==p)break;const bool usa=*e=='u';if(usa)++e;
            if(n>0 && n<0xC00)v.push_back(uint16_t(n|(usa?0x8000:0)));p=*e?e+1:e;}}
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
// The files served since 0.1.24, by disc. They are laid after the others: a save state holds the places the files it has in
// memory were read from, and those of an earlier version must stay the same files' (a state of 0.1.23 with French text
// stopped at the next map load when these came in between). A file added to a list later goes at the end of its line here.
struct LaterFiles{const char *executable;std::vector<uint16_t> files;};
const std::vector<LaterFiles> kLaterFiles={
    {"SLES_546.45",{91,1275,1283,1299}},
    {"SLES_546.46",{24,25,29,43,91,868,869,1275,1283,1299,1480,1481}},
    {"SLES_546.47",{91,1275,1283,1299}},
    {"SLES_546.48",{24,25,91,868,869,1275,1283,1299,1480,1481}}};
std::vector<TextEntry> textEntries(const std::string &image){
    std::vector<TextEntry> out;
    for(const auto f:testTextFiles()){TextEntry e{uint16_t(f&0x7fff),{},{}};
        if(f&0x8000)e.swaps.push_back({kWholeUsa,kWholeUsa,0xffff});out.push_back(std::move(e));}
    if(!out.empty())return out;
    const auto disc=identifyLanguageDisc(image);
    for(const auto &l:kLanguageTextFiles)if(disc.executable==l.executable){out=entries(l);break;}
    for(const auto &l:kLaterFiles)if(disc.executable==l.executable){
        const auto rank=[&](const TextEntry &t){return std::find(l.files.begin(),l.files.end(),t.file)-l.files.begin();};   // the size: not one of them
        const auto later=std::stable_partition(out.begin(),out.end(),[&](const TextEntry &t){return rank(t)==std::ptrdiff_t(l.files.size());});
        std::sort(later,out.end(),[&](const TextEntry &a,const TextEntry &b){return rank(a)<rank(b);});}
    for(const auto &f:fanLists)if(disc.executable==f.disc.executable)
        out=entries({f.disc.executable.c_str(),f.files.data(),uint32_t(f.files.size()),f.ids.data(),uint32_t(f.ids.size())});
    // VP2S_TEXT_SKIP=<n,n,...> (tests): those files of the list stay the USA ones (bisects a fault to a file).
    if(const char *skip=std::getenv("VP2S_TEXT_SKIP"))
        for(const char *p=skip;*p;){char *e=nullptr;const long n=std::strtol(p,&e,10);if(e==p)break;
            std::erase_if(out,[&](const TextEntry &t){return t.file==n;});p=*e?e+1:e;}
    return out;
}
}
// The files whose text the disc changes (its executable names its list).
std::vector<uint16_t> textFiles(const std::string &image){
    std::vector<uint16_t> v;for(const auto &e:textEntries(image))v.push_back(e.file);return v;
}
// Every file a text disc may lay: put back to the USA disc's when no text disc is chosen.
const std::vector<uint16_t> &anyTextFiles(){
    static const std::vector<uint16_t> files=[]{std::vector<uint16_t> v;for(const auto f:testTextFiles())v.push_back(f&0x7fff);
        for(const auto &l:kLanguageTextFiles)for(const auto &e:entries(l))v.push_back(e.file);
        for(const auto &f:fanLists)
            for(const auto &e:entries({f.disc.executable.c_str(),f.files.data(),uint32_t(f.files.size()),f.ids.data(),uint32_t(f.ids.size())}))
                v.push_back(e.file);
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
std::vector<SizePatch> sizePatches;   // every word of a served file, those that stay the USA ones too
const TextLayer *sizePatchesFor=nullptr;
std::vector<uint8_t> usaFieldList;    // the list and parts as the USA overlay has them
// They from the overlay's image on the disk: a state made on the field may hold a list laid for the text already.
std::vector<uint8_t> fieldListFromImage(){
    std::ifstream in(std::filesystem::path(imagesRoot(""))/"mod003.elf",std::ios::binary);
    std::vector<uint8_t> elf((std::istreambuf_iterator<char>(in)),{});
    const auto word=[&](size_t at){uint32_t v=0;if(at+4<=elf.size())std::memcpy(&v,elf.data()+at,4);return v;};
    const uint32_t table=word(28),count=word(44)&0xffffu;
    for(uint32_t k=0;k<count;++k){const size_t h=size_t(table)+32*k;const uint32_t from=word(h+4),at=word(h+8),size=word(h+16);
        if(word(h)!=1 || at>kFieldList || uint64_t(at)+size<uint64_t(kFieldList)+kFieldBytes || uint64_t(from)+size>elf.size())continue;
        const auto *p=elf.data()+from+(kFieldList-at);
        if(fnv(p,kFieldBytes)==kFieldHash)return {p,p+kFieldBytes};}
    return {};
}
}

namespace {
// A fan translation's battle core module (mod028, 0x36d900) differs in its data: names, the target label, status labels
// and their table. The port runs the USA module's compiled code, so those bytes are laid in memory while the module is
// resident (its header and text size seen there), each where the USA bytes still stand.
void patchBattleModule(Runtime *rt){
    const FanList *fan=nullptr;
    for(const auto &f:fanLists)if(f.disc.path==activeText->path)fan=&f;
    if(!fan || fan->battle.empty())return;
    const auto *head=guestBytes(rt,0x36d900,0x40);if(!head)return;
    uint32_t load=0,text=0;std::memcpy(&load,head+8,4);std::memcpy(&text,head+12,4);
    if(load!=0x36d900u || text!=0x19e140u)return;
    for(const auto &r:fan->battle)if(auto *p=guestBytes(rt,r.at,uint32_t(r.usa.size())))
        if(std::memcmp(p,r.usa.data(),r.usa.size())==0)std::memcpy(p,r.own.data(),r.own.size());
}
}

void patchTextSizes(Runtime *rt){
    if(!activeText || !rt)return;
    patchBattleModule(rt);
    auto *list=guestBytes(rt,kFieldList,kFieldBytes);if(!list)return;
    uint32_t w=0,first=0;std::memcpy(&w,list,4);std::memcpy(&first,list+0x24,4);
    if(w!=0x486b50u || first!=0x1au)return;   // the field overlay's head and first record: it is not loaded
    if(sizePatchesFor!=activeText){
        if(usaFieldList.empty()){
            if(fnv(list,kFieldBytes)==kFieldHash)usaFieldList.assign(list,list+kFieldBytes);
            else{static bool tried=false;if(tried)return;tried=true;usaFieldList=fieldListFromImage();if(usaFieldList.empty())return;}}
        const auto *usa=usaFieldList.data();
        sizePatches.clear();
        uint32_t part=kFieldParts;
        for(uint32_t at=0x20;at+16<=kFieldListBytes;at+=16){
            uint32_t bytes=0,id=0,flags=0;std::memcpy(&bytes,usa+at,4);std::memcpy(&id,usa+at+4,4);std::memcpy(&flags,usa+at+12,4);
            const uint32_t file=(id&0xffffu)+1,parts=flags&0xffu;
            for(const auto &t:activeText->files)if(t.file==file){
                sizePatches.push_back({at,bytes,otherOffset(t,bytes)});
                std::vector<PartSpan> spans;std::vector<uint32_t> guess;
                for(uint32_t k=0;k<parts && part+8*k+8<=kFieldBytes;++k){
                    PartSpan s{};std::memcpy(&s.offset,usa+part+8*k,4);std::memcpy(&s.bytes,usa+part+8*k+4,4);
                    spans.push_back(s);guess.push_back(otherStart(t,s.offset)&~2047u);}
                const auto placed=t.usaBase?spans:placeParts(t.usaLayout,t.layout,spans,guess);   // usaBase: the USA file's own layout
                for(uint32_t k=0;k<placed.size();++k){
                    sizePatches.push_back({part+8*k,spans[k].offset,placed[k].offset});
                    sizePatches.push_back({part+8*k+4,spans[k].bytes,placed[k].bytes});
                }
                break;}
            part+=8*parts;
        }
        sizePatchesFor=activeText;
        std::fprintf(stderr,"[vp2s:language] field file list: %zu offsets and byte counts follow the text disc\n",
                     size_t(std::count_if(sizePatches.begin(),sizePatches.end(),[](const SizePatch &p){return p.usa!=p.other;})));
    }
    bool stale=false;
    for(const auto &p:sizePatches){std::memcpy(&w,list+p.at,4);if(w==p.other)continue;
        if(w==p.usa)std::memcpy(list+p.at,&p.other,4);else stale=true;}
    if(!stale)return;
    // Neither disc's value: a state made by a version that placed a part wrongly (before 0.1.15), or with another text
    // disc. Laid again once the rest of the list is the USA one (the overlay whole in memory).
    std::vector<uint8_t> laid(usaFieldList);for(const auto &p:sizePatches)std::memcpy(laid.data()+p.at,list+p.at,4);
    if(std::memcmp(laid.data(),list,kFieldBytes))return;
    for(const auto &p:sizePatches)std::memcpy(list+p.at,&p.other,4);
    std::fprintf(stderr,"[vp2s:language] field file list: laid again for the text disc\n");
}

std::optional<uint64_t> languagePartChain(uint64_t chain,uint32_t part){
    if(!activeText || chain<uint64_t(kVirtualBase)*2048)return std::nullopt;
    for(const auto &r:activeText->rebuilt)if(r.chain==chain)return (r.mask>>std::min<uint32_t>(part,15)&1)?std::optional<uint64_t>(r.usaChain):std::nullopt;
    return std::nullopt;
}

std::optional<uint64_t> languageUsaFileByte(uint64_t byte){
    if(!activeText || byte<uint64_t(kVirtualBase)*2048)return std::nullopt;
    for(const auto &t:activeText->files){const uint64_t begin=uint64_t(t.lbn)*2048;
        if(byte>=begin && byte<begin+uint64_t(t.sectors)*2048 && t.file<activeText->usaTable.size())
            return uint64_t(activeText->usaTable[t.file].first)*2048+(byte-begin);}
    return std::nullopt;
}
bool languageOwnChain(uint64_t chain){return activeText && chain>=uint64_t(kVirtualBase)*2048;}
bool languageMixedChain(uint64_t chain){return activeText && std::find(activeText->mixed.begin(),activeText->mixed.end(),chain)!=activeText->mixed.end();}
const std::vector<uint8_t> *languageOwnPicture(uint32_t tag,uint32_t index){
    if(!activeText)return nullptr;
    const auto it=activeText->ownPictures.find({tag,index});return it==activeText->ownPictures.end()?nullptr:&it->second;}
bool languageMixedPicture(uint32_t tag,uint32_t index){
    return activeText && std::find(activeText->mixedPictures.begin(),activeText->mixedPictures.end(),std::pair{tag,index})!=activeText->mixedPictures.end();}

namespace {
// One text block's ids laid out again (renumberLanguageText): the ids laid, or 0 when the block is not the one described.
size_t renumberBlock(const IdLayout &l,uint8_t *bytes,size_t size){
        if(size<0x80 || std::memcmp(bytes,"mcps2lib",8))return 0;
        uint32_t base=0;std::memcpy(&base,bytes+0x28,4);if(base>size || base<0x80)return 0;
        // The (id, offset) table at 0x80: ids 1..n in order, the offsets ascending as the disc lays them. One that is
        // not (already laid out again, as a block restored from a state) is left alone.
        std::vector<uint32_t> offsets;
        for(uint32_t at=0x80;at+8<=base;at+=8){uint32_t id,off;std::memcpy(&id,bytes+at,4);std::memcpy(&off,bytes+at+4,4);
            if(!id && !off && !offsets.empty())break;
            if(id!=offsets.size()+1 || (!offsets.empty() && off<offsets.back()))return 0;
            offsets.push_back(off);}
        if(offsets.size()!=l.strings)return 0;
        // USA ids in order; a USA string the other disc lacks takes the next one there; its own extra strings go last.
        std::vector<uint32_t> order,extra;uint32_t o=1;
        for(const auto &b:l.blocks){
            while(order.size()+1<b.usaId && o<=offsets.size())order.push_back(offsets[o++-1]);
            if(order.size()+1!=b.usaId || o!=b.otherId)return 0;
            const uint32_t n=b.count&~kRemoved;
            if(b.count&kRemoved){for(uint32_t k=0;k<n;++k)order.push_back(offsets[std::min<size_t>(o,offsets.size())-1]);}
            else{if(o+n-1>offsets.size())return 0;for(uint32_t k=0;k<n;++k)extra.push_back(offsets[o++-1]);}}
        while(o<=offsets.size())order.push_back(offsets[o++-1]);
        order.insert(order.end(),extra.begin(),extra.end());
        if(0x80+8*order.size()>base)return 0;
        for(uint32_t k=0;k<order.size();++k){const uint32_t id=k+1;std::memcpy(bytes+0x80+8*k,&id,4);std::memcpy(bytes+0x80+8*k+4,&order[k],4);}
        if(0x80+8*order.size()+8<=base)std::memset(bytes+0x80+8*order.size(),0,8);
        return order.size();
}
}
void layLanguageText(uint64_t chain,uint32_t part,uint8_t *bytes,size_t size){
    if(!activeText || !bytes || part)return;
    const auto whole=activeText->longText.find(chain);
    if(whole==activeText->longText.end() || size<whole->second.size())return;
    std::memcpy(bytes,whole->second.data(),whole->second.size());
    if(VP2S_ENV("VP2S_BOZO_TRACE_LANGUAGE"))std::fprintf(stderr,"[vp2s:language] text %010llx: laid whole, %zu bytes\n",(unsigned long long)chain,whole->second.size());
}
void renumberLanguageText(uint64_t chain,uint32_t part,uint8_t *bytes,size_t size){
    if(!activeText || !bytes || size<0x80)return;
    for(const auto &r:activeText->renumbered){
        if(r.chain!=chain || r.part!=part)continue;
        const size_t laid=renumberBlock(r.layout,bytes,size);
        if(VP2S_ENV("VP2S_BOZO_TRACE_LANGUAGE")){
            if(laid)std::fprintf(stderr,"[vp2s:language] text %010llx part %u: %zu ids laid out in USA order (%zu blocks)\n",(unsigned long long)chain,part,laid,r.layout.blocks.size());
            else std::fprintf(stderr,"[vp2s:language] text %010llx part %u: not the block described (%u strings), left as it is\n",(unsigned long long)chain,part,unsigned(r.layout.strings));}
        return;
    }
    if(!std::memcmp(bytes,"mcps2lib",8) && VP2S_ENV("VP2S_BOZO_TRACE_LANGUAGE"))
        std::fprintf(stderr,"[vp2s:language] text %010llx part %u: kept as the disc has it\n",(unsigned long long)chain,part);
}

namespace {
// The system font in RAM (file 8's block, glyph split 1, no strings): the USA one holds 95 glyphs, the European 224.
// The last place found is checked first; a state load moves nothing the scan does not find again.
bool usaSystemFontInRam(Runtime *rt){
    static uint32_t last=0;
    const auto usaFont=[&](uint32_t at)->int{   // 1 USA, 0 another system font, -1 none here
        const auto *h=guestBytes(rt,at,0x58);if(!h || std::memcmp(h,"mcps2lib",8))return -1;
        uint32_t glyphs,split,strings;std::memcpy(&glyphs,h+0x34,4);std::memcpy(&split,h+0x50,4);std::memcpy(&strings,h+0x54,4);
        if(split!=1 || strings!=0)return -1;
        return glyphs==95?1:0;};
    if(last)if(const int r=usaFont(last);r>=0)return r==1;
    int found=-1;
    guestSpans(rt,0x100000,0x2000000,[&](uint32_t address,const uint8_t *p,uint32_t n){
        for(uint32_t at=(16-address%16)%16;found<0 && at+0x58<=n;at+=16)
            if(p[at]=='m' && !std::memcmp(p+at,"mcps2lib",8))if(const int r=usaFont(address+at);r>=0){last=address+at;found=r;}});
    return found==1;
}
}
void fitTextToSystemFont(Runtime *rt,uint8_t *bytes,size_t size){
    if(!rt || !bytes || size<0x80 || std::memcmp(bytes,"mcps2lib",8))return;
    uint32_t base,split,total;std::memcpy(&total,bytes+0x20,4);std::memcpy(&base,bytes+0x28,4);std::memcpy(&split,bytes+0x50,4);
    if(split<=0x65 || base>=size)return;   // the European glyph split (0x12d): system font codes up to it
    if(!usaSystemFontInRam(rt))return;
    // A system font glyph past the USA's 95 is coded on two bytes (glyph + 1 >= 0x80: (code | 0x80, 1)). It becomes
    // the plain letter's code on two bytes too ((code | 0x80, 0): the same value), so no string moves.
    const size_t end=std::min<size_t>(size,total?total:size);size_t laid=0;
    for(size_t i=base;i+1<end;++i){
        if(bytes[i]<0x80 || bytes[i+1]!=1 || (i>base && bytes[i-1]>=0x80))continue;
        const uint32_t code=(bytes[i]&0x7fu)|0x80u;
        const uint32_t plain=plainLatinGlyph(code-1)+1;
        bytes[i]=uint8_t(plain|0x80);bytes[i+1]=0;++laid;++i;
    }
    if(laid && VP2S_ENV("VP2S_BOZO_TRACE_LANGUAGE"))std::fprintf(stderr,"[vp2s:language] %zu accented letters drawn plain: the USA system font is in memory\n",laid);
}

std::string runningTextLanguage(){
    static std::string path,code="en";
    const std::string now=textDisc();   // this run's text disc (laid at its first read)
    if(now!=path){path=now;code=now.empty()?"en":identifyLanguageDisc(now).code;if(code.empty())code="en";}
    return code;
}

// Back to English counts too: a co-op guest with a text language that took an English host's state would lay its own
// file sizes over the host's before the next frame (a desync). So does a layer made ready before any table was the game's.
bool textTablePending(){const auto want=textDisc();return want!=tableLaidFor || want!=(activeText?activeText->path:std::string());}

std::optional<LanguageRead> languageRead(uint32_t lbn,uint32_t sectors){
    if(!activeText || lbn<kVirtualBase)return std::nullopt;
    // A read may run on into the next served files (the battle reads file 1780 and 1781 in one span): the served files
    // lie one after the other, so each part of the span comes from the file that holds it.
    std::optional<LanguageRead> r;
    for(uint32_t done=0;done<sectors;){
        const uint32_t at=lbn+done;
        const auto t=std::find_if(activeText->files.begin(),activeText->files.end(),[&](const TextFile &f){return at>=f.lbn && at<f.lbn+f.sectors;});
        if(t==activeText->files.end()){if(!r)return std::nullopt;break;}
        if(!r){r.emplace();r->bytes.assign(size_t(sectors)*2048,0);}
        if(textImagePath!=activeText->path){textImage=std::ifstream(activeText->path,std::ios::binary);textImagePath=activeText->path;}
        if(t->usaBase && usaTextImagePath!=activeText->usaPath){usaTextImage=std::ifstream(activeText->usaPath,std::ios::binary);usaTextImagePath=activeText->usaPath;}
        auto &image=t->usaBase?usaTextImage:textImage;
        if(static const bool trace=VP2S_ENV("VP2S_BOZO_TRACE_LANGUAGE")!=nullptr;trace)std::fprintf(stderr,"[vp2s:language] read file %u +%u sectors %u\n",t->file,at-t->lbn,sectors-done);
        const uint32_t from=at-t->lbn,n=std::min(sectors-done,t->sectors-from);
        uint8_t *out=r->bytes.data()+size_t(done)*2048;const uint32_t shift=done*2048;
        image.clear();
        if(!image.seekg(std::streamoff(t->addonLbn+from)*2048) || !image.read(reinterpret_cast<char*>(out),std::streamsize(n)*2048))
            throw std::runtime_error("language disc read failed: "+(t->usaBase?activeText->usaPath:activeText->path));
        const uint64_t lo=uint64_t(from)*2048,hi=lo+uint64_t(n)*2048;
        for(const auto &p:t->patches){const uint64_t a=std::max<uint64_t>(lo,p.from),b=std::min<uint64_t>(hi,uint64_t(p.from)+p.bytes.size());
            if(a<b)std::memcpy(out+(a-lo),p.bytes.data()+(a-p.from),size_t(b-a));}
        for(const auto &p:t->pieces){const uint64_t a=std::max<uint64_t>(lo,p.from),b=std::min<uint64_t>(hi,uint64_t(p.from)+p.length);
            if(a<b)r->pieces.push_back({uint32_t(a-lo)+shift,uint32_t(b-a),p.usaByte+(a-p.from)});}
        done+=n;
    }
    return r;
}

// A voice bank's header: u32 line count, then per line (u16 sector offset, u16 sectors) in the bank. The game keeps
// a copy in RAM while an event plays and reads each line from the table's start plus that offset, so a table
// repointed to another language under a loaded header reads the wrong sectors (user 2026-12-10: a state made in
// English, loaded mid-cutscene with Japanese voices: no voice). Per disc, the header of each bank (empty: unreadable).
const std::vector<std::vector<uint8_t>> &voiceHeaders(const std::string &image){
    static std::map<std::string,std::vector<std::vector<uint8_t>>> headers;
    auto [it,fresh]=headers.try_emplace(image);
    if(fresh){const auto table=readDiscFileTable(image);std::ifstream in(image,std::ios::binary);
        for(const uint16_t f:voiceBankFiles()){std::vector<uint8_t> h;
            if(table.size()>f && table[f].second){auto sector=readFile(in,{table[f].first,1});
                if(sector.size()>=4){const uint32_t n=u32(sector,0);if(n>=1 && n<=500)h.assign(sector.begin(),sector.begin()+4+4*n);}}
            it->second.push_back(std::move(h));}}
    return it->second;
}
// Every RAM copy of another language's header of a bank whose table entry moved is replaced by the header of the
// language laid now (same line count only; the whole header must match).
void replaceVoiceHeaders(Runtime *rt,const std::vector<size_t> &moved,const std::string &laid,const std::string &usaImage){
    if(moved.empty())return;
    const auto &headersNow=voiceHeaders(laid);
    // The USA disc's and the voices laid now (both read when the voices are laid, at boot: reading every found
    // disc's here stalled the first line after a state load 234..466 ms, and the sound with it).
    const std::vector<std::string> images{usaImage,laid};
    std::multimap<uint64_t,std::pair<const std::vector<uint8_t>*,const std::vector<uint8_t>*>> wanted;   // (first 8 bytes) -> (old, new)
    for(const size_t k:moved){
        if(k>=headersNow.size() || headersNow[k].size()<8)continue;const auto *now=&headersNow[k];
        for(const auto &image:images){const auto &all=voiceHeaders(image);if(k>=all.size())continue;const auto &old=all[k];
            if(old.size()!=now->size() || old==*now)continue;
            uint64_t key;std::memcpy(&key,old.data(),8);wanted.emplace(key,std::pair{&old,now});}}
    if(wanted.empty())return;
    size_t replaced=0;
    guestSpans(rt,0x100000,0x2000000,[&](uint32_t address,uint8_t *ram,uint32_t size){
    for(uint32_t at=(4-address%4)%4;at+8<=size;at+=4){
        uint32_t n;std::memcpy(&n,ram+at,4);if(n<1 || n>500)continue;
        uint64_t key;std::memcpy(&key,ram+at,8);
        const auto [b,e]=wanted.equal_range(key);
        for(auto it=b;it!=e;++it){const auto &[old,now]=it->second;
            if(at+old->size()<=size && !std::memcmp(ram+at,old->data(),old->size())){std::memcpy(ram+at,now->data(),now->size());++replaced;break;}}
    }});
    if(replaced)std::fprintf(stderr,"[vp2s:language] %zu voice bank headers in memory follow the voices laid now\n",replaced);
}

// The shared battle banks' lines on both discs, paired by place (the ids must agree). Empty if a table does not pair:
// those lines then stay English.
SharedVoices sharedVoices(const std::string &usaImage,const std::vector<std::pair<uint32_t,uint32_t>> &usa,
                          const std::string &image,const std::vector<std::pair<uint32_t,uint32_t>> &table){
    const auto inner=[](const std::string &path,const std::vector<std::pair<uint32_t,uint32_t>> &files){
        std::vector<uint8_t> none;if(files.size()<=kBattlePack)return none;
        std::ifstream in(path,std::ios::binary);const auto pack=openPack(readFile(in,files[kBattlePack]));
        if(!pack || pack->members.size()<=kBattleMember)return none;
        const auto &m=pack->members[kBattleMember];const auto e=clearPack(m);
        return e.size()<2?none:chainPart(m,e[0].offset&0x7fffffff);};
    const auto u=inner(usaImage,usa),o=inner(image,table);const auto ue=clearPack(u),oe=clearPack(o);
    SharedVoices all;
    if(ue.size()<=kSharedVoicesLast+1 || oe.size()!=ue.size())return all;
    for(uint32_t k=kSharedVoicesFirst;k<=kSharedVoicesLast;++k){const uint32_t f=sharedVoiceFile(k),mask=f==2592?0:0xffffffffu;
        const uint32_t ua=ue[k].offset&0x7fffffff,un=(ue[k+1].offset&0x7fffffff)-ua,oa=oe[k].offset&0x7fffffff;
        if((oe[k+1].offset&0x7fffffff)-oa!=un)return {};
        if(un<24 || usa.size()<=f || table.size()<=f || usa[f].second<2)continue;   // 2821: an empty bank
        auto &lines=all[f];bool ended=false;
        for(uint32_t at=8;at+16<=un && !ended;at+=8){
            const uint32_t us=(u32(u,ua+at)^mask)&0x7fffffff,uNext=(u32(u,ua+at+8)^mask)&0x7fffffff;
            const uint32_t os=(u32(o,oa+at)^mask)&0x7fffffff,oNext=(u32(o,oa+at+8)^mask)&0x7fffffff;
            if(u32(u,ua+at+4)!=u32(o,oa+at+4) || uNext<=us || oNext<=os || ((us|os|oNext)&2047) || oNext>>11>table[f].second)return {};
            lines.push_back({us>>11,os>>11,(oNext-os)>>11});
            ended=uNext>>11==usa[f].second;}
        if(!ended)return {};}
    return all;
}

// The first applyLanguages' slow part, made at start on a thread of its own (prepareLanguages): the USA file table, the
// voice disc's tables and the text layer (with the French text, 2 to 4 s). Done on the game's thread at the first map
// after a state was loaded, it stopped the game that long; from a start it hid in the boot's own loads.
namespace {
struct Prepared{std::string usaImage,voice,text;std::vector<std::pair<uint32_t,uint32_t>> usa;
                std::optional<Added> voices;std::optional<TextLayer> layer;};
// The voice disc's file table and shared lines (nothing is laid yet); failed if it is no VP2 disc with voice banks.
Added readVoices(const std::string &usaImage,const std::vector<std::pair<uint32_t,uint32_t>> &usa,const std::string &image){
    Added a;a.table=readDiscFileTable(image);
    for(const uint16_t f:voiceBankFiles())a.failed=a.failed || a.table.size()<=f || !a.table[f].second;
    for(uint32_t f=kFighterVoicesFirst;f<=kFighterVoicesLast;++f)a.failed=a.failed || a.table.size()<=f || !a.table[f].second;
    if(!a.failed)a.shared=sharedVoices(usaImage,usa,image,a.table);
    return a;}
std::future<Prepared> preparing;
}
void prepareLanguages(const std::string &usaImage){
    std::string voice,text;{std::lock_guard lock(chosenLock);voice=chosen;text=chosenText;}
    if(voice.empty() && text.empty())return;
    preparing=std::async(std::launch::async,[usaImage,voice,text]{
        Prepared p;p.usaImage=usaImage;p.voice=voice;p.text=text;p.usa=readDiscFileTable(usaImage);
        if(p.usa.empty())return p;
        if(!voice.empty())p.voices=readVoices(usaImage,p.usa,voice);
        if(!text.empty()){TextLayer layer;layer.path=text;layer.usaPath=usaImage;
            layer.failed=!buildText(layer,p.usa,usaImage,textEntries(text));p.layer=std::move(layer);}
        return p;});
}
bool applyLanguages(Runtime *rt,bozo::libs::DiscImage &disc,const std::string &usaImage){
    static std::vector<std::pair<uint32_t,uint32_t>> usa;static bool usaRead=false;
    static std::map<std::string,Added> added;
    std::string want,wantText;{std::lock_guard lock(chosenLock);want=chosen;wantText=chosenText;}
    // Online: the session's voices (the host's when it sent its state), on the host as well, so that a change there reaches
    // every machine at the same frame.
    if(onlineSession()){const auto *d=sessionSettings().voices=="en"?nullptr:languageDisc(sessionSettings().voices);want=d?d->path:std::string();}
    // Online: every machine lays them at the same frame. After a state load the disc opens at the game's first read only,
    // and a guest that had read from it already laid its text before the host did (a desync 56 frames in).
    if(std::string error;onlineSession() && !disc.isOpen())disc.open(usaImage,error);
    if(!rt || !disc.isOpen())return true;
    // What prepareLanguages made (waited for here only if it is not done yet), for the same discs only.
    static std::optional<Prepared> ready;
    if(preparing.valid())ready=preparing.get();
    const bool readyHere=ready && !ready->usa.empty();   // one USA disc a session (its path may be spelt two ways)
    if(!usaRead){usaRead=true;usa=readyHere?ready->usa:readDiscFileTable(usaImage);}
    if(usa.empty())return want.empty() && wantText.empty();
    const auto &voices=voiceBankFiles();
    Added *from=nullptr;
    if(!want.empty()){
        auto [it,fresh]=added.try_emplace(want);from=&it->second;
        if(fresh){
            *from=readyHere && ready->voice==want && ready->voices?std::move(*ready->voices):readVoices(usaImage,usa,want);
            // The whole disc laid after the USA one, read when a voice is asked for (the banks are 281 MB).
            if(!from->failed)from->failed=!(from->base=disc.addImage(want));
            if(!from->failed){voiceHeaders(usaImage);voiceHeaders(want);}   // read now, not while a line plays
            if(from->failed)std::fprintf(stderr,"[vp2s:language] %s: not a VP2 disc with voice banks, the USA voices stay\n",want.c_str());
            else std::fprintf(stderr,"[vp2s:language] voices from %s: %zu event banks, %u battle banks, %zu shared banks\n",want.c_str(),
                              voices.size(),unsigned(kFighterVoicesLast-kFighterVoicesFirst+1),from->shared.size());
        }
        if(from->failed)from=nullptr;
    }
    activeVoices=from;usaFiles=usa;
    activeText=nullptr;
    if(!wantText.empty()){
        auto [it,fresh]=textLayers.try_emplace(wantText);
        if(fresh && readyHere && ready->text==wantText && ready->layer){it->second=std::move(*ready->layer);ready->layer.reset();}
        else if(fresh){it->second.path=wantText;it->second.usaPath=usaImage;it->second.failed=!buildText(it->second,usa,usaImage,textEntries(wantText));}
        if(!it->second.failed)activeText=&it->second;
    }
    // The files laid here: the voice banks and every text file. Each entry where it should be now.
    std::map<uint16_t,std::pair<uint32_t,uint32_t>> place;
    const auto voicePlace=[&](uint16_t f){return from?std::pair{from->base+from->table[f].first,from->table[f].second}:usa[f];};
    for(const uint16_t f:voices)place[f]=voicePlace(f);
    for(uint16_t f=kFighterVoicesFirst;f<=kFighterVoicesLast;++f)place[f]=voicePlace(f);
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
    static const bool trace=VP2S_ENV("VP2S_BOZO_TRACE_LANGUAGE")!=nullptr;
    std::vector<size_t> moved;   // voice banks whose entry moves
    for(const auto &[f,where]:place){
        const auto [start,size]=now[k++];
        if((start&kSectorMask)!=where.first){
            if(trace)std::fprintf(stderr,"[vp2s:language] table: file %u from %x to %x\n",unsigned(f),start&kSectorMask,where.first);
            if(const auto v=std::find(voices.begin(),voices.end(),f);v!=voices.end())moved.push_back(size_t(v-voices.begin()));
            writeWord(rt,kTableInRam+4*f,(start&~kSectorMask)|where.first);}
        if((size&kSectorMask)!=where.second)writeWord(rt,kTableInRam+kSizesInRam+4*f,(size&~kSectorMask)|where.second);
    }
    replaceVoiceHeaders(rt,moved,from?want:usaImage,usaImage);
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
    const auto *head=guestBytes(rt,base&0x1ffffff,0x54);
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
    // The game's 16:9 place (26.55 left, 4 down) belongs to its narrower 16:9 title; Widescreen shows the 4:3 title's shape
    // (native_widescreen.h updateCameraShapes), so its place too. f20, the y, is stored right after.
    if(widescreenRequested() && c->f[21]==438.f-26.55f){c->f[21]=438.f;c->f[20]-=4.f;}
    if(!activeText)return false;
    const std::string code=runningTextLanguage();
    for(const auto &p:kPlaces)if(code==p.code){
        if(c->f[21]==438.f)c->f[21]=p.x;
        else if(c->f[21]==438.f-26.55f)c->f[21]=p.x-p.shift;
        break;}
    return false;
}
}

namespace {
// A fan translation's battle label instructions (tools/vp2_bozo_kernel.py FAN_LABEL_SITES): where its battle core module
// changes the USA word there, its word runs instead: the target label's x and length, the label renderer's glyph
// texture (its font draws each glyph as its own texture), the letter class, two label places. Only the kinds those
// words use run here (sll srl addu or lui ori andi addiu lw sw, nop); without a translation, with another module in the
// slot, or for another kind, the USA instruction runs.
constexpr uint32_t kFanLabelSites[]={0x386a34,0x3878c0,0x4c93f8,0x4c93fc,0x4c9400,0x4c9404,0x4c9408,0x4c940c,0x4c9410,
    0x4c9414,0x4c9418,0x4c941c,0x4c9420,0x4c9428,0x4c9ab8,0x4c9abc,0x4c9c00,0x4c9c04,0x4c9d94,0x4c9d9c,0x4ca5dc,0x4db070,
    0x4db09c,0x4db0dc,0x4dc37c,0x4dc3b4};
std::optional<bool> fanInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(std::find(std::begin(kFanLabelSites),std::end(kFanLabelSites),pc)==std::end(kFanLabelSites))return std::nullopt;
    if(!c || !rt || !activeText)return false;
    const FanList *fan=nullptr;for(const auto &f:fanLists)if(f.disc.path==activeText->path)fan=&f;
    if(!fan)return false;
    uint32_t now=0;if(!readWord(rt,pc,now))return false;
    const auto w=std::find_if(fan->code.begin(),fan->code.end(),[&](const CodeWord &x){return x.pc==pc && x.usa==now;});
    if(w==fan->code.end())return false;
    const uint32_t i=w->own,op=i>>26,rs=(i>>21)&31,rt_=(i>>16)&31,rd=(i>>11)&31,sa=(i>>6)&31,imm=i&0xffff;
    const auto set=[&](uint32_t r,int64_t v){if(r)c->r[r].sd[0]=v;};
    const auto s32=[](uint32_t v){return int64_t(int32_t(v));};
    const uint32_t a=c->r[rs].uw[0],b=c->r[rt_].uw[0];
    if(op==0){
        switch(i&63){
        case 0x00:set(rd,s32(b<<sa));return true;                      // sll (nop)
        case 0x02:set(rd,s32(b>>sa));return true;                      // srl
        case 0x21:set(rd,s32(a+b));return true;                        // addu
        case 0x25:if(rd)c->r[rd].ud[0]=c->r[rs].ud[0]|c->r[rt_].ud[0];return true;   // or
        default:return false;}}
    const uint32_t at=a+uint32_t(int32_t(int16_t(imm)));
    switch(op){
    case 0x0f:set(rt_,s32(imm<<16));return true;                                             // lui
    case 0x0d:if(rt_)c->r[rt_].ud[0]=c->r[rs].ud[0]|imm;return true;                          // ori
    case 0x0c:if(rt_)c->r[rt_].ud[0]=c->r[rs].ud[0]&imm;return true;                          // andi
    case 0x09:set(rt_,s32(at));return true;                                                  // addiu
    case 0x23:{uint32_t v=0;if(!readWord(rt,at,v))return false;set(rt_,s32(v));return true;}  // lw
    case 0x2b:return writeWord(rt,at,b);                                                     // sw
    default:return false;}
}
}

// A battle line's request (mod028 36e750) has its file (+2c) and its size in bytes (+30); 36e9cc `sw v1, 0x34(s5)` stores
// its first sector in that file. With another disc's voices, both become that disc's line (the same one: the tables of
// both discs hold the same ids in the same order), its sector counted from the USA file's place.
namespace {
std::optional<bool> sharedVoiceInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc!=kSharedVoiceSite)return std::nullopt;
    uint32_t word=0;if(!c || !rt || !readWord(rt,pc,word) || word!=0xaea30034)return std::nullopt;   // another overlay in the slot
    const uint32_t request=c->r[21].uw[0],start=c->r[3].uw[0];uint32_t file=0;
    if(!writeWord(rt,request+0x34,start) || !readWord(rt,request+0x2c,file))return false;
    if(!activeVoices)return true;
    const auto bank=activeVoices->shared.find(file);if(bank==activeVoices->shared.end())return true;
    const auto &lines=bank->second;
    const auto line=std::lower_bound(lines.begin(),lines.end(),start,[](const SharedLine &l,uint32_t s){return l.usaStart<s;});
    if(line==lines.end() || line->usaStart!=start)return true;
    writeWord(rt,request+0x34,activeVoices->base+activeVoices->table[file].first+line->start-usaFiles[file].first);
    writeWord(rt,request+0x30,line->sectors*2048);
    if(static const bool trace=VP2S_ENV("VP2S_BOZO_TRACE_LANGUAGE")!=nullptr;trace)
        std::fprintf(stderr,"[vp2s:language] battle line: file %u sector %u -> %u, %u sectors\n",file,start,line->start,line->sectors);
    return true;
}
}

std::optional<bool> nativeLanguageInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(auto voice=sharedVoiceInstruction(c,rt,pc))return voice;
    if(auto feather=featherInstruction(c,rt,pc))return feather;
    if(auto fan=fanInstruction(c,rt,pc))return fan;
    if(pc!=0x2e90c0 && pc!=0x2e90d8)return std::nullopt;
    if(!c || !rt)throw std::runtime_error("native language site has no CPU record");
    const uint32_t base=eventGlyphBase(rt,c->r[3].uw[0]);
    const int32_t code=c->r[5].sw[0];
    if(pc==0x2e90c0)c->r[1].ud[0]=code<int32_t(base)?1:0;                 // slti at, a1, 0x65
    else c->r[7].ud[0]=uint64_t(int64_t(code-int32_t(base)));             // addiu a3, a3, -0x64 (a3 = a1 - 1)
    return true;
}
}
