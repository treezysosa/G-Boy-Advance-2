#pragma once
#include "EditableSequence.h"

namespace gba::loops {
struct LoopRegion {std::vector<Note> notes;int endTick=0,numerator=4,denominator=4;};

// A control-thread projection of the performed region, also used by MIDI
// export. Repeated source notes become independently editable timeline notes.
inline bool renderLoopRegion(const EditableSequence& source,int root,int bars,LoopRegion& output,std::size_t limit=16384){
    if(source.rootReference< -1||source.rootReference>11||source.lengthTicks<=0||source.lengthTicks>EditableSequence::maxTicks||source.numerator<1||source.numerator>32||source.denominator<1||source.denominator>32||(source.denominator&(source.denominator-1))||source.root<0||source.root>11||root<0||root>11||(bars!=4&&bars!=8&&bars!=16)||source.notes.size()>EditableSequence::maxNotes||limit==0)return false;
    for(const auto& n:source.notes)if(n.tick<0||n.duration<=0||n.tick>source.lengthTicks-n.duration||n.key>127||n.velocity<1||n.velocity>127)return false;
    LoopRegion region;region.numerator=source.numerator;region.denominator=source.denominator;region.endTick=bars*source.barTicks();
    if(source.notes.empty()){output=std::move(region);return true;}
    const int period=std::min(source.lengthTicks,region.endTick);const int shift=playbackPitchShift(source,root);
    for(int repeat=0;repeat<region.endTick;repeat+=period)for(auto n:source.notes){
        if(n.tick>=period)continue;
        n.duration=std::min({n.duration,period-n.tick,region.endTick-repeat-n.tick});n.tick+=repeat;n.key=std::uint8_t(std::clamp(int(n.key)+shift,0,127));
        if(n.duration>0){if(region.notes.size()==limit)return false;region.notes.push_back(n);}
    }
    output=std::move(region);return true;
}
}
