#pragma once
#include "LoopTypes.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace gba::loops {
// Editable notes from MIDI imports, source performances or the local Composer.
// The editor reshapes existing notes; new composition lives in Composer.h.
struct EditableSequence {
    static constexpr int maxNotes=4096,maxTicks=1024*ticksPerBeat;
    std::string name;
    std::vector<Note> notes;
    std::vector<SourceEvent> events;
    int lengthTicks=32*ticksPerBeat,numerator=4,denominator=4,root=0;
    bool minor=false,keyKnown=false;
    double sourceTempo=120;
    int origin=0,scaleId=0; // 0 imported, 1 library, 2 locally composed.
    int rootReference=-1; // Optional anchor retained when performed pitches are edited.
    std::uint64_t serial=0;
    int barTicks() const noexcept {return ticksPerBeat*4*numerator/denominator;}
    bool finish() {
        if(rootReference< -1||rootReference>11||origin<0||origin>2||scaleId<0||scaleId>8||notes.size()>maxNotes||name.size()>512||lengthTicks<=0||lengthTicks>maxTicks||numerator<1||numerator>32||denominator<1||denominator>32||(denominator&(denominator-1))||root<0||root>11||!std::isfinite(sourceTempo)||sourceTempo<1||sourceTempo>1000)return false;
        for(const auto& n:notes)if(n.tick<0||n.duration<=0||n.tick>lengthTicks-n.duration||n.key>127||n.velocity<1||n.velocity>127)return false;
        std::stable_sort(notes.begin(),notes.end(),[](const auto& a,const auto& b){return a.tick<b.tick;});
        events.clear();events.reserve(notes.size()*2);
        for(const auto& n:notes){events.push_back({n.tick,n.key,n.velocity,true});events.push_back({n.tick+n.duration,n.key,0,false});}
        std::stable_sort(events.begin(),events.end(),[](const auto& a,const auto& b){if(a.tick!=b.tick)return a.tick<b.tick;if(a.on!=b.on)return !a.on;return a.key<b.key;});
        return true;
    }
    template<class Random> bool shufflePitches(Random& random) {
        std::vector<std::uint8_t> keys;keys.reserve(notes.size());for(const auto& n:notes)keys.push_back(n.key);
        const auto before=keys;
        for(std::size_t i=keys.size();i>1;--i)std::swap(keys[i-1],keys[std::size_t(random(std::uint64_t(i)))]);
        if(keys==before&&keys.size()>1)std::rotate(keys.begin(),keys.begin()+1,keys.end());
        for(std::size_t i=0;i<notes.size();++i)notes[i].key=keys[i];
        return finish();
    }
    template<class Random> bool shuffleChordBlocks(Random& random) {
        std::vector<std::vector<Note>> groups;std::vector<int> positions;
        for(const auto& n:notes){if(positions.empty()||positions.back()!=n.tick){positions.push_back(n.tick);groups.emplace_back();}groups.back().push_back(n);}
        for(std::size_t i=groups.size();i>1;--i)std::swap(groups[i-1],groups[std::size_t(random(std::uint64_t(i)))]);
        notes.clear();for(std::size_t i=0;i<groups.size();++i)for(auto n:groups[i]){n.tick=positions[i];n.duration=std::min(n.duration,lengthTicks-n.tick);notes.push_back(n);}return finish();
    }
};

inline int nearestRootOffset(int target,int reference) noexcept {int shift=(target-reference+12)%12;return shift>6?shift-12:shift;}
inline int playbackPitchShift(const EditableSequence& source,int target) noexcept {
    return source.rootReference<0?nearestRootOffset(target,source.root):nearestRootOffset(target,source.rootReference)-nearestRootOffset(source.root,source.rootReference);
}

inline EditableSequence copyFactorySequence(const Clip& clip) {
    EditableSequence s;s.name=std::string(clip.name);s.lengthTicks=clip.lengthTicks;s.sourceTempo=clip.sourceTempo;s.notes.assign(clip.notes.begin(),clip.notes.end());s.root=clip.root;s.minor=clip.minor;s.keyKnown=true;s.origin=1;s.scaleId=clip.scaleId>0?clip.scaleId:clip.minor?1:2;s.finish();return s;
}
}
