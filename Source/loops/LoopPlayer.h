#pragma once
#include "LoopBank.h"
#include "EditableSequence.h"
#include <mutex>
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
    struct Recipe {int clip=0,root=0,bars=4;bool imported=false;};
    struct Event {int sample=0;std::uint8_t key=60,velocity=0;bool on=false,allOff=false;};
    struct Block {std::array<Event,1024> events{};int count=0;};
    Player(){select(0,0,4);}
    Recipe recipe() const noexcept {return decode(selection.load());}
    void select(int clip,int root,int bars) noexcept {
        clip=std::clamp(clip,0,int(clips.size())-1);root=std::clamp(root,0,11);
        const int length=bars==16?2:bars==8?1:0;
        const auto serial=revision.fetch_add(1)+1;
        selection.store((serial<<24)|std::uint64_t(clip)|(std::uint64_t(root)<<16)|(std::uint64_t(length)<<20));
    }
    // Non-audio methods own all storage. The callback borrows only a protected
    // immutable pointer; retirement and destruction never happen in process().
    bool setCustom(EditableSequence value) {
        if(!value.finish())return false;
        std::lock_guard lock(sourceMutex);value.serial=++customSerial;
        auto next=std::make_shared<const EditableSequence>(std::move(value));
        if(customOwner)retired.push_back(std::move(customOwner));customOwner=std::move(next);published.store(customOwner.get());
        const auto* reading=hazard.load();std::erase_if(retired,[&](const auto& old){return old.get()!=reading;});++revision;return true;
    }
    std::shared_ptr<const EditableSequence> customSnapshot() const {std::lock_guard lock(sourceMutex);return customOwner;}
    void clearCustom() {std::lock_guard lock(sourceMutex);published.store(nullptr);if(customOwner)retired.push_back(std::move(customOwner));const auto* reading=hazard.load();std::erase_if(retired,[&](const auto& old){return old.get()!=reading;});++revision;}
    void selectCustom(int root,int bars) noexcept {
        root=std::clamp(root,0,11);const int length=bars==16?2:bars==8?1:0;const auto serial=revision.fetch_add(1)+1;
        selection.store((serial<<24)|65535ULL|(std::uint64_t(root)<<16)|(std::uint64_t(length)<<20));
    }
    EditableSequence selectedSnapshot() const {
        const auto r=recipe();if(r.imported)if(auto s=customSnapshot())return *s;
        return copyFactorySequence(clips[std::size_t(r.clip)]);
    }
    double effectiveTempo() const noexcept {const double host=observedHostTempo.load();return follow.load()&&host>=40&&host<=240?host:tempo.load();}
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
    void resetAudio() noexcept {held.fill(false);wasPlaying=false;phase=elapsed=0;eventIndex=0;applied=appliedSource=0;displayedPosition=0;}
    const Block& process(int samples,double hostTempo=0) noexcept {
        block.count=0;observedHostTempo.store(std::isfinite(hostTempo)&&hostTempo>=40&&hostTempo<=240?hostTempo:0);
        const EditableSequence* editable=nullptr;do{editable=published.load();hazard.store(editable);}while(editable!=published.load());
        struct ClearHazard {std::atomic<const EditableSequence*>& value;~ClearHazard(){value.store(nullptr);}} clear{hazard};
        const auto packed=selection.load();const auto next=decode(packed);
        const bool want=requested.load();
        const auto sourceSerial=next.imported&&editable?editable->serial:0;
        if(packed!=applied||want!=wasPlaying||sourceSerial!=appliedSource){if(!release(0))return block;phase=elapsed=0;eventIndex=0;applied=packed;appliedSource=sourceSerial;current=next;wasPlaying=want;}
        if(next.imported&&!editable){requested=false;wasPlaying=false;displayedPosition=0;return block;}
        const double bpm=follow.load()&&std::isfinite(hostTempo)&&hostTempo>=40&&hostTempo<=240?hostTempo:tempo.load();
        lastTempo.store(bpm);if(!want||samples<=0){displayedPosition=0;return block;}
        const double step=bpm/(60*rate);
        const auto& source=clips[std::size_t(current.clip)];
        const std::span<const SourceEvent> events=current.imported?std::span<const SourceEvent>(editable->events):source.events;
        const double outputBeats=current.imported?double(current.bars*editable->barTicks())/ticksPerBeat:double(current.bars*4);
        const double window=current.imported?std::min(outputBeats,double(editable->lengthTicks)/ticksPerBeat):(current.bars==4?16.0:32.0);
        const int sourceRoot=current.imported?editable->root:source.root;
        int offset=0;
        while(offset<samples) {
            const bool has=eventIndex<events.size()&&double(events[eventIndex].tick)/ticksPerBeat<window;
            const double nextBeat=has?double(events[eventIndex].tick)/ticksPerBeat:window;
            const double distance=std::max(0.0,std::ceil((nextBeat-phase)/step-1e-7));
            if(distance>=samples-offset){const auto amount=samples-offset;phase+=amount*step;elapsed+=amount*step;offset=samples;break;}
            const int advance=int(distance);phase+=advance*step;elapsed+=advance*step;offset+=advance;
            if(!has){if(!release(offset))break;phase-=window;if(phase<0)phase=0;eventIndex=0;}
            else {
                const auto e=events[eventIndex++];
                int transpose=(current.root-sourceRoot+12)%12;if(transpose>6)transpose-=12;
                const int key=std::clamp(int(e.key)+transpose,0,127);
                if(!append({offset,std::uint8_t(key),e.velocity,e.on})) {
                    // Oversized host blocks cannot overrun the fixed event buffer
                    // or strand a loop-owned note. No heap work on this path.
                    stopOverflow();break;
                }
                held[std::size_t(key)]=e.on;
            }
        }
        displayedPosition.store(float(std::fmod(elapsed,outputBeats)));return block;
    }
