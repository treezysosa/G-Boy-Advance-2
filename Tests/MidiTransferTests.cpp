#include "PluginProcessor.h"
#include "MidiImport.h"
#include "SoundFontFixture.h"
#include <iostream>
#include <set>

int runMidiTransferTests(){
    int checks=0;const auto check=[&](bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);};
    const auto folder=juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("gba2-midi-"+juce::Uuid().toString());check(folder.createDirectory().wasOk(),"MIDI test directory failed");
    {
        // An isolated triad is a protocol fixture, not a composed melody.
        juce::MidiMessageSequence notes;notes.addEvent(juce::MidiMessage::tempoMetaEvent(600000));notes.addEvent(juce::MidiMessage::timeSignatureMetaEvent(3,4));
        for(int key:{60,64,67}){auto on=juce::MidiMessage::noteOn(1,key,juce::uint8(90));on.setTimeStamp(0);notes.addEvent(on);auto off=juce::MidiMessage::noteOff(1,key);off.setTimeStamp(960);notes.addEvent(off);}
        auto end=juce::MidiMessage::endOfTrack();end.setTimeStamp(2880);notes.addEvent(end);juce::MidiFile file;file.setTicksPerQuarterNote(960);file.addTrack(notes);juce::MemoryOutputStream stream;check(file.writeTo(stream,0),"MIDI fixture encoding failed");const auto input=folder.getChildFile("Supplied triad.mid");check(input.replaceWithData(stream.getData(),stream.getDataSize()),"MIDI fixture write failed");
        gba::loops::EditableSequence source;check(readSuppliedMidi(input,source).wasOk(),"Supplied MIDI failed to parse");check(source.notes.size()==3&&source.sourceTempo==100&&source.numerator==3&&source.denominator==4&&source.lengthTicks==2880,"MIDI import lost polyphony, tempo or meter");
        const auto broken=folder.getChildFile("Broken.mid");check(broken.replaceWithText("invalid"),"Malformed fixture write failed");check(readSuppliedMidi(broken,source).failed(),"Malformed MIDI was accepted");
        auto processor=std::make_unique<GbaProcessor>(folder.getChildFile("App"));processor->setRateAndBufferSizeDetails(48000,257);processor->prepareToPlay(48000,257);
        check(processor->importLoopMidi(input).wasOk()&&processor->loopPlayer.recipe().imported,"MIDI import did not reach the processor");processor->loopPlayer.setFollowTempo(false);
        const auto original=processor->loopPlayer.customSnapshot();check(original&&original->notes.size()==3,"Imported source missing");check(processor->shuffleLoopMidi(false).failed(),"Chord-only source should preserve harmony and report no movable melody");
        const auto shuffled=processor->loopPlayer.customSnapshot();std::multiset<int> before,after;for(const auto& n:original->notes)before.insert(n.key);for(const auto& n:shuffled->notes)after.insert(n.key);check(before==after,"Shuffle invented or removed pitches");
        for(std::size_t i=0;i<original->notes.size();++i)check(original->notes[i].tick==shuffled->notes[i].tick&&original->notes[i].duration==shuffled->notes[i].duration&&original->notes[i].velocity==shuffled->notes[i].velocity,"Shuffle changed supplied rhythm or dynamics");
        check(processor->shuffleLoopMidi(true).wasOk(),"Chord block edit failed");
        juce::MemoryBlock state;processor->getStateInformation(state);auto restored=std::make_unique<GbaProcessor>(folder.getChildFile("Restored"));restored->setStateInformation(state.getData(),int(state.getSize()));
        check(restored->loopPlayer.recipe().imported&&!restored->loopPlayer.playing(),"Project lost imported mode or auto-started audio");const auto saved=restored->loopPlayer.customSnapshot();check(saved&&saved->notes.size()==3&&saved->numerator==3&&saved->sourceTempo==100,"Project lost imported MIDI data");
        check(restored->getNumPrograms()==754&&restored->getParameters().size()==64,"MIDI features changed stable host identities");
        for(const auto& value:std::initializer_list<std::pair<const char*,float>>{{"amp.attack",.001f},{"amp.release",.01f},{"fx.reverb",0},{"fx.delay",0},{"fx.chorus",0},{"fx.flanger",0},{"fx.phaser",0},{"fx.wow",0}}){auto* parameter=processor->state.getParameter(value.first);check(parameter!=nullptr,"MIDI audio test parameter missing");parameter->setValueNotifyingHost(parameter->convertTo0to1(value.second));}
        processor->loopPlayer.play(true);juce::AudioBuffer<float> live(2,257);float livePeak=0;for(int block=0;block<500;++block){juce::MidiBuffer midi;processor->processBlock(live,midi);livePeak=std::max(livePeak,live.getMagnitude(0,257));}check(livePeak>.001f,"Imported chord MIDI produced no processor audio");processor->loopPlayer.play(false);for(int block=0;block<1000;++block){juce::MidiBuffer midi;processor->processBlock(live,midi);}check(live.getMagnitude(0,257)<.00001f,"Stopping imported MIDI stranded an active note");
        auto settings=processor->snapshot();settings.set(gba::Param::Attack,.001f);settings.set(gba::Param::Release,.01f);settings.set(gba::Param::Reverb,0);settings.set(gba::Param::Delay,0);settings.set(gba::Param::Chorus,0);
        for(double rate:{44100.,48000.,96000.}){
            LoopExport::Job job;job.source=*saved;job.recipe=processor->loopPlayer.recipe();job.settings=settings;job.tempo=100;job.rate=rate;processor->loopExport.request(std::move(job),std::uint64_t(rate));check(processor->loopExport.waitUntilReady(30000),"Background WAV/MIDI export failed");
            const auto transfer=processor->loopExport.view();check(transfer.ready&&transfer.wav.existsAsFile()&&transfer.midi.existsAsFile(),"Export files missing");juce::WavAudioFormat format;std::unique_ptr<juce::AudioFormatReader> reader(format.createReaderFor(transfer.wav.createInputStream().release(),true));check(reader&&reader->numChannels==2&&reader->sampleRate==rate&&reader->lengthInSamples==juce::int64(std::llround(7.2*rate)),"WAV length, rate or stereo format is wrong");
            check(reader->metadataValues[juce::WavAudioFormat::acidTempo].getDoubleValue()==100&&reader->metadataValues[juce::WavAudioFormat::acidBeats].getIntValue()==12&&reader->metadataValues[juce::WavAudioFormat::acidNumerator].getIntValue()==3&&reader->metadataValues[juce::WavAudioFormat::acidDenominator].getIntValue()==4,"WAV tempo, beat count or meter metadata is wrong");
            juce::AudioBuffer<float> audio(2,4096);check(reader->read(&audio,0,4096,0,true,true)&&audio.getMagnitude(0,4096)>.0001f,"Rendered loop contains no audible synthesized signal");
            juce::FileInputStream midiInput(transfer.midi);juce::MidiFile exported;check(exported.readFrom(midiInput)&&exported.getTimeFormat()==960&&exported.getNumTracks()==1,"Exported MIDI format is invalid");const auto* track=exported.getTrack(0);int ons=0,offs=0;for(int i=0;i<track->getNumEvents();++i){const auto& message=track->getEventPointer(i)->message;if(message.isNoteOn())++ons;if(message.isNoteOff())++offs;}check(ons==12&&ons==offs&&track->getEndTime()==11520,"MIDI export lost chord notes, note-offs or 3/4 loop duration");
        }
        const auto bankData=sf2fixture::bank();const auto bankFile=folder.getChildFile("Original test tones.sf2");check(bankFile.replaceWithData(bankData.data(),bankData.size()),"SoundFont fixture write failed");processor->romHacks.loadFile(bankFile);check(processor->romHacks.waitUntilIdle(10000)&&processor->romHacks.enabled(),"SoundFont export fixture load failed");
        LoopExport::Job sfJob;sfJob.source=*saved;sfJob.recipe=processor->loopPlayer.recipe();sfJob.settings=settings;sfJob.soundFont=processor->romHacks.saveState();sfJob.tempo=100;sfJob.rate=48000;processor->loopExport.request(std::move(sfJob),999999);check(processor->loopExport.waitUntilReady(30000),"Loaded SoundFont WAV export failed");
        const auto final=processor->loopExport.view();processor->releaseResources();restored.reset();processor.reset();check(final.wav.existsAsFile()&&final.midi.existsAsFile(),"Closing the plugin deleted DAW-referenced exports");
    }
    folder.deleteRecursively();std::cout<<"PASS "<<checks<<" MIDI import/edit/state/WAV transfer checks: supplied chord, meter/tempo, pitch multiset, worker audio and persistent files.\n";return checks;
}
