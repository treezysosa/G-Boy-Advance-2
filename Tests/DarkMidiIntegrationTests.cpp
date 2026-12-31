#include "PluginProcessor.h"
#include "LoopMidi.h"
#include "MidiImport.h"
#include <iostream>
#include <set>
#include <tuple>
#include <stdexcept>
namespace {
using NoteStamp=std::tuple<int,int,int,int>;
std::multiset<NoteStamp> noteSet(const gba::loops::EditableSequence& source){std::multiset<NoteStamp> result;for(auto n:source.notes)result.emplace(n.tick,n.duration,n.key,n.velocity);return result;}
}
int runDarkMidiIntegrationTests(){using namespace gba::loops;int checks=0;const auto check=[&](bool yes,const char* message){++checks;if(!yes)throw std::runtime_error(message);};
 const auto root=juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("gba-dark-midi-"+juce::Uuid().toString());root.createDirectory();
 auto file=juce::File::getCurrentWorkingDirectory().getChildFile("docs/USER_MIDI_SOURCES.json");if(!file.existsAsFile())file=juce::File::getCurrentWorkingDirectory().getParentDirectory().getChildFile("docs/USER_MIDI_SOURCES.json");
 const auto data=juce::JSON::parse(file.loadFileAsString());check(data["clips"].isArray()&&data["clips"].size()==5,"Supplied MIDI source manifest missing");
 auto p=std::make_unique<GbaProcessor>(root);p->setRateAndBufferSizeDetails(48000,257);p->prepareToPlay(48000,257);
 for(int i=0;i<5;++i){const auto record=data["clips"][i];const auto& clip=clips[std::size_t(160+i)];check(clip.id==record["id"].toString().toStdString()&&clip.style==20,"Dark Trap reference identity changed");
  juce::MemoryBlock raw;check(raw.fromBase64Encoding(record["sourceMidiBase64"].toString()),"Source MIDI fixture is invalid");const auto midi=root.getChildFile(record["fileName"].toString());check(midi.replaceWithData(raw.getData(),raw.getSize()),"Supplied MIDI fixture could not be materialized");EditableSequence parsed;check(readSuppliedMidi(midi,parsed).wasOk(),"Supplied MIDI does not parse in production importer");const auto exact=copyFactorySequence(clip);
  check(noteSet(exact)==noteSet(parsed)&&exact.lengthTicks==parsed.lengthTicks&&std::abs(exact.sourceTempo-parsed.sourceTempo)<.001,"Compiled Dark Trap take differs from uploaded notes, tempo or length");
  for(int key=0;key<12;++key)for(int bars:{4,8,16}){p->loopPlayer.select(160+i,key,bars);p->loopPlayer.setTempo(clip.sourceTempo);p->loopPlayer.setFollowTempo(false);check(p->prepareLoopMidi().wasOk(),"Reference MIDI export failed");EditableSequence exported;check(readSuppliedMidi(p->loopExport.view().midi,exported).wasOk(),"Reference export is unreadable");LoopRegion region;check(renderLoopRegion(exact,key,bars,region),"Reference region projection failed");EditableSequence expected;expected.notes=region.notes;check(noteSet(exported)==noteSet(expected)&&exported.lengthTicks==bars*3840&&std::abs(exported.sourceTempo-clip.sourceTempo)<.001,"Reference export changed source notes, key, BPM or repeated length");}
  juce::MemoryBlock direct;check(writeExistingLoopMidi({160+i,clip.root,16},clip.sourceTempo,direct),"Existing-source export helper failed");const auto directFile=root.getChildFile("Direct.mid");directFile.replaceWithData(direct.getData(),direct.getSize());EditableSequence directRead;LoopRegion directRegion;check(readSuppliedMidi(directFile,directRead).wasOk()&&renderLoopRegion(exact,clip.root,16,directRegion),"Existing-source export helper is unreadable");EditableSequence directExpected;directExpected.notes=directRegion.notes;check(noteSet(directRead)==noteSet(directExpected),"Four-bar source helper did not repeat across sixteen bars");
  check(p->varySourceLoop(160+i,clip.root,8,false,20).wasOk()&&std::abs(p->loopPlayer.manualTempo()-clip.sourceTempo)<.001,"Selecting Dark Trap source did not apply source tempo");
 }
 // A real UI operation must retain exact pre-shuffle notes through undo/redo and projects.
 check(p->varySourceLoop(160,5,8,false,20).wasOk(),"Shuffle source fixture failed");const auto before=p->loopPlayer.selectedSnapshot();check(p->shuffleLoopMidi(false).wasOk(),"Musical shuffle could not edit supplied motif");const auto after=p->loopPlayer.selectedSnapshot();check(noteSet(before)!=noteSet(after),"Shuffle returned an unchanged melody");check(p->undoLoopMidi().wasOk()&&noteSet(p->loopPlayer.selectedSnapshot())==noteSet(before),"Shuffle Undo did not restore exact supplied melody");check(p->undoLoopMidi(true).wasOk()&&noteSet(p->loopPlayer.selectedSnapshot())==noteSet(after),"Shuffle Redo failed");
 juce::MemoryBlock project;p->getStateInformation(project);auto restored=std::make_unique<GbaProcessor>(root.getChildFile("Restored"));restored->setStateInformation(project.getData(),int(project.getSize()));check(noteSet(restored->loopPlayer.selectedSnapshot())==noteSet(after),"Project lost shuffled reference MIDI");
 auto options=p->composerState();options.enabled=true;options.options.style=20;options.options.lockSeed=true;options.options.seed=135150160;check(p->setComposerState(options).wasOk()&&p->composeLoop(5,8,false).wasOk()&&p->composerState().lastStyle==20,"Dark Trap is unavailable to Offline composer");const auto generated=p->loopPlayer.selectedSnapshot();check(p->saveLoopScene("Dark Trap reference scene", "user MIDI").wasOk(),"Dark Trap scene failed to save");const auto scene=p->currentLoopSceneId();p->randomLoop(0,0,4);check(p->loadLoopScene(scene).wasOk()&&noteSet(p->loopPlayer.selectedSnapshot())==noteSet(generated),"Dark Trap scene did not retain exact generated notes");
 p->loopPlayer.setFollowTempo(false);p->loopPlayer.play(true);juce::AudioBuffer<float> audio(2,257);float peak=0;for(int block=0;block<100;++block){juce::MidiBuffer midi;p->processBlock(audio,midi);peak=std::max(peak,audio.getMagnitude(0,257));}check(peak>.0001f,"Dark Trap composition produces no synthesis audio");p->reset();restored.reset();p.reset();root.deleteRecursively();
 std::cout<<"PASS "<<checks<<" supplied Dark MIDI checks: all 259 original notes, key/tempo/length, 185 MIDI exports, musical shuffle undo/project state, Offline composer, scenes and synthesis audio.\n";return checks;
}
