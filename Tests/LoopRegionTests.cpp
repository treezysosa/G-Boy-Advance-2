#include "loops/LoopRegion.h"
#include "loops/LoopPlayer.h"
#include <iostream>
#include <set>
#include <tuple>
#include <stdexcept>
using namespace gba::loops;
namespace {
struct Event {int sample,key,velocity;bool on;};
std::vector<Event> collect(Player& player,int samples){
    std::array<bool,128> held{};std::vector<Event> events;
    for(int offset=0;offset<samples;){const int count=std::min(257,samples-offset);const auto& block=player.process(count);for(int i=0;i<block.count;++i){const auto e=block.events[std::size_t(i)];const int at=offset+e.sample;if(at>=samples)continue;if(e.allOff){for(int key=0;key<128;++key)if(held[std::size_t(key)]){events.push_back({at,key,0,false});held[std::size_t(key)]=false;}}else if(e.on){held[e.key]=true;events.push_back({at,e.key,e.velocity,true});}else if(held[e.key]){held[e.key]=false;events.push_back({at,e.key,0,false});}}offset+=count;}
    std::stable_sort(events.begin(),events.end(),[](const auto& a,const auto& b){return std::tie(a.sample,a.key,a.on,a.velocity)<std::tie(b.sample,b.key,b.on,b.velocity);});return events;
}
}
int main(){try{
    int checks=0;auto check=[&](bool okay,const char* message){++checks;if(!okay)throw std::runtime_error(message);};int regions=0;
    for(const auto& clip:clips)for(int root=0;root<12;++root)for(int bars:{4,8,16}){
        const auto source=copyFactorySequence(clip);LoopRegion output;check(renderLoopRegion(source,root,bars,output,EditableSequence::maxNotes),"Valid library region failed");
        check(output.endTick==bars*3840&&output.numerator==4&&output.denominator==4&&!output.notes.empty(),"Region lost its length/meter/notes");
        for(auto n:output.notes)check(n.tick>=0&&n.duration>0&&n.tick+n.duration<=output.endTick&&n.key<=127&&n.velocity>0&&n.velocity<=127,"Invalid performed-region note");
        ++regions;
    }
    // Observe actual Player output rather than duplicating the projection math.
    for(int clip:{0,12,80,140,150,159})for(int root:{0,6,11})for(int bars:{4,8,16}){
        auto source=copyFactorySequence(clips[std::size_t(clip)]);LoopRegion region;check(renderLoopRegion(source,root,bars,region),"Player fixture projection failed");
        source.notes=region.notes;source.root=root;source.lengthTicks=region.endTick;check(source.finish(),"Projected player source invalid");
        Player original,projected;original.prepare(9600);projected.prepare(9600);original.setFollowTempo(false);projected.setFollowTempo(false);original.setTempo(120);projected.setTempo(120);original.select(clip,root,bars);check(projected.setCustom(source),"Projected source publication failed");projected.selectCustom(root,bars);original.play(true);projected.play(true);
        const auto before=collect(original,region.endTick*5),after=collect(projected,region.endTick*5);check(before.size()==after.size(),"Projection changed the audible MIDI event count");
        for(std::size_t i=0;i<before.size();++i)check(before[i].key==after[i].key&&before[i].velocity==after[i].velocity&&before[i].on==after[i].on&&std::abs(before[i].sample-after[i].sample)<=1,"Projection changed actual MIDI timing/pitch/velocity");
    }
    for(int clip:{0,80,159})for(int root=0;root<12;++root){
        const auto raw=copyFactorySequence(clips[std::size_t(clip)]);LoopRegion region;check(renderLoopRegion(raw,6,4,region),"Anchored fixture projection failed");auto edited=raw;edited.notes=region.notes;edited.lengthTicks=region.endTick;edited.rootReference=raw.root;edited.root=6;check(edited.finish(),"Anchored fixture invalid");
        Player original,changed;original.prepare(9600);changed.prepare(9600);original.setFollowTempo(false);changed.setFollowTempo(false);original.setTempo(120);changed.setTempo(120);original.select(clip,root,4);check(changed.setCustom(edited),"Anchored source publication failed");changed.selectCustom(root,4);original.play(true);changed.play(true);const auto a=collect(original,76800),b=collect(changed,76800);check(a.size()==b.size(),"Changing key after editing changed event count");for(std::size_t i=0;i<a.size();++i)check(a[i].key==b[i].key&&a[i].on==b[i].on&&std::abs(a[i].sample-b[i].sample)<=1,"A transposed edit lost its original register on key changes");
    }
    EditableSequence source;source.lengthTicks=4800;source.notes={{0,960,60,100},{960,480,64,80},{3840,960,67,90}};check(source.finish(),"Basic projection fixture invalid");LoopRegion region;check(renderLoopRegion(source,2,4,region)&&region.notes.size()==10&&region.notes.back().tick==14400&&region.notes.back().key==62&&region.notes.back().duration==960,"Partial final repetition was not clipped/transposed correctly");
    source.numerator=3;source.denominator=4;check(renderLoopRegion(source,0,4,region)&&region.endTick==11520,"Imported 3/4 meter was lost");
    source.lengthTicks=1;source.notes={{0,1,60,100}};source.numerator=4;LoopRegion unchanged;unchanged.endTick=123;check(!renderLoopRegion(source,0,4,unchanged,4096)&&unchanged.endTick==123&&unchanged.notes.empty(),"Oversized repeated region partially changed output");
    source.notes.clear();check(renderLoopRegion(source,0,4,region,4096)&&region.notes.empty()&&region.endTick==15360,"Empty loops cannot be edited");
    for(int field=0;field<5;++field){auto bad=source;if(field==0)bad.denominator=3;if(field==1)bad.lengthTicks=0;if(field==2)bad.root=12;check(!renderLoopRegion(bad,field==3?12:0,field==4?7:4,unchanged),"Invalid region was accepted");}
    std::cout<<"PASS "<<checks<<" performed-region checks / "<<regions<<" library/key/length combinations; actual Player MIDI equivalence, clipping, meter, empty and bounded regions.\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
