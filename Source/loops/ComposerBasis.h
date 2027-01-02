#pragma once
#include "EditableSequence.h"
#include <array>
#include <tuple>

namespace gba::loops {
// Explicit roles allow a low melody to overlap the chord register safely.
// This control-thread data is never read by the audio callback.
struct ComposerBasis {
    int style=19,scaleId=1,root=0,bars=8,feel=-1;
    std::vector<Note> chords,melody;
    bool valid() const {
        if(style<0||style>=21||scaleId<1||scaleId>8||root<0||root>11||(bars!=4&&bars!=8&&bars!=16)||
           (style==2?(feel<0||feel>3):style==19?(feel< -1||feel>7):(style==6||style==1||style==5||style==20)?(feel< -1||feel>3):feel!= -1)||chords.size()+melody.size()>512||(chords.empty()&&melody.empty()))return false;
        for(const auto* part:{&chords,&melody}){std::array<bool,16> present{};for(auto n:*part){
            if(n.tick<0||n.duration<=0||n.tick>bars*3840-n.duration||n.key>127||n.velocity==0||n.velocity>127)return false;present[std::size_t(n.tick/3840)]=true;
        }if(!part->empty())for(int bar=0;bar<bars;++bar)if(!present[std::size_t(bar)])return false;}
        return true;
    }
    static bool sameNotes(std::vector<Note> a,std::vector<Note> b){
        if(a.size()!=b.size())return false;
        const auto order=[](auto n){return std::tuple(n.tick,n.duration,n.key,n.velocity);};
        auto less=[&](auto x,auto y){return order(x)<order(y);};std::sort(a.begin(),a.end(),less);std::sort(b.begin(),b.end(),less);
        for(std::size_t i=0;i<a.size();++i)if(order(a[i])!=order(b[i]))return false;return true;
    }
    bool matches(const EditableSequence& source,int playbackRoot,int playbackBars) const {
        if(!valid()||source.origin!=2||source.root!=root||playbackRoot!=root||playbackBars!=bars||
           source.lengthTicks!=bars*3840||source.scaleId!=scaleId)return false;
        auto notes=chords;notes.insert(notes.end(),melody.begin(),melody.end());return sameNotes(std::move(notes),source.notes);
    }
};
}
