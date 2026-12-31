#include "loops/LoopPlayer.h"
#include "loops/LoopSelection.h"
#include <iostream>
#include <set>
#include <stdexcept>
#include <tuple>
#include <vector>
#include <limits>
#include <thread>
extern std::atomic<bool> trackAllocations;
extern std::atomic<int> allocations;

namespace {
int checks=0;
void check(bool ok,const char* text){++checks;if(!ok)throw std::runtime_error(text);}
using Stamp=std::tuple<long long,int,int,bool>;
std::vector<Stamp> capture(int clip,int root,int bars,double rate,double bpm,int chunk){
    gba::loops::Player player;player.prepare(rate);player.select(clip,root,bars);player.setTempo(bpm);player.setFollowTempo(false);player.play(true);
    const auto total=static_cast<long long>(std::ceil(bars*4*60/bpm*rate));std::vector<Stamp> events;
    for(long long at=0;at<total;at+=chunk){const int n=int(std::min<long long>(chunk,total-at));const auto& out=player.process(n);
        for(int i=0;i<out.count;++i){const auto e=out.events[std::size_t(i)];check(e.sample>=0&&e.sample<n,"Loop MIDI escaped its audio block");events.emplace_back(at+e.sample,e.key,e.velocity,e.on);}}
    return events;
}
}
int main(){try {
    using namespace gba::loops;
    std::array<int,styles.size()> counts{};std::set<std::string_view> ids;
    for(const auto& clip:clips){check(clip.style>=0&&clip.style<int(styles.size()),"Unknown loop style");++counts[std::size_t(clip.style)];check(ids.insert(clip.id).second,"Duplicate loop identity");check(clip.notes.size()>=4,"Empty source melody");
        int previous=-1;for(const auto& n:clip.notes){check(n.tick>=previous&&n.duration>0&&n.tick+n.duration<=clip.lengthTicks,"Invalid source timing");check(n.key<=127&&n.velocity>0&&n.velocity<128,"Invalid source pitch or velocity");previous=n.tick;}
        previous=-1;for(const auto& e:clip.events){check(e.tick>=previous,"Source MIDI is not sorted");previous=e.tick;}}
    for(std::size_t i=0;i<counts.size();++i)check(counts[i]>=(i==20?5:6),"A requested genre has too few source takes");
    for(std::size_t clip=0;clip<clips.size();++clip)for(int root=0;root<12;++root)for(int bars:{4,8,16}){
        const auto out=capture(int(clip),root,bars,48000,120,257);int on=0;
        int shift=(root-clips[clip].root+12)%12;if(shift>6)shift-=12;
        std::multiset<int> actualKeys,expectedKeys;for(const auto& e:out)if(std::get<3>(e)){actualKeys.insert(std::get<1>(e));++on;}
        int expected=0;const int length=std::min(bars*3840,clips[clip].lengthTicks);for(int start=0;start<bars*3840;start+=length)for(auto note:clips[clip].notes)if(note.tick<length){++expected;expectedKeys.insert(int(note.key)+shift);}
        check(on==expected,"Loop length lost or invented source notes");check(actualKeys==expectedKeys,"Transposition changed an interval or inserted a note");
    }
    for(double rate:{44100.,48000.,96000.})for(double bpm:{40.,89.,120.,173.,240.})for(int bars:{4,8,16}){
        const auto a=capture(3,7,bars,rate,bpm,64),b=capture(3,7,bars,rate,bpm,1549);check(a.size()==b.size(),"Buffer size changed loop event count");
        for(std::size_t i=0;i<a.size();++i){check(std::get<1>(a[i])==std::get<1>(b[i])&&std::get<2>(a[i])==std::get<2>(b[i])&&std::get<3>(a[i])==std::get<3>(b[i]),"Buffer size changed the melody");check(std::abs(std::get<0>(a[i])-std::get<0>(b[i]))<=1,"Loop clock drifted across block boundaries");}
    }
    // Entire-source shuffle cycles: no note generation, and no early repeats.
    for(int family=-1;family<int(styles.size());++family){
        Selection picker;int current=-1;std::uint64_t rng=107;
        int size=0;for(const auto& c:clips)if(c.randomEligible&&(family<0||c.style==family))++size;
        for(int cycle=0;cycle<30;++cycle){std::set<int> heard;
            for(int i=0;i<size;++i){rng=rng*6364136223846793005ULL+1;const int next=picker.choose(family,current,rng);
                check(next!=current,"Random repeated the immediately preceding take");check(Selection::belongs(next,family),"Random crossed style boundaries");check(heard.insert(next).second,"Random repeated before exhausting its source set");
                check(picker.remaining(family)==size-i-1,"Shuffle progress is incorrect");current=next;
            }
        }
        Selection resumed=picker;for(int i=0;i<size*2;++i){rng=rng*6364136223846793005ULL+1;check(picker.choose(family,current,rng)==resumed.choose(family,current,rng),"Selection history did not survive copying/restoration");}
    }
    // Edit and publish existing source material without audio-thread allocation.
    auto edit=copyFactorySequence(clips[0]);const auto prior=edit.notes;
    std::uint64_t editSeed=73;auto nextIndex=[&](std::uint64_t bound){editSeed=editSeed*6364136223846793005ULL+1;return editSeed%bound;};
    check(edit.shufflePitches(nextIndex),"Existing-pitch edit failed");std::multiset<int> originalKeys,editedKeys;
    for(const auto& n:prior)originalKeys.insert(n.key);for(const auto& n:edit.notes)editedKeys.insert(n.key);check(originalKeys==editedKeys,"Pitch edit invented or removed notes");
    for(std::size_t i=0;i<prior.size();++i)check(prior[i].tick==edit.notes[i].tick&&prior[i].duration==edit.notes[i].duration&&prior[i].velocity==edit.notes[i].velocity,"Pitch shuffle changed source timing/dynamics");
    check(edit.shuffleChordBlocks(nextIndex),"Existing block edit failed");
    Player edited;check(edited.setCustom(edit),"Editable source publication failed");edited.selectCustom(edit.root,8);edited.prepare(48000);edited.play(true);
    int customOns=0;allocations=0;trackAllocations=true;for(int i=0;i<1000;++i){const auto& b=edited.process(257,120);for(int j=0;j<b.count;++j)if(b.events[std::size_t(j)].on)++customOns;}trackAllocations=false;
    check(customOns>0&&allocations==0,"Imported playback is silent or allocated on audio");edited.play(false);const auto& release=edited.process(64);bool panic=false;for(int i=0;i<release.count;++i)panic|=release.events[std::size_t(i)].allOff;check(panic,"Stopping supplied MIDI did not clear overlapping same-key holds");
    std::atomic<bool> publishing{true};std::thread publisher([&]{for(int i=0;i<2000;++i){auto s=edit;s.name="Existing source edit "+std::to_string(i);edited.setCustom(std::move(s));}publishing=false;});
    edited.play(true);while(publishing.load())edited.process(64,120);publisher.join();check(edited.customSnapshot()!=nullptr,"Concurrent source replacement lost its owner");
    // Cropping an existing source can leave only silence. Even an oversized
    // host block must bound the repeated channel-reset events at its wraps.
    auto silentCrop=copyFactorySequence(clips[0]);for(auto& n:silentCrop.notes)n.tick+=32*ticksPerBeat;silentCrop.lengthTicks=64*ticksPerBeat;silentCrop.numerator=1;silentCrop.denominator=32;
    Player cropped;check(cropped.setCustom(silentCrop),"Silent cropped source publication failed");cropped.prepare(48000);cropped.selectCustom(silentCrop.root,4);cropped.play(true);
    const auto& bounded=cropped.process(std::numeric_limits<int>::max(),240);check(!cropped.playing()&&bounded.count<=int(bounded.events.size()),"Silent imported wraps exceeded the event budget");check(bounded.count==129&&bounded.events[128].allOff,"Overflow did not release every imported note");
    Player p;p.prepare(48000);p.play(true);std::set<int> held;
    for(int n=0;n<10000&&held.empty();++n){const auto& out=p.process(64);for(int i=0;i<out.count;++i){const auto e=out.events[std::size_t(i)];if(e.on)held.insert(e.key);else held.erase(e.key);}}
    check(!held.empty(),"Source preview never played a note");p.play(false);const auto& stop=p.process(64);for(int i=0;i<stop.count;++i){const auto e=stop.events[std::size_t(i)];check(!e.on&&e.sample==0,"Stopping injected a new note");held.erase(e.key);}check(held.empty(),"Stop stranded a loop note");
    p.select(1,5,16);p.play(true);p.process(64);check(p.recipe().root==5&&p.recipe().bars==16,"Key or bar selection failed");p.setTempo(std::numeric_limits<double>::quiet_NaN());check(std::isfinite(p.manualTempo()),"Invalid tempo poisoned playback");
    p.process(std::numeric_limits<int>::max());check(!p.playing(),"Oversized block did not stop at the bounded event budget");
    allocations=0;trackAllocations=true;
    for(int n=0;n<20000;++n){if(n%100==0){p.select((n/100)%int(clips.size()),n%12,n%3==0?4:n%3==1?8:16);p.play(true);}p.process(257,89);}
    trackAllocations=false;check(allocations==0,"Real-time loop playback allocated heap memory");
    Player normal,host;normal.prepare(48000);host.prepare(48000);normal.setTempo(90);normal.setFollowTempo(false);host.setTempo(160);normal.play(true);host.play(true);
    for(int n=0;n<1000;++n){const auto& a=normal.process(257);const auto& b=host.process(257,90);check(a.count==b.count,"DAW tempo was ignored");for(int i=0;i<a.count;++i)check(a.events[std::size_t(i)].sample==b.events[std::size_t(i)].sample,"DAW tempo changed MIDI alignment");}
    std::cout<<"PASS "<<checks<<" existing-loop playback checks: "<<clips.size()<<" takes/"<<styles.size()<<" styles, 4/8/16 bars, twelve keys, three rates, tempo, stop, bounded blocks and partition invariance.\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
