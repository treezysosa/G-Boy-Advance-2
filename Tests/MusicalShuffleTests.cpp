#include "loops/MusicalShuffle.h"
#include "loops/LoopBank.h"
#include <iostream>
#include <random>
#include <set>
#include <stdexcept>
#include <tuple>
int main(){try{
 using namespace gba::loops;int checks=0;const auto check=[&](bool yes,const char* text){++checks;if(!yes)throw std::runtime_error(text);};
 EditableSequence s;s.lengthTicks=7680;s.notes={{0,7680,36,95},{0,3840,60,80},{0,3840,63,80},{0,3840,67,80},{480,240,72,100},{960,240,74,98},{1440,240,75,102},{1920,240,79,95},{2400,240,74,99},{2880,240,72,97},{3840,3840,56,80},{3840,3840,60,80},{3840,3840,63,80},{4320,240,75,100},{4800,240,79,98},{5280,240,80,102},{5760,240,75,95},{6240,240,79,99},{7200,480,72,97}};check(s.finish(),"Musical shuffle fixture invalid");
 const auto before=s.notes;std::vector<int> originalKeys;for(auto n:before)originalKeys.push_back(n.key);std::set<std::vector<int>> outcomes;
 for(int seed=0;seed<200;++seed){auto next=s;std::mt19937_64 random(seed);auto pick=[&](std::uint64_t bound){return random()%bound;};check(MusicalShuffle::apply(next,pick),"Movable melody did not shuffle");std::multiset<int> a,b;std::vector<int> keys;
  for(std::size_t i=0;i<before.size();++i){const auto& n=before[i];const auto& m=next.notes[i];a.insert(n.key);b.insert(m.key);keys.push_back(m.key);check(n.tick==m.tick&&n.duration==m.duration&&n.velocity==m.velocity,"Musical shuffle changed rhythm or dynamics");if(n.duration>=3840||i==0||i+1==before.size())check(n.key==m.key,"Musical shuffle moved held harmony, bass or endpoint");check(n.key/12==m.key/12,"Melody moved to another register");}
  check(a==b&&keys!=originalKeys,"Musical shuffle changed the pitch pool");outcomes.insert(keys);
 }
 check(outcomes.size()>150,"Shuffle produces too few distinct arrangements");
 std::mt19937_64 random(10);auto pick=[&](std::uint64_t bound){return random()%bound;};EditableSequence chords;chords.lengthTicks=3840;chords.notes={{0,3840,48,90},{0,3840,52,90},{0,3840,55,90}};chords.finish();check(!MusicalShuffle::apply(chords,pick),"Chord-only clip was silently voiced as random notes");
 EditableSequence repeated;repeated.lengthTicks=3840;for(int i=0;i<8;++i)repeated.notes.push_back({i*480,240,60,100});repeated.finish();check(!MusicalShuffle::apply(repeated,pick),"Repeated single pitch falsely reports a new melody");
 int changed=0;for(std::size_t i=160;i<clips.size();++i){auto clip=copyFactorySequence(clips[i]);const auto old=clip.notes;if(MusicalShuffle::apply(clip,pick))++changed;for(std::size_t n=0;n<old.size();++n)check(old[n].tick==clip.notes[n].tick&&old[n].duration==clip.notes[n].duration&&old[n].velocity==clip.notes[n].velocity,"Supplied reference rhythm was changed");}
 check(changed>=3,"Supplied melodic references cannot be shuffled");std::cout<<"PASS "<<checks<<" musical shuffle checks; "<<outcomes.size()<<" distinct arrangements; chord/bass/rhythm/register/endpoint protection and supplied reference coverage.\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
