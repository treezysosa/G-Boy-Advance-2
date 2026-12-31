#include "PluginProcessor.h"
#include <iostream>
#include <stdexcept>
#if JUCE_WINDOWS
#include "SoundFontFixture.h"
namespace {
template<class Test> bool waitRecall(Test test){const auto end=juce::Time::getMillisecondCounterHiRes()+10000;do{juce::MessageManager::getInstance()->runDispatchLoopUntil(20);if(test())return true;}while(juce::Time::getMillisecondCounterHiRes()<end);return false;}
float recallNote(GbaProcessor& p){p.reset();juce::AudioBuffer<float> audio(2,257);float peak=0;for(int i=0;i<20;++i){juce::MidiBuffer midi;if(i==0)midi.addEvent(juce::MidiMessage::noteOn(1,60,.8f),0);p.processBlock(audio,midi);peak=std::max(peak,audio.getMagnitude(0,257));}p.reset();return peak;}
std::unique_ptr<GbaProcessor> instance(const juce::File& root){auto p=std::make_unique<GbaProcessor>(root);p->setRateAndBufferSizeDetails(48000,257);p->prepareToPlay(48000,257);return p;}
}
#endif
int runCustomStartupProbe(const juce::File& root){
#if JUCE_WINDOWS
 auto p=instance(root);if(!waitRecall([&]{return p->customSounds.enabled()&&!p->customSounds.view().loading;}))return 2;
 const auto reference=juce::JSON::parse(root.getChildFile("Custom Sounds/library.json").loadFileAsString())["lastSound"];
 return p->customSounds.view().selected==reference["id"].toString()&&std::abs(p->rawSnapshot()[gba::Param::Volume]-.43f)<.00001f&&recallNote(*p)>.001f?52:3;
#else
 juce::ignoreUnused(root);return 1;
#endif
}
int runCustomStartupTests(){int checks=0;
#if JUCE_WINDOWS
 const auto check=[&](bool yes,const char* message){++checks;if(!yes)throw std::runtime_error(message);};
 const auto root=juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("gba2-startup-"+juce::Uuid().toString());root.createDirectory();
 auto p=instance(root);check(waitRecall([&]{return !p->customSounds.view().loading;}),"Initial Custom Sounds scan stalled");
 const auto original=root.getChildFile("Inputs");original.createDirectory();const auto dll=original.getChildFile("Recall test.dll"),bank=original.getChildFile("Supplied test.mse");
 check(juce::File(GBA_RECALL_TEST_PLAYER_PATH).copyFileTo(dll)&&bank.replaceWithText("opaque test-bank fixture; no MSE parsing"),"Original recall fixture copy failed");
 p->customSounds.configurePlayer(dll);p->customSounds.importBank(bank);check(waitRecall([&]{return p->customSounds.enabled()&&!p->customSounds.view().loading;}),"Fixture import did not activate");
 check(recallNote(*p)>.001f,"Original fixture did not produce audio");
 const auto selected=p->customSounds.view().selected;auto* volume=p->state.getParameter("volume");volume->setValueNotifyingHost(volume->convertTo0to1(.43f));
 juce::MemoryBlock customProject;p->getStateInformation(customProject);p.reset(); // Immediate quit must flush last state/settings.
 check(original.deleteRecursively(),"Original fixture source files remained locked");
 const auto config=root.getChildFile("Custom Sounds/library.json");const auto stored=juce::JSON::parse(config.loadFileAsString());check(stored["lastSound"]["id"].toString()==selected,"Immediate shutdown lost the last Custom Sound");
 check(std::abs(float(stored["lastSound"]["parameters"]["volume"])-.43f)<.00001f,"Startup preference lost output settings");
 {juce::ChildProcess process;check(process.start(juce::StringArray{juce::File::getSpecialLocation(juce::File::currentExecutableFile).getFullPathName(),"--custom-startup-probe",root.getFullPathName()}),"Restart probe could not launch");const bool finished=process.waitForProcessToFinish(15000);if(!finished)process.kill();check(finished&&process.getExitCode()==52,"Separate OS process did not recall the audible Custom Sound and settings");}
 p=instance(root);check(waitRecall([&]{return p->customSounds.enabled()&&!p->customSounds.view().loading;}),"Fresh instance did not recall last Custom Sound");
 check(p->presetCategory()=="Custom Sounds"&&p->customSounds.view().selected==selected&&p->customSounds.view().entries.size()==1,"Startup selected another instrument or lost library entries");
 p->setCurrentProgram(p->getCurrentProgram());p->servicePendingProgram();check(p->customSounds.enabled(),"Host program echo replaced startup Custom Sound");
 check(std::abs(p->rawSnapshot()[gba::Param::Volume]-.43f)<.00001f&&recallNote(*p)>.001f,"Fresh Custom Sound recall is silent or lost settings");
 // A project with a factory sound takes precedence over startup recall.
 p->presets.restoreDefault();juce::MemoryBlock factoryProject;p->getStateInformation(factoryProject);p.reset();
 p=instance(root);p->setStateInformation(factoryProject.getData(),int(factoryProject.getSize()));check(waitRecall([&]{return !p->customSounds.view().loading;}),"Project priority wait stalled");
 juce::MessageManager::getInstance()->runDispatchLoopUntil(200);check(!p->customSounds.enabled()&&p->presetCategory()!="Custom Sounds","Late startup recall overwrote the project's factory sound");p.reset();
 // A saved custom project restores after a fresh process, without the original inputs.
 p=instance(root);p->setStateInformation(customProject.getData(),int(customProject.getSize()));check(waitRecall([&]{return p->customSounds.enabled()&&!p->customSounds.view().loading;}),"Saved custom project did not restore");check(recallNote(*p)>.001f,"Saved custom project is silent after restart");
 // SoundFont also has a startup preference. Custom recall must win deterministically.
 const auto sf=root.getChildFile("startup.sf2");const auto bytes=sf2fixture::bank();sf.replaceWithData(bytes.data(),bytes.size());p->romHacks.loadFile(sf);check(p->romHacks.waitUntilIdle(10000),"SoundFont priority fixture stalled");
 p->customSounds.load(selected);check(waitRecall([&]{return p->customSounds.enabled()&&!p->customSounds.view().loading;}),"Custom source could not be reselected");p.reset();
 p=instance(root);check(waitRecall([&]{return p->customSounds.enabled()&&!p->customSounds.view().loading&&!p->romHacks.view().loading;}),"Startup source-priority recall stalled");juce::MessageManager::getInstance()->runDispatchLoopUntil(300);
 check(p->customSounds.enabled()&&!p->romHacks.enabled()&&recallNote(*p)>.001f,"Delayed SoundFont startup replaced Custom Sound");
 p.reset();
 // Explicit Custom selection before the audio device starts must also beat
 // SoundFont startup, even when the UI queue is not pumped for a moment.
 p=std::make_unique<GbaProcessor>(root);check(waitRecall([&]{return !p->customSounds.view().loading;}),"Pre-device library scan stalled");p->customSounds.load(selected);p->setRateAndBufferSizeDetails(48000,257);p->prepareToPlay(48000,257);juce::Thread::sleep(150);
 check(waitRecall([&]{return p->customSounds.enabled()&&!p->customSounds.view().loading;}),"Explicit Custom choice was replaced by delayed SoundFont startup");check(!p->romHacks.enabled()&&recallNote(*p)>.001f,"Explicit Custom choice lost source priority");
 const auto reference=p->customSounds.saveState();p.reset();
 // Missing cache produces a visible diagnostic without silently choosing a different bank.
 const auto asset=root.getChildFile("Custom Sounds/Assets").getChildFile(reference["asset"].toString());const auto moved=asset.getSiblingFile(asset.getFileName()+"-held");check(asset.moveFileTo(moved),"Missing-asset fixture move failed");
 p=instance(root);check(waitRecall([&]{return !p->customSounds.view().loading;}),"Missing-cache startup stalled");check(p->customSounds.view().status.containsIgnoreCase("missing"),"Missing cache did not report a useful startup error");p.reset();check(moved.moveFileTo(asset),"Missing-asset fixture restore failed");
 root.deleteRecursively();std::cout<<"PASS "<<checks<<" Custom Sounds startup checks: fresh-instance recall, immediate quit, cached assets, output settings, project/source priority and missing-cache diagnostics. Original ABI test player; not Maize vendor validation.\n";
#endif
 return checks;
}
