#pragma once
#include "LoopBank.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace gba::loops {
// Plays, transposes, crops and repeats existing Sound-generated source takes.
// Random selection belongs to the UI. No notes or melodies are composed here.
class Player {
public:
    static constexpr int channel=16;
    struct Recipe {int clip=0,root=0,bars=4;};
    struct Event {int sample=0;std::uint8_t key=60,velocity=0;bool on=false;};
    struct Block {std::array<Event,1024> events{};int count=0;};
    Player(){select(0,0,4);}
    Recipe recipe() const noexcept {return decode(selection.load());}
    void select(int clip,int root,int bars) noexcept {
        clip=std::clamp(clip,0,int(clips.size())-1);root=std::clamp(root,0,11);
        const int length=bars==16?2:bars==8?1:0;
        const auto serial=revision.fetch_add(1)+1;
        selection.store((serial<<24)|std::uint64_t(clip)|(std::uint64_t(root)<<16)|(std::uint64_t(length)<<20));
    }
    void play(bool value) noexcept {requested.store(value);}
    bool playing() const noexcept {return requested.load();}
    void setTempo(double value) noexcept {
        if(std::isfinite(value)){tempo.store(std::clamp(value,40.0,240.0));++revision;}
    }
    double manualTempo() const noexcept {return tempo.load();}
    void setFollowTempo(bool value) noexcept {follow.store(value);++revision;}
    bool followsTempo() const noexcept {return follow.load();}
    std::uint64_t changeRevision() const noexcept {return revision.load();}
    float position() const noexcept {return displayedPosition.load();}
    void prepare(double sampleRate) noexcept {rate=std::isfinite(sampleRate)&&sampleRate>0?sampleRate:48000;resetAudio();}
    void resetAudio() noexcept {held.fill(false);wasPlaying=false;phase=elapsed=0;eventIndex=0;applied=0;displayedPosition=0;}
    const Block& process(int samples,double hostTempo=0) noexcept {
        block.count=0;
        const auto packed=selection.load();const auto next=decode(packed);
        const bool want=requested.load();
        if(packed!=applied||want!=wasPlaying){release(0);phase=elapsed=0;eventIndex=0;applied=packed;current=next;wasPlaying=want;}
        if(!want||samples<=0){displayedPosition=0;return block;}
        const double bpm=follow.load()&&std::isfinite(hostTempo)&&hostTempo>=40&&hostTempo<=240?hostTempo:tempo.load();
        const double step=bpm/(60*rate);
        const double window=current.bars==4?16.0:32.0;
        const auto& source=clips[std::size_t(current.clip)];
        int offset=0;
        while(offset<samples) {
            const bool has=eventIndex<source.events.size()&&double(source.events[eventIndex].tick)/ticksPerBeat<window;
            const double nextBeat=has?double(source.events[eventIndex].tick)/ticksPerBeat:window;
            const double distance=std::max(0.0,std::ceil((nextBeat-phase)/step-1e-7));
            if(distance>=samples-offset){const auto amount=samples-offset;phase+=amount*step;elapsed+=amount*step;offset=samples;break;}
            const int advance=int(distance);phase+=advance*step;elapsed+=advance*step;offset+=advance;
            if(!has){release(offset);phase-=window;if(phase<0)phase=0;eventIndex=0;}
            else {
                const auto e=source.events[eventIndex++];
                int transpose=(current.root-source.root+12)%12;if(transpose>6)transpose-=12;
                const int key=std::clamp(int(e.key)+transpose,0,127);
                if(!append({offset,std::uint8_t(key),e.velocity,e.on})) {
                    // Oversized host blocks cannot overrun the fixed event buffer
                    // or strand a loop-owned note. No heap work on this path.
                    block.count=0;for(int k=0;k<128;++k)block.events[std::size_t(block.count++)]={0,std::uint8_t(k),0,false};
                    held.fill(false);requested=false;wasPlaying=false;break;
                }
                held[std::size_t(key)]=e.on;
            }
        }
        displayedPosition.store(float(std::fmod(elapsed,double(current.bars*4))));return block;
    }
private:
    static Recipe decode(std::uint64_t value) noexcept {
        return {std::clamp(int(value&65535),0,int(clips.size())-1),int((value>>16)&15)%12,((value>>20)&3)==2?16:((value>>20)&3)==1?8:4};
    }
    bool append(Event e) noexcept {if(block.count>=int(block.events.size())-128)return false;block.events[std::size_t(block.count++)]=e;return true;}
    void release(int sample) noexcept {for(int k=0;k<128;++k)if(held[std::size_t(k)]){block.events[std::size_t(block.count++)]={sample,std::uint8_t(k),0,false};held[std::size_t(k)]=false;}}
    std::atomic<std::uint64_t> selection{0},revision{0};
    std::atomic<bool> requested{false},follow{true};
    std::atomic<double> tempo{120};std::atomic<float> displayedPosition{0};
    double rate=48000,phase=0,elapsed=0;std::size_t eventIndex=0;
    std::uint64_t applied=0;bool wasPlaying=false;Recipe current;std::array<bool,128> held{};Block block;
};
}
