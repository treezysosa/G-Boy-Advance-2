#pragma once
#include "EditableSequence.h"
#include <array>
#include <map>

namespace gba::loops {
// Rearrange supplied melody pitches in local register/rhythm contexts. Chords,
// long bass/held notes, the opening note and final cadence remain intact.
class MusicalShuffle {
public:
    template<class Random> static bool apply(EditableSequence& source,Random& random){
        if(!source.finish()||source.notes.size()<3)return false;
        const auto original=source.notes;
        const int originalCollisions=collisions(original);
        std::map<int,int> onsetSize;for(const auto& n:original)++onsetSize[n.tick];
        std::map<std::pair<int,int>,std::vector<std::size_t>> pools;
        for(std::size_t i=1;i+1<original.size();++i){const auto& n=original[i];
            if(onsetSize[n.tick]!=1||n.duration>=source.barTicks()||n.key<48)continue;
            pools[{n.tick/source.barTicks(),int(n.key)/12}].push_back(i);
        }
        bool changed=false;
        for(const auto& [context,indices]:pools){
            if(indices.size()<2)continue;
            std::vector<std::uint8_t> keys;for(auto i:indices)keys.push_back(original[i].key);
            const auto before=keys;
            if(std::all_of(keys.begin(),keys.end(),[&](auto k){return k==keys.front();}))continue;
            bool accepted=false;
            for(int attempt=0;attempt<16&&!accepted;++attempt){
                keys=before;for(std::size_t i=keys.size();i>1;--i)std::swap(keys[i-1],keys[std::size_t(random(std::uint64_t(i)))]);
                if(keys==before){const auto distinct=std::find_if(keys.begin()+1,keys.end(),[&](auto key){return key!=keys.front();});std::iter_swap(keys.begin(),distinct);}
                for(std::size_t i=0;i<indices.size();++i)source.notes[indices[i]].key=keys[i];
                // Do not add same-pitch overlaps that can prematurely cut notes.
                accepted=collisions(source.notes)<=originalCollisions;
            }
            if(accepted)changed=true;else for(auto i:indices)source.notes[i].key=original[i].key;
        }
        if(!changed){source.notes=original;return false;}
        return source.finish();
    }
private:
    static int collisions(const std::vector<Note>& notes){std::array<int,128> end{};int count=0;for(const auto& n:notes){count+=end[n.key]>n.tick;end[n.key]=std::max(end[n.key],n.tick+n.duration);}return count;}
};
}
