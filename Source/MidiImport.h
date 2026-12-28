#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include "loops/EditableSequence.h"
#include <array>
#include <deque>
#include <cstring>

inline juce::Result readSuppliedMidi(const juce::File& file,gba::loops::EditableSequence& result) {
    using namespace gba::loops;
    if(!file.hasFileExtension("mid;midi")||!file.existsAsFile()||file.isSymbolicLink())return juce::Result::fail("Choose a regular .mid or .midi file.");
    if(file.getSize()<=0||file.getSize()>4*1024*1024)return juce::Result::fail("MIDI file must be between 1 byte and 4 MiB.");
    juce::FileInputStream input(file);juce::MemoryBlock bytes;input.readIntoMemoryBlock(bytes,4*1024*1024+1);
    if(!input.openedOk()||input.getStatus().failed()||bytes.getSize()>4*1024*1024)return juce::Result::fail("Could not read the complete MIDI file.");
    juce::MemoryInputStream stream(bytes,false);juce::MidiFile midi;
    if(!midi.readFrom(stream)||midi.getTimeFormat()<=0||midi.getNumTracks()<1||midi.getNumTracks()>256)return juce::Result::fail("Use a valid MIDI file with musical PPQ timing (SMPTE files are not supported).");
    const auto* raw=static_cast<const unsigned char*>(bytes.getData());
    if(bytes.getSize()<14||std::memcmp(raw,"MThd",4)!=0||raw[8]!=0||raw[9]>1)return juce::Result::fail("Use MIDI format 0 or 1; independent format-2 sequences must be exported separately.");
    EditableSequence next;next.name=file.getFileNameWithoutExtension().substring(0,160).toStdString();bool tempo=false,signature=false,key=false;int finalTick=0,totalNotes=0;
    struct Start {int tick;std::uint8_t velocity;};
    for(int track=0;track<midi.getNumTracks();++track){
        std::array<std::vector<Start>,16*128> held;std::array<std::size_t,16*128> consumed{};
        const auto* sequence=midi.getTrack(track);
        for(int i=0;i<sequence->getNumEvents();++i){
            const auto& message=sequence->getEventPointer(i)->message;const double scaled=message.getTimeStamp()*ticksPerBeat/double(midi.getTimeFormat());
            if(!std::isfinite(scaled)||scaled<0||scaled>EditableSequence::maxTicks)return juce::Result::fail("MIDI exceeds the 1024-quarter-note import limit.");
            const int tick=int(std::llround(scaled));finalTick=std::max(finalTick,tick);
            if(message.isTempoMetaEvent()&&!tempo){next.sourceTempo=60/message.getTempoSecondsPerQuarterNote();tempo=true;}
            if(message.isTimeSignatureMetaEvent()&&!signature){message.getTimeSignatureInfo(next.numerator,next.denominator);signature=true;}
            if(message.isKeySignatureMetaEvent()&&!key){
                const int sharps=message.getKeySignatureNumberOfSharpsOrFlats();next.minor=message.isKeySignatureMajorKey()==false;next.root=((sharps*7+(next.minor?9:0))%12+12)%12;next.keyKnown=true;key=true;
            }
            if(!message.isNoteOnOrOff())continue;
            if(message.getChannel()<1||message.getChannel()>16||message.getNoteNumber()<0||message.getNoteNumber()>127)return juce::Result::fail("Invalid MIDI note or channel.");
            const auto index=std::size_t((message.getChannel()-1)*128+message.getNoteNumber());auto& starts=held[index];
            if(message.isNoteOn()){if(++totalNotes>EditableSequence::maxNotes)return juce::Result::fail("MIDI exceeds the 4096-note import limit.");starts.push_back({tick,std::uint8_t(message.getVelocity())});if(starts.size()>EditableSequence::maxNotes)return juce::Result::fail("Too many overlapping notes.");}
            else if(consumed[index]<starts.size()){
                const auto start=starts[consumed[index]++];if(tick<=start.tick)continue;
                next.notes.push_back({start.tick,tick-start.tick,std::uint8_t(message.getNoteNumber()),start.velocity});
                if(next.notes.size()>EditableSequence::maxNotes)return juce::Result::fail("MIDI exceeds the 4096-note import limit.");
            }
        }
        for(std::size_t k=0;k<held.size();++k)if(consumed[k]!=held[k].size())return juce::Result::fail("A MIDI note is missing its note-off. Export a complete MIDI region and try again.");
    }
    if(next.notes.empty())return juce::Result::fail("This MIDI file contains no complete note events.");
    if(next.numerator<1||next.numerator>32||next.denominator<1||next.denominator>32||(next.denominator&(next.denominator-1)))return juce::Result::fail("Unsupported time signature.");
    const int bar=next.barTicks();next.lengthTicks=std::max(bar,((finalTick+bar-1)/bar)*bar);
    if(!next.finish())return juce::Result::fail("The MIDI note data or tempo is outside the supported limits.");
    result=std::move(next);return juce::Result::ok();
}

inline juce::ValueTree editableMidiState(const gba::loops::EditableSequence& source){
    juce::ValueTree tree("MIDI_SOURCE");tree.setProperty("name",juce::String(source.name),nullptr);tree.setProperty("length",source.lengthTicks,nullptr);tree.setProperty("numerator",source.numerator,nullptr);tree.setProperty("denominator",source.denominator,nullptr);tree.setProperty("root",source.root,nullptr);tree.setProperty("minor",source.minor,nullptr);tree.setProperty("keyKnown",source.keyKnown,nullptr);tree.setProperty("tempo",source.sourceTempo,nullptr);tree.setProperty("origin",source.origin,nullptr);tree.setProperty("scale",source.scaleId,nullptr);
    tree.setProperty("rootReference",source.rootReference,nullptr);
    for(const auto& n:source.notes){juce::ValueTree note("N");note.setProperty("t",n.tick,nullptr);note.setProperty("d",n.duration,nullptr);note.setProperty("k",int(n.key),nullptr);note.setProperty("v",int(n.velocity),nullptr);tree.addChild(note,-1,nullptr);}return tree;
}
inline bool readEditableMidiState(const juce::ValueTree& tree,gba::loops::EditableSequence& source){
    if(!tree.hasType("MIDI_SOURCE")||tree.getNumChildren()>gba::loops::EditableSequence::maxNotes)return false;
    gba::loops::EditableSequence s;s.name=tree.getProperty("name").toString().toStdString();s.lengthTicks=int(tree.getProperty("length"));s.numerator=int(tree.getProperty("numerator",4));s.denominator=int(tree.getProperty("denominator",4));s.root=int(tree.getProperty("root",0));s.minor=bool(tree.getProperty("minor",false));s.keyKnown=bool(tree.getProperty("keyKnown",false));s.sourceTempo=double(tree.getProperty("tempo",120));s.origin=int(tree.getProperty("origin",0));s.scaleId=int(tree.getProperty("scale",0));
    const auto reference=tree.getProperty("rootReference",-1);const auto text=reference.toString();if(reference.isBool()||(!reference.isInt()&&!reference.isInt64()&&!reference.isString())||text!=juce::String(text.getIntValue()))return false;s.rootReference=text.getIntValue();
    for(const auto& n:tree){if(!n.hasType("N"))return false;const int key=int(n.getProperty("k",-1)),vel=int(n.getProperty("v",0));if(key<0||key>127||vel<1||vel>127)return false;s.notes.push_back({int(n.getProperty("t",-1)),int(n.getProperty("d",0)),std::uint8_t(key),std::uint8_t(vel)});}
    if(!s.finish())return false;source=std::move(s);return true;
}
