// Where the parts of a map file lie on another VP2 disc, whose text is longer or shorter (native_language.cpp
// patchTextSizes gives them to the field overlay's file list).
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace vp2s {

// One disc's file: its compressed chains (start, end) and its block heads (sector start -> the first 16 words).
struct PartLayout{uint32_t bytes=0;std::vector<std::pair<uint32_t,uint32_t>> chains;std::map<uint32_t,std::array<uint32_t,16>> heads;};
struct PartSpan{uint32_t offset,bytes;};

// Where a file's parts ({offset, bytes} on the USA disc) lie on the other disc. A part starts at the sector with its
// head; several alike: the one with the most of the USA head's words, then the nearest to `guess` (the start from the
// chain anchors, also what a part without a head keeps). It ends as far after its last chain as on the USA disc; one
// without chains, or whose chains would run into the next part, keeps its byte count.
inline std::vector<PartSpan> placeParts(const PartLayout &usa,const PartLayout &other,const std::vector<PartSpan> &parts,const std::vector<uint32_t> &guess){
    std::vector<PartSpan> out;
    for(size_t k=0;k<parts.size();++k){
        uint32_t at=guess[k];const auto head=usa.heads.find(parts[k].offset);
        if(head!=usa.heads.end()){
            int best=-1;uint32_t gap=0;
            for(const auto &[from,w]:other.heads){
                if(!std::equal(w.begin(),w.begin()+4,head->second.begin()))continue;
                int same=0;for(size_t i=0;i<w.size();++i)same+=w[i]==head->second[i];
                const uint32_t d=from>guess[k]?from-guess[k]:guess[k]-from;
                if(same>best || (same==best && d<gap)){best=same;gap=d;at=from;}}}
        out.push_back({at,parts[k].bytes});}
    const auto next=[](const std::vector<PartSpan> &v,uint32_t at,uint32_t end){
        for(const auto &p:v)if(p.offset>at)end=std::min(end,p.offset);return end;};
    for(size_t k=0;k<parts.size();++k){
        const uint32_t from=parts[k].offset,to=from+parts[k].bytes,limit=std::min(to,next(parts,from,usa.bytes));
        const uint32_t start=out[k].offset,stop=next(out,start,other.bytes);
        uint32_t usaEnd=0,end=0;
        for(const auto &[a,e]:usa.chains)if(a>=from && a<limit)usaEnd=e;
        for(const auto &[a,e]:other.chains)if(a>=start && a<stop)end=e;
        if(!usaEnd || !end || end+(to-usaEnd)>stop || end+(to-usaEnd)<=start)continue;
        out[k].bytes=end+(to-usaEnd)-start;}
    return out;
}

}
