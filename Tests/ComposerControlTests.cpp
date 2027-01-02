#include "loops/Composer.h"
#include <iostream>
#include <stdexcept>
#include <set>

using C=gba::loops::Composer;
using B=gba::loops::ComposerBasis;
using S=gba::loops::EditableSequence;
int main(){try{
    int checks=0,examples=0;auto check=[&](bool ok,const char* text){++checks;if(!ok)throw std::runtime_error(text);};
    for(int style=0;style<20;++style)for(int scale:{0,1,2,6,8})for(int root=0;root<12;++root)for(int low=2;low<=7;++low)for(int high=low;high<=7;++high)for(int bars:{4,8,16}){
        C::Options o;o.style=style;o.scale=scale;o.root=root;o.lowOctave=low;o.highOctave=high;o.bars=bars;o.parts=(root+low+high)%3;o.seed=std::uint64_t(style*10000+root*100+low*10+high);o.feel=style==2?(root+low)%4:-1;
        S result;B roles;int family=-1,actualScale=-1;check(C::compose(o,result,family,actualScale,nullptr,&roles),"Range/feel request failed");++examples;
        check(roles.valid()&&roles.matches(result,root,bars)&&result.notes.size()<=512,"Generated roles do not match the actual output");
        for(auto n:roles.melody)check(n.key>=(low+1)*12&&n.key<=(high+2)*12-1&&C::inScale(n.key,root,actualScale),"Melody escaped the octave range or scale");
        for(auto n:roles.chords)check(style==19&&roles.feel>=4?(n.key>=24&&n.key<=71):(n.key>=44&&n.key<=68),"Melody range moved a chord note");
        if(style==2)check(roles.feel==o.feel&&result.name.find(C::milwaukeeFeels[std::size_t(o.feel)])!=std::string::npos,"Explicit Milwaukee feel was ignored");
    }
    int variations=0;
    for(int style=0;style<20;++style)for(int root=0;root<12;++root)for(int bars:{4,8,16}){
        C::Options base;base.style=style;base.root=root;base.bars=bars;base.seed=11;base.feel=style==2||style==19?1:-1;
        S initial;B anchor;int family=0,scale=0;check(C::compose(base,initial,family,scale,nullptr,&anchor),"Variation base failed");
        for(bool lock:{false,true})for(int strength:{0,10,25,50,75,100}){
            auto o=base;o.seed=42;o.variation=strength;o.lockChords=lock;S next,again;B roles,repeated;
            check(C::compose(o,next,family,scale,&anchor,&roles),"Variation/lock generation failed");++variations;
            check(roles.matches(next,root,bars),"Varied roles do not match MIDI");
            if(lock)check(B::sameNotes(anchor.chords,roles.chords),"Chord lock changed pitch, timing, duration or velocity");
            if(strength==0)check(B::sameNotes(initial.notes,next.notes),"Zero variation changed a compatible composition");
            check(C::compose(o,again,family,scale,&roles,&repeated)&&B::sameNotes(next.notes,again.notes),"Repeating a seed/settings drifted the variation");
            if(strength>0)check(!B::sameNotes(anchor.melody,roles.melody),"Positive variation failed to develop the melody");
        }
        auto o=base;o.lockChords=true;o.lowOctave=3;o.highOctave=3;o.variation=0;S low;B lowRoles;
        check(C::compose(o,low,family,scale,&anchor,&lowRoles)&&B::sameNotes(anchor.chords,lowRoles.chords),"Low melody range moved locked chords");
        for(auto n:lowRoles.melody)check(n.key>=48&&n.key<=59,"Retained melody was not folded to its new octave");
        S sentinel;sentinel.name="Unchanged";o.root=(root+1)%12;check(!C::compose(o,sentinel,family,scale,&anchor)&&sentinel.name=="Unchanged","Locked key change partially replaced output");
        o=base;o.lockChords=true;o.bars=bars==4?8:4;check(!C::compose(o,sentinel,family,scale,&anchor),"Locked length change accepted");
        o=base;o.lockChords=true;o.scale=anchor.scaleId==1?2:1;check(!C::compose(o,sentinel,family,scale,&anchor),"Locked incompatible scale accepted");
    }
    int transpositions=0;
    for(int style=0;style<20;++style)for(int root=0;root<12;++root){
        C::Options options;options.style=style;options.root=root;options.seed=23;S original;B originalRoles;int family=0,scale=0;check(C::compose(options,original,family,scale,nullptr,&originalRoles),"Register fixture failed");
        for(int low:{2,3,4,6}){options.lowOctave=low;options.highOctave=low+1;S shifted;B shiftedRoles;check(C::compose(options,shifted,family,scale,nullptr,&shiftedRoles),"Whole-octave transposition failed");++transpositions;
            check(B::sameNotes(originalRoles.chords,shiftedRoles.chords)&&originalRoles.melody.size()==shiftedRoles.melody.size(),"Melody octave selection changed chord notes or rhythm");
            for(std::size_t i=0;i<originalRoles.melody.size();++i){auto a=originalRoles.melody[i],b=shiftedRoles.melody[i];check(a.tick==b.tick&&a.duration==b.duration&&a.velocity==b.velocity&&int(b.key)==int(a.key)+(low-5)*12,"Melody did not shift consistently, including its ending");}
        }
    }
    C::Options o;S initial;B basis;int family=0,scale=0;check(C::compose(o,initial,family,scale,nullptr,&basis),"Validation fixture failed");
    auto changed=initial;changed.notes.front().velocity=std::uint8_t(changed.notes.front().velocity==100?99:100);check(!basis.matches(changed,o.root,o.bars),"Manual velocity edit was ignored by role matching");
    for(int field=0;field<8;++field){auto bad=o;if(field==0)bad.feel=8;if(field==1)bad.feel=-2;if(field==2)bad.lowOctave=1;if(field==3)bad.highOctave=8;if(field==4){bad.lowOctave=6;bad.highOctave=5;}if(field==5)bad.variation=-1;if(field==6)bad.variation=101;if(field==7){bad.lockChords=true;bad.parts=1;}check(!C::valid(bad),"Malformed composition controls accepted");}
    for(int style=-1;style<21;++style){C::Options bad;bad.style=style;bad.feel=7;check(C::valid(bad)==(style==19),"Flint-only feels leaked to another genre");C::setStyle(bad,6);check(bad.feel==-1&&C::valid(bad),"Leaving an extended Flint feel failed to reset the selector");}
    o.lockChords=true;S sentinel;sentinel.name="Unchanged";check(!C::compose(o,sentinel,family,scale)&&sentinel.name=="Unchanged","Chord lock invented an unavailable anchor");
    std::cout<<"PASS "<<checks<<" composer-control checks / "<<examples<<" range/genre/key requests / "<<variations<<" variation and chord-lock requests / "<<transpositions<<" exact octave shifts; explicit feels, exact chord roles, seed idempotence, range folding and invalid-input retention.\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
