#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include "loops/LoopPlayer.h"
#include "loops/LoopRegion.h"

using ExistingLoopNotes = gba::loops::LoopRegion;
inline bool editedLoopNotes(const gba::loops::EditableSequence& source,gba::loops::Player::Recipe r,ExistingLoopNotes& output){
    return gba::loops::renderLoopRegion(source,r.root,r.bars==16?16:r.bars==8?8:4,output);
}
inline bool writeEditedLoopMidi(const gba::loops::EditableSequence& source,gba::loops::Player::Recipe r,double bpm,juce::MemoryBlock& result){
    ExistingLoopNotes notes;if(!editedLoopNotes(source,r,notes))return false;bpm=std::isfinite(bpm)?std::clamp(bpm,40.0,240.0):120;
    juce::MidiMessageSequence sequence;sequence.addEvent(juce::MidiMessage::tempoMetaEvent(int(60000000/bpm)));sequence.addEvent(juce::MidiMessage::timeSignatureMetaEvent(notes.numerator,notes.denominator));
    for(const auto& n:notes.notes){auto on=juce::MidiMessage::noteOn(1,int(n.key),n.velocity);on.setTimeStamp(n.tick);sequence.addEvent(on);auto off=juce::MidiMessage::noteOff(1,int(n.key));off.setTimeStamp(n.tick+n.duration);sequence.addEvent(off);}
    auto end=juce::MidiMessage::endOfTrack();end.setTimeStamp(notes.endTick);sequence.addEvent(end);sequence.updateMatchedPairs();juce::MidiFile file;file.setTicksPerQuarterNote(gba::loops::ticksPerBeat);file.addTrack(sequence);juce::MemoryOutputStream bytes;if(!file.writeTo(bytes))return false;result=bytes.getMemoryBlock();return true;
}

// Export only the selected source transcription and its playback edits.
inline bool writeExistingLoopMidi(gba::loops::Player::Recipe r,double bpm,juce::MemoryBlock& result){
    if(r.imported)return false;
    r.clip=std::clamp(r.clip,0,int(gba::loops::clips.size())-1);r.root=std::clamp(r.root,0,11);r.bars=r.bars==16?16:r.bars==8?8:4;
    bpm=std::isfinite(bpm)?std::clamp(bpm,40.0,240.0):120;
    const auto& clip=gba::loops::clips[std::size_t(r.clip)];juce::MidiMessageSequence sequence;
    const double end=r.bars*4*gba::loops::ticksPerBeat;
    sequence.addEvent(juce::MidiMessage::tempoMetaEvent(int(60000000/bpm)));sequence.addEvent(juce::MidiMessage::timeSignatureMetaEvent(4,4));
    int shift=(r.root-clip.root+12)%12;if(shift>6)shift-=12;
    for(int repeat=0;repeat<(r.bars==16?2:1);++repeat)for(const auto& note:clip.notes){
        const double tick=note.tick+repeat*32*gba::loops::ticksPerBeat;if(tick>=end)continue;
        auto on=juce::MidiMessage::noteOn(1,std::clamp(int(note.key)+shift,0,127),note.velocity);on.setTimeStamp(tick);sequence.addEvent(on);
        auto off=juce::MidiMessage::noteOff(1,std::clamp(int(note.key)+shift,0,127));off.setTimeStamp(std::min(end,tick+note.duration));sequence.addEvent(off);
    }
    auto endMessage=juce::MidiMessage::endOfTrack();endMessage.setTimeStamp(end);sequence.addEvent(endMessage);sequence.updateMatchedPairs();
    juce::MemoryOutputStream bytes;juce::MidiFile file;file.setTicksPerQuarterNote(gba::loops::ticksPerBeat);file.addTrack(sequence);
    if(!file.writeTo(bytes))return false;result=bytes.getMemoryBlock();return true;
}
