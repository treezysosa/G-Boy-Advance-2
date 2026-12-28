#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include <cmath>
#include <iostream>
#include <thread>
#include <stdexcept>
namespace {
int checks=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
void pump(int ms){juce::MessageManager::getInstance()->runDispatchLoopUntil(ms);}
juce::var custom(juce::AudioPluginInstance& plugin){juce::MemoryBlock state;plugin.getStateInformation(state);auto host=juce::AudioProcessor::getXmlFromBinary(state.getData(),int(state.getSize()));auto* component=host?host->getChildByName("IComponent"):nullptr;juce::MemoryBlock bytes;if(!component||!bytes.fromBase64Encoding(component->getAllSubText()))return {};auto xml=juce::AudioProcessor::getXmlFromBinary(bytes.getData(),int(bytes.getSize()));return xml?juce::JSON::parse(xml->getStringAttribute("customSounds")):juce::var();}
float note(juce::AudioPluginInstance& p,int key=48){juce::AudioBuffer<float> audio(2,257);juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::noteOn(1,key,.8f),0);float peak=0;for(int block=0;block<120;++block){p.processBlock(audio,midi);midi.clear();for(int c=0;c<2;++c)for(int i=0;i<257;++i)check(std::isfinite(audio.getSample(c,i)),"Nonfinite hosted MSE output");peak=std::max(peak,audio.getMagnitude(0,257));}midi.addEvent(juce::MidiMessage::noteOff(1,key),0);p.processBlock(audio,midi);return peak;}
struct Worker{std::atomic<bool> stop{false},finite{true};std::thread thread;void join(){stop=true;if(thread.joinable())thread.join();}~Worker(){join();}};
}
int main(int argc,char** argv){juce::ScopedJuceInitialiser_GUI gui;try{
    check(argc==3||argc==4,"Usage: host bundle.vst3 processor-state.bin [--fl-hostname]");if(argc==4)check(juce::PluginHostType().isFruityLoops(),"FL-style executable name did not select JUCE's FL compatibility path");
    juce::AudioPluginFormatManager manager;manager.addFormat(new juce::VST3PluginFormat());juce::OwnedArray<juce::PluginDescription> types;manager.getFormat(0)->findAllTypesForFile(types,juce::String::fromUTF8(argv[1]));check(types.size()==1&&types[0]->isInstrument,"Actual VST3 scan failed");
    juce::MemoryBlock raw;check(juce::File(juce::String::fromUTF8(argv[2])).loadFileAsData(raw),"Private processor-state fixture missing");juce::XmlElement envelope("VST3PluginState");envelope.createNewChildElement("IComponent")->addTextElement(raw.toBase64Encoding());juce::MemoryBlock state;juce::AudioProcessor::copyXmlToBinary(envelope,state);
    auto load=[&]{juce::String error;auto p=manager.createPluginInstance(*types[0],48000,257,error);check(p!=nullptr,"Actual VST3 creation failed");p->setStateInformation(state.getData(),int(state.getSize()));pump(250);check(custom(*p).isObject(),"Actual VST3 lost the MSE descriptor");return p;};
    auto p=load();float peak=0;
    for(double rate:{44100.,48000.,96000.}){p->setRateAndBufferSizeDetails(rate,257);p->prepareToPlay(rate,257);check(p->getLatencySamples()==16,"Hosted MSE latency changed");const auto level=note(*p);check(level>.0001f&&level<=.951f,"Actual VST3 MSE playback was silent or unsafe");peak=std::max(peak,level);p->releaseResources();}
    p->setRateAndBufferSizeDetails(48000,257);p->prepareToPlay(48000,257);
    {
        juce::DocumentWindow window("G Boy Advance 2 private VST3 test",juce::Colours::black,0);window.setUsingNativeTitleBar(true);
        auto* editor=p->createEditorIfNeeded();check(editor!=nullptr,"Actual VST3 editor failed with an MSE bank loaded");window.setContentNonOwned(editor,true);window.centreWithSize(editor->getWidth(),editor->getHeight());window.setVisible(true);
        Worker audio;audio.thread=std::thread([&]{juce::AudioBuffer<float> buffer(2,257);int n=0;while(!audio.stop.load()){juce::MidiBuffer midi;if(n++%100==0)midi.addEvent(juce::MidiMessage::noteOn(1,48,.7f),0);if(n%100==50)midi.addEvent(juce::MidiMessage::noteOff(1,48),0);p->processBlock(buffer,midi);for(int c=0;c<2;++c)for(int s=0;s<257;++s)if(!std::isfinite(buffer.getSample(c,s)))audio.finite=false;std::this_thread::sleep_for(std::chrono::milliseconds(2));}});
        pump(300);juce::MemoryBlock saved;p->getStateInformation(saved);pump(300);audio.join();check(audio.finite,"Hosted MSE failed during concurrent editor/audio/state capture");check(custom(*p).isObject(),"Opening the VST3 editor replaced the custom instrument");window.setVisible(false);window.clearContentComponent();delete editor;state=std::move(saved);
    }
    auto second=load();second->setRateAndBufferSizeDetails(48000,257);second->prepareToPlay(48000,257);check(note(*second)>.0001f,"Actual VST3 custom state did not restore in another instance");second->releaseResources();second.reset();p->releaseResources();p.reset();
    p=load();p->setRateAndBufferSizeDetails(48000,257);p->prepareToPlay(48000,257);check(note(*p)>.0001f,"Actual VST3 MSE reload failed after editor/instance destruction");p->releaseResources();p.reset();pump(50);
    std::cout<<"PASS actual VST3 MSE: checks="<<checks<<", peak="<<peak<<", three sample rates, concurrent native editor/audio/state, second instance and reload"<<(argc==4?"; FL64 filename compatibility coverage only":"")<<"\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL hosted MSE: "<<e.what()<<"\n";return 1;}}
