#include "loops/Composer.h"
#include <iostream>
#include <set>
#include <stdexcept>

using C=gba::loops::Composer;
using B=gba::loops::ComposerBasis;
using S=gba::loops::EditableSequence;
int main(){try{
    int checks=0,examples=0;auto check=[&](bool ok,const char* text){++checks;if(!ok)throw std::runtime_error(text);};
    std::array<int,4> populations{};std::set<std::uint64_t> unique;
    for(std::uint64_t seed=0;seed<1024;++seed){C::Options o;o.style=19;o.seed=seed;S a,b;B roles;int style=0,scale=0;check(C::compose(o,a,style,scale,nullptr,&roles)&&style==19,"Random Flint generation failed");check(roles.feel==C::flintFeel(seed),"Random Flint feel does not follow seed");++populations[std::size_t(roles.feel)];check(unique.insert(C::fingerprint(a)).second,"Flint seeds duplicated pitch/timing");check(C::compose(o,b,style,scale)&&B::sameNotes(a.notes,b.notes),"Flint seed is not reproducible");}
    for(int n:populations)check(n>180,"A Flint feel is rarely reachable");
    for(int feel=0;feel<4;++feel)for(int scaleId=0;scaleId<9;++scaleId)for(int root=0;root<12;++root)for(int bars:{4,8,16})for(int parts=0;parts<3;++parts)for(int density:{0,50,100}){
        C::Options o;o.style=19;o.feel=feel;o.scale=scaleId;o.root=root;o.bars=bars;o.parts=parts;o.density=density;o.complexity=75;o.swing=root*5;o.lowOctave=2+root%6;o.highOctave=std::min(7,o.lowOctave+1);o.seed=std::uint64_t(feel*10000+root*100+scaleId*10+bars+parts);
        S result;B roles;int style=0,scale=0;check(C::compose(o,result,style,scale,nullptr,&roles),"Flint control combination failed");++examples;
        check(roles.matches(result,root,bars)&&roles.feel==feel&&result.lengthTicks==bars*3840&&result.notes.size()<=512,"Flint output lost roles, feel or length");check(result.name.find(C::flintFeels[std::size_t(feel)])!=std::string::npos,"Flint name lost its feel");
        for(auto n:result.notes)check(n.tick>=0&&n.duration>0&&n.tick+n.duration<=result.lengthTicks&&n.velocity>0&&n.velocity<=127&&C::inScale(n.key,root,scale),"Invalid Flint note");
        for(auto n:roles.melody)check(n.key>=(o.lowOctave+1)*12&&n.key<=(o.highOctave+2)*12-1,"Flint melody escaped octave bounds");
        if(parts!=2)check(!roles.melody.empty()&&roles.melody.back().key%12==root,"Flint ending lost its tonic");
        if(feel>0)for(auto n:roles.chords)check(n.duration>=120&&n.duration<=300,"New Flint chord stabs lost their short articulation");
        if(parts==0){std::array<std::set<int>,16> harmony;for(auto n:roles.chords)harmony[std::size_t(n.tick/3840)].insert(n.key%12);for(auto n:roles.melody)if(n.tick%960==0)check(harmony[std::size_t(n.tick/3840)].contains(n.key%12),"Flint strong beat clashes with harmony");
            auto next=o;next.seed+=987;next.lockChords=true;next.variation=50;S varied,again;B variedRoles;check(C::compose(next,varied,style,scale,&roles,&variedRoles)&&B::sameNotes(roles.chords,variedRoles.chords),"Flint variation changed locked chords");check(C::compose(next,again,style,scale,&variedRoles)&&B::sameNotes(varied.notes,again.notes),"Flint partial variation drifted on repeat");}
    }
    for(int feel=0;feel<4;++feel)for(int root=0;root<12;++root){C::Options o;o.style=19;o.feel=feel;o.root=root;o.seed=23;S original;B base;int style=0,scale=0;check(C::compose(o,original,style,scale,nullptr,&base),"Flint shift fixture failed");for(int low:{2,3,4,6}){o.lowOctave=low;o.highOctave=low+1;S shifted;B roles;check(C::compose(o,shifted,style,scale,nullptr,&roles)&&roles.melody.size()==base.melody.size()&&B::sameNotes(base.chords,roles.chords),"Flint octave selection moved chords or rhythm");for(std::size_t i=0;i<roles.melody.size();++i){auto a=base.melody[i],b=roles.melody[i];check(b.tick==a.tick&&b.duration==a.duration&&b.velocity==a.velocity&&int(b.key)==int(a.key)+(low-5)*12,"Flint octave shift changed the melodic shape or final tonic");}}}
    C::Options o;o.style=19;o.feel=0;S original;B legacy;int style=0,scale=0;check(C::compose(o,original,style,scale,nullptr,&legacy),"Legacy Flint fixture failed");legacy.feel=-1;check(C::validBasis(legacy)&&legacy.matches(original,o.root,o.bars),"0.27.0 Flint roles became invalid");o.lockChords=true;o.feel=2;S next;B roles;check(C::compose(o,next,style,scale,&legacy,&roles)&&B::sameNotes(legacy.chords,roles.chords),"Legacy Flint chord lock changed the saved harmony");
    std::cout<<"PASS "<<checks<<" Flint checks / "<<examples<<" control combinations; four reachable feels, 1024 distinct seeds, exact octave shifts, tonal/range bounds, short chord stabs, locked variation and legacy roles.\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