private:
    static Recipe decode(std::uint64_t value) noexcept {
        return {std::clamp(int(value&65535),0,int(clips.size())-1),int((value>>16)&15)%12,((value>>20)&3)==2?16:((value>>20)&3)==1?8:4,(value&65535)==65535};
    }
    bool append(Event e) noexcept {if(block.count>=int(block.events.size())-129)return false;block.events[std::size_t(block.count++)]=e;return true;}
    void stopOverflow() noexcept {block.count=0;for(int k=0;k<128;++k)block.events[std::size_t(block.count++)]={0,std::uint8_t(k),0,false};if(current.imported)block.events[std::size_t(block.count++)]={0,0,0,false,true};held.fill(false);requested=false;wasPlaying=false;}
    bool release(int sample) noexcept {const int needed=int(std::count(held.begin(),held.end(),true))+(current.imported?1:0);if(block.count+needed>int(block.events.size())){stopOverflow();return false;}for(int k=0;k<128;++k)if(held[std::size_t(k)]){block.events[std::size_t(block.count++)]={sample,std::uint8_t(k),0,false};held[std::size_t(k)]=false;}if(current.imported)block.events[std::size_t(block.count++)]={sample,0,0,false,true};return true;}
    mutable std::mutex sourceMutex;
    std::shared_ptr<const EditableSequence> customOwner;
    std::vector<std::shared_ptr<const EditableSequence>> retired;
    std::atomic<const EditableSequence*> published{nullptr},hazard{nullptr};
    std::uint64_t customSerial=0;
    std::atomic<std::uint64_t> selection{0},revision{0};
    std::atomic<bool> requested{false},follow{true};
    std::atomic<double> tempo{120},lastTempo{120},observedHostTempo{0};std::atomic<float> displayedPosition{0};
    double rate=48000,phase=0,elapsed=0;std::size_t eventIndex=0;
    std::uint64_t applied=0,appliedSource=0;bool wasPlaying=false;Recipe current;std::array<bool,128> held{};Block block;
};
}
