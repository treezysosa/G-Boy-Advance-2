#pragma once
#include "Composer.h"
#include <random>
#include <map>

namespace gba::loops {
// Control-thread development of a library performance. The stored source bank
// stays unchanged; the completed variation is published as editable MIDI.
class SourceVariation {
public:
    static bool create(const Clip& clip,int root,int bars,std::uint64_t seed,EditableSequence& output){
        if(root<0||root>11||(bars!=4&&bars!=8&&bars!=16)||clip.root<0||clip.root>11||clip.notes.empty())return false;
        std::mt19937_64 random(seed);
        if(clip.userReference)return referenceVariation(clip,root,bars,seed,random,output);
        auto pick=[&](int n){return int(random()%std::uint64_t(n));};
        const int scaleId=clip.minor?1:2;const auto scale=Composer::scale(scaleId);
        const int a=pick(5)-2,b=pick(5)-2,response=pick(3)-1;
        const std::array<int,4> movement{a,b,a,b+response};
        int transpose=(root-clip.root+12)%12;if(transpose>6)transpose-=12;
        EditableSequence result;result.name="Variation / "+std::string(clip.name)+" / "+Composer::seedText(seed);
        result.root=root;result.rootReference=clip.root;result.minor=clip.minor;result.keyKnown=true;result.scaleId=scaleId;result.origin=1;result.lengthTicks=bars*3840;
        for(int bar=0;bar<bars;++bar){
            const int originalBar=bar%8,begin=originalBar*3840;
            const int shift=bar==bars-1?0:movement[std::size_t(bar%4)]+(bar>=8?response:0);
            const int gate=78+pick(28),offbeat=(pick(3)-1)*60;
            for(auto n:clip.notes){
                if(n.tick<begin||n.tick>=begin+3840)continue;
                const int local=n.tick-begin;
                n.tick=bar*3840+std::clamp(local+(local%960>120?offbeat:0),0,3839);
                n.key=std::uint8_t(std::clamp(diatonic(int(n.key),clip.root,scale,shift)+transpose,0,127));
                n.duration=std::clamp(n.duration*gate/100,1,result.lengthTicks-n.tick);
                n.velocity=std::uint8_t(std::clamp(int(n.velocity)+pick(9)-4,1,127));
                result.notes.push_back(n);
            }
        }
        if(result.notes.empty()||!result.finish())return false;
        // Do not extend a retrigger beyond the next onset of the same key.
        std::array<int,128> next;next.fill(result.lengthTicks);
        for(auto i=result.notes.rbegin();i!=result.notes.rend();++i){i->duration=std::min(i->duration,next[i->key]-i->tick);next[i->key]=i->tick;}
        std::erase_if(result.notes,[](const auto& n){return n.duration<=0;});
        if(!result.finish())return false;
        output=std::move(result);return true;
    }
private:
    static bool referenceVariation(const Clip& clip,int root,int bars,std::uint64_t seed,std::mt19937_64& random,EditableSequence& output){
        auto result=copyFactorySequence(clip);result.notes.clear();result.lengthTicks=bars*3840;
        result.name="Variation / "+std::string(clip.name)+" / "+Composer::seedText(seed);
        result.root=root;result.rootReference=clip.root;
        const int transpose=nearestRootOffset(root,clip.root);
        const auto scale=Composer::scale(result.scaleId);
        std::map<int,int> onsets;for(auto n:clip.notes)++onsets[n.tick];
        for(int cycle=0;cycle*clip.lengthTicks<result.lengthTicks;++cycle){
            // Paired bars share an answer, keeping a recurring source motif.
            std::array<int,8> movement{};for(int pair=0;pair<4;++pair){const int shift=int(random()%3)-1;movement[std::size_t(pair*2)]=shift;movement[std::size_t(pair*2+1)]=shift;}
            std::map<int,int> gates;for(auto original:clip.notes){auto n=original;const int bar=original.tick/3840;
                n.tick+=cycle*clip.lengthTicks;if(n.tick>=result.lengthTicks)continue;
                const auto onset=onsets.find(original.tick);const bool nearPrevious=onset!=onsets.begin()&&original.tick-std::prev(onset)->first<=240;const auto following=std::next(onset);const bool nearNext=following!=onsets.end()&&following->first-original.tick<=240;
                const bool expandedDark=clip.id.starts_with("user-dark-expansion-");const bool phrased=clip.style==6||clip.style==1||clip.style==19||clip.style==5||expandedDark;const bool melody=onsets[original.tick]==1&&original.key>=60&&original.duration<=(expandedDark?7680:phrased?3840:960)&&(!phrased||(!nearPrevious&&!nearNext));
                const int shift=melody&&original.tick%3840!=0?movement[std::size_t(bar%8)]:0;
                n.key=std::uint8_t(std::clamp(diatonic(original.key,clip.root,scale,shift)+transpose,0,127));
                auto [gate,fresh]=gates.emplace(original.tick,0);if(fresh)gate->second=88+int(random()%17);
                n.duration=std::clamp(n.duration*gate->second/100,1,result.lengthTicks-n.tick);
                n.velocity=std::uint8_t(std::clamp(int(n.velocity)+int(random()%9)-4,1,127));result.notes.push_back(n);
            }
        }
        if(result.notes.empty()||!result.finish())return false;
        // Bound repeated equal-pitch notes at their next attack.
        std::array<int,128> next;next.fill(result.lengthTicks);
        for(auto i=result.notes.rbegin();i!=result.notes.rend();++i){i->duration=std::min(i->duration,next[i->key]-i->tick);next[i->key]=i->tick;}
        std::erase_if(result.notes,[](auto n){return n.duration<=0;});if(!result.finish())return false;output=std::move(result);return true;
    }
    static int diatonic(int key,int root,const Composer::Scale& scale,int movement){
        int pc=(key-root)%12;if(pc<0)pc+=12;
        int index=-1;for(int i=0;i<scale.size;++i)if(scale.notes[std::size_t(i)]==pc)index=i;
        if(index<0)return key; // Retain intentional chromatic source tones.
        int octave=(key-root-pc)/12;index+=movement;
        while(index<0){index+=scale.size;--octave;}
        return root+12*(octave+index/scale.size)+scale.notes[std::size_t(index%scale.size)];
    }
};
}
