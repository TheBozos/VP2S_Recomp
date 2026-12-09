// Languages from the player's other VP2 discs: see native_language.h.
#include "native_language.h"

#include "bozo/libs/cd.h"
#include "bozo/runtime.h"

#include <cstdio>
#include <cctype>
#include <cstring>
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
std::string voiceCode="en";
void saveLanguageSettings(){
    if(settingsFile.empty())return;
    std::ofstream out(settingsFile);out<<"# VP2 languages from your other discs (put them next to the USA disc).\nvoices="<<voiceLanguage()<<"\n";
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
    for(const auto &[exe,disc]:kDiscs)if(line.find(exe)!=std::string::npos){LanguageDisc d=disc;d.path=image.string();return d;}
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
void loadLanguageSettings(const std::filesystem::path &file){
    std::ifstream in(file);std::string line,voices="en";
    while(std::getline(in,line))if(line.rfind("voices=",0)==0)voices=line.substr(7);
    while(!voices.empty() && (voices.back()=='\r' || voices.back()==' '))voices.pop_back();
    settingsFile.clear();setVoiceLanguage(voices);settingsFile=file;   // applied, not written back
}

bool applyLanguages(Runtime *rt,bozo::libs::DiscImage &disc,const std::string &usaImage){
    static std::vector<std::pair<uint32_t,uint32_t>> usa;static bool usaRead=false;
    static std::map<std::string,Added> added;
    std::string want;{std::lock_guard lock(chosenLock);want=chosen;}
    if(!rt || !disc.isOpen())return true;
    if(!usaRead){usaRead=true;usa=readDiscFileTable(usaImage);}
    if(usa.empty())return want.empty();
    // The table is in RAM once the boot code decrypted it: the USA entries of the first voice bank tell.
    const auto &files=voiceBankFiles();
    Added *from=nullptr;
    if(!want.empty()){
        auto [it,fresh]=added.try_emplace(want);from=&it->second;
        if(fresh){
            const auto table=readDiscFileTable(want);std::ifstream in(want,std::ios::binary);
            for(const uint16_t f:files){
                if(table.size()<=f || !table[f].second){from->failed=true;break;}
                std::vector<uint8_t> bytes(size_t(table[f].second)*2048);
                if(!in.seekg(std::streamoff(table[f].first)*2048) || !in.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()))){from->failed=true;break;}
                from->entries.push_back({disc.addData(bytes),table[f].second});}
            if(from->failed)std::fprintf(stderr,"[vp2s:language] %s: not a VP2 disc with voice banks, the USA voices stay\n",want.c_str());
            else std::fprintf(stderr,"[vp2s:language] voices from %s: %zu banks added\n",want.c_str(),from->entries.size());
        }
        if(from->failed)from=nullptr;
    }
    // Only a table that is the game's: each entry the USA disc's own or one laid here (two passes: all or nothing).
    std::vector<std::pair<uint32_t,uint32_t>> now(files.size());
    for(size_t k=0;k<files.size();++k){
        const uint16_t f=files[k];auto &[start,size]=now[k];
        if(!readWord(rt,kTableInRam+4*f,start) || !readWord(rt,kTableInRam+kSizesInRam+4*f,size))return true;
        bool known=(start&kSectorMask)==usa[f].first && (size&kSectorMask)==usa[f].second;
        for(const auto &[path,a]:added)if(!a.failed && k<a.entries.size() && (start&kSectorMask)==a.entries[k].first)known=true;
        // Past the image: laid by a session before (a save state made with other voices), re-laid here.
        if((start&kSectorMask)>=disc.sectors())known=true;
        if(!known)return true;
    }
    for(size_t k=0;k<files.size();++k){
        const uint16_t f=files[k];const auto [start,size]=now[k];const auto place=from?from->entries[k]:usa[f];
        if((start&kSectorMask)!=place.first)writeWord(rt,kTableInRam+4*f,(start&~kSectorMask)|place.first);
        if((size&kSectorMask)!=place.second)writeWord(rt,kTableInRam+kSizesInRam+4*f,(size&~kSectorMask)|place.second);
    }
    return from || want.empty();
}

}
