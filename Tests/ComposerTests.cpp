#include "loops/Composer.h"
#include "loops/LoopBank.h"
#include "loops/EditHistory.h"
#include <chrono>
#include <iostream>
#include <set>
#include <tuple>
#include <stdexcept>
using C=gba::loops::Composer;
int main(){try{
 int checks=0;auto check=[&](bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);};
 std::set<std::uint64_t> unique;std::size_t total=0;double worst=0;int examples=0;
 check(C::styles.size()==gba::loops::styles.size(),"Genre count differs from library UI");for(std::size_t i=0;i<C::styles.size();++i)check(C::styles[i].name==gba::loops::styles[i],"Genre indices changed");
 for(int style=0;style<20;++style)for(int scale=0;scale<9;++scale)for(int root=0;root<12;++root)for(int bars:{4,8,16}){
  C::Options o;o.style=style;o.scale=scale;o.root=root;o.bars=bars;o.seed=std::uint64_t(style*10000+scale*1000+root*20+bars);o.density=(root*9)%101;o.complexity=(scale*17)%101;o.swing=root*5;o.parts=(root+scale)%3;
  gba::loops::EditableSequence s;int actualStyle=-1,actualScale=-1;const auto begin=std::chrono::steady_clock::now();check(C::compose(o,s,actualStyle,actualScale),"Composition failed for valid controls");worst=std::max(worst,std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count());++examples;total+=s.notes.size();
  check(s.origin==2&&s.scaleId==actualScale&&s.keyKnown&&s.root==root&&s.lengthTicks==bars*3840&&!s.notes.empty()&&s.notes.size()<=512,"Composition lost origin/key/length or exceeded note budget");
  check(actualStyle==style&&actualScale>=1&&actualScale<=8,"Resolved genre/scale invalid");
  int later=0;for(const auto& n:s.notes){check(C::inScale(n.key,root,actualScale)&&n.tick>=0&&n.duration>0&&n.tick+n.duration<=s.lengthTicks&&n.velocity>0&&n.velocity<=127,"Out-of-scale or invalid note");later+=n.tick>=s.lengthTicks/2;if(o.parts==1)check(n.key>=72,"Melody-only output contains chord-register notes");if(o.parts==2)check(n.key<=68,"Chords-only output contains melody-register notes");}check(later>0,"Composition stops halfway through requested bars");
  gba::loops::EditableSequence again;int a=0,b=0;check(C::compose(o,again,a,b)&&C::fingerprint(s)==C::fingerprint(again)&&s.name==again.name,"Same seed/settings did not reproduce exact notes");
  for(std::size_t i=0;i<s.notes.size();++i)check(s.notes[i].velocity==again.notes[i].velocity,"Same seed changed velocity");
  if(bars==16){std::multiset<std::tuple<int,int,int>> first,second;for(auto n:s.notes)(n.tick<30720?first:second).emplace(n.tick%30720,n.duration,n.key);if(o.parts!=2)check(first!=second,"16 bars merely repeated the first eight bars");}
 }
 for(std::uint64_t seed=0;seed<1000;++seed){C::Options o;o.style=-1;o.seed=seed;gba::loops::EditableSequence s;int a=0,b=0;check(C::compose(o,s,a,b),"All-genres composition failed");unique.insert(C::fingerprint(s));}
 check(unique.size()==1000,"Different default seeds produced duplicate pitch/timing results");
 C::Options bad;gba::loops::EditableSequence output;output.name="Unchanged";int a=0,b=0;for(int field=0;field<9;++field){auto o=bad;if(field==0)o.style=20;if(field==1)o.scale=9;if(field==2)o.root=12;if(field==3)o.bars=7;if(field==4)o.density=-1;if(field==5)o.complexity=101;if(field==6)o.swing=61;if(field==7)o.parts=3;if(field==8)o.root=-1;check(!C::compose(o,output,a,b)&&output.name=="Unchanged","Invalid request partially changed output");}
 gba::loops::EditableSequence first,second;bad.root=2;bad.bars=4;check(C::compose(bad,first,a,b),"History fixture failed");gba::loops::EditHistory h;h.remember(first,2,4);bad.root=7;bad.bars=16;bad.seed=99;check(C::compose(bad,second,a,b),"Second history fixture failed");int key=0,bars=0;check(h.undo(second,7,16,output,key,bars)&&key==2&&bars==4&&C::fingerprint(output)==C::fingerprint(first),"Undo lost composition key, bars or notes");check(h.redo(output,2,4,first,key,bars)&&key==7&&bars==16&&C::fingerprint(first)==C::fingerprint(second),"Redo lost composition key, bars or notes");
 std::cout<<"PASS "<<checks<<" composer checks / "<<examples<<" combinations / "<<total<<" notes; 1000 unique seeds; worst measured generation "<<worst<<" us (host-specific).\n";
 return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
