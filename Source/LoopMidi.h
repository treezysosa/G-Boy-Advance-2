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
    return writeEditedLoopMidi(gba::loops::copyFactorySequence(gba::loops::clips[std::size_t(r.clip)]),r,bpm,result);
}
