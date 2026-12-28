#include "loops/Composer.h"
#include <array>
#include <iostream>
#include <set>
#include <stdexcept>

using Composer=gba::loops::Composer;
using Sequence=gba::loops::EditableSequence;
bool sameNotes(const Sequence& a,const Sequence& b){
    if(a.notes.size()!=b.notes.size())return false;
    for(std::size_t i=0;i<a.notes.size();++i){const auto x=a.notes[i],y=b.notes[i];if(x.tick!=y.tick||x.duration!=y.duration||x.key!=y.key||x.velocity!=y.velocity)return false;}
    return true;
}
int main(){try{
    int checks=0,examples=0;auto check=[&](bool value,const char* text){++checks;if(!value)throw std::runtime_error(text);};
    std::array<int,4> populations{};std::array<std::set<std::uint64_t>,4> fingerprints;
    std::array<double,4> pitches{},pitchCounts{};
    for(std::uint64_t seed=0;seed<1024;++seed){
        Composer::Options options;options.style=2;options.seed=seed;options.density=60;options.complexity=65;
        Sequence a,b;int style=-1,scale=-1;const int feel=Composer::milwaukeeFeel(seed);
        check(feel>=0&&feel<4,"Milwaukee feel out of range");++populations[std::size_t(feel)];
        check(Composer::compose(options,a,style,scale)&&style==2,"Milwaukee generation failed");
        check(a.name.find(Composer::milwaukeeFeels[std::size_t(feel)])!=std::string::npos,"Generated name lost its Milwaukee feel");
        check(Composer::compose(options,b,style,scale)&&sameNotes(a,b),"Locked Milwaukee request is not reproducible");
        check(fingerprints[std::size_t(feel)].insert(Composer::fingerprint(a)).second,"Milwaukee seeds duplicated pitch/timing data");
        for(const auto& note:a.notes)if(note.key>=72){pitches[std::size_t(feel)]+=note.key;++pitchCounts[std::size_t(feel)];}
    }
    for(int n:populations)check(n>=180,"A Milwaukee variation is rarely reachable");
    check(pitches[2]/pitchCounts[2]>pitches[1]/pitchCounts[1]+2,"Bell replies lost their higher melodic register");
    for(int scaleId=0;scaleId<9;++scaleId)for(int root=0;root<12;++root)for(int bars:{4,8,16})for(int parts=0;parts<3;++parts)for(int control:{0,25,50,75,100}){
        Composer::Options options;options.style=2;options.root=root;options.scale=scaleId;options.bars=bars;options.parts=parts;
        options.density=control;options.complexity=100-control;options.swing=control*60/100;
        options.seed=std::uint64_t(scaleId*100000+root*1000+bars*30+parts*5+control);
        Sequence result;int style=-1,scale=-1;
        check(Composer::compose(options,result,style,scale)&&style==2,"Milwaukee controls failed");++examples;
        check(result.lengthTicks==bars*3840&&result.notes.size()<=512,"Milwaukee length/note budget changed");
        std::array<std::set<int>,16> harmony,chordTimes;std::array<std::vector<int>,16> rhythms;
        std::array<int,16> melodyEnds{};int lastPitch=-1;
        for(const auto& note:result.notes){
            check(note.tick>=0&&note.duration>0&&note.tick+note.duration<=result.lengthTicks&&note.velocity>0&&note.velocity<=127&&Composer::inScale(note.key,root,scale),"Invalid Milwaukee note");
            const auto bar=std::size_t(note.tick/3840);
            if(note.key<=68){harmony[bar].insert(note.key%12);chordTimes[bar].insert(note.tick%3840);}
            else {rhythms[bar].push_back(note.tick%3840);melodyEnds[bar]=std::max(melodyEnds[bar],note.tick%3840+note.duration);lastPitch=note.key;}
            if(parts==1)check(note.key>=72,"Milwaukee melody-only output contains chords");
            if(parts==2)check(note.key<=68,"Milwaukee chord-only output contains melody");
        }
        if(parts!=1){check(harmony.front().contains(root)&&harmony[std::size_t(bars-1)].contains(root),"Milwaukee harmony lost tonic bookends");
            if(Composer::milwaukeeFeel(options.seed)>0&&control>35)for(int bar=0;bar<bars;++bar){const auto& times=chordTimes[std::size_t(bar)];check(times.size()==2&&times.contains(0),"Chord pocket lost its call/response attacks");check(*times.rbegin()%960!=0,"Chord reply lost its syncopation");}}
        if(parts!=2){
            check(lastPitch>=72&&lastPitch%12==root,"Milwaukee phrase does not resolve to its tonic");
            check(rhythms[0]==rhythms[2],"Milwaukee motif has no recurring rhythmic identity");
            for(int bar=0;bar<bars;++bar)check(!rhythms[std::size_t(bar)].empty(),"Milwaukee melody leaves an entire bar empty");
            if(Composer::milwaukeeFeel(options.seed)>0)for(int bar=0;bar<bars;++bar)check(melodyEnds[std::size_t(bar)]<3840,"Milwaukee phrasing lost its breathing space");
            if(parts==0)for(const auto& note:result.notes)if(note.key>=72&&note.tick%960==0)check(harmony[std::size_t(note.tick/3840)].contains(note.key%12),"Milwaukee strong beat clashes with its harmony");
        }
    }
    int sparse=0,busy=0;
    for(std::uint64_t seed=0;seed<128;++seed)for(int density:{0,100}){
        Composer::Options options;options.style=2;options.parts=1;options.seed=seed;options.density=density;Sequence result;int style=-1,scale=-1;
        check(Composer::compose(options,result,style,scale),"Density fixture failed");(density?busy:sparse)+=int(result.notes.size());
    }
    check(busy>sparse*2,"Milwaukee density control does not change rhythmic activity");
    std::cout<<"PASS "<<checks<<" Milwaukee checks / "<<examples<<" control combinations; 1024 distinct seeds, four reachable feels, chord syncopation, phrase rests, harmony, register, density and exact recall.\n";
    return 0;
}catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<'\n';return 1;}}
