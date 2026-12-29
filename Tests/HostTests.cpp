#include <juce_audio_utils/juce_audio_utils.h>
#include "dsp/Parameters.h"
#include "RemovedVocalStates.h"
#include "RemovedPercussionPatches.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <cwchar>
#include <limits>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>
#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {
int checks=0;
void check(bool condition,const char* message) {++checks;if(!condition)throw std::runtime_error(message);}
using Plugin=juce::AudioPluginInstance;
struct AudioWorker {
    std::atomic<bool> stop{false};std::thread thread;
    void stopAndJoin(){stop=true;if(thread.joinable())thread.join();}
    ~AudioWorker(){stopAndJoin();}
};
juce::AudioProcessorParameter* parameter(Plugin& p,gba::Param id) {
    const auto name=juce::String(gba::specs[gba::index(id)].name.data());
    for(auto* param:p.getParameters())if(param->getName(128)==name)return param;
    throw std::runtime_error("Missing hosted parameter: "+name.toStdString());
}
void set(Plugin& p,gba::Param id,float value) {
    const auto& spec=gba::specs[gba::index(id)];
    juce::NormalisableRange<float> range(spec.min,spec.max,spec.step,spec.skew);
    parameter(p,id)->setValueNotifyingHost(range.convertTo0to1(value));
}
void dry(Plugin& p) {
    set(p,gba::Param::Engine,0);set(p,gba::Param::Wave1,0);set(p,gba::Param::Wave2,0);
    set(p,gba::Param::Attack,.001f);set(p,gba::Param::Decay,.01f);
    set(p,gba::Param::Sustain,1);set(p,gba::Param::Release,.02f);
    set(p,gba::Param::Reverb,0);set(p,gba::Param::Delay,0);
    set(p,gba::Param::Chorus,0);set(p,gba::Param::Flanger,0);
    set(p,gba::Param::Phaser,0);set(p,gba::Param::Wow,0);
    set(p,gba::Param::Drive,0);set(p,gba::Param::Distortion,0);
}
void prepare(Plugin& p,double sr,int block) {
    p.setRateAndBufferSizeDetails(sr,block);p.prepareToPlay(sr,block);
    check(p.getLatencySamples()==16,"Prepared VST3 host latency is not 16 samples");
}
float process(Plugin& p,juce::AudioBuffer<float>& audio,juce::MidiBuffer& midi,bool bypass=false) {
    audio.clear();if(bypass)p.processBlockBypassed(audio,midi);else p.processBlock(audio,midi);
    for(int c=0;c<2;++c)for(int i=0;i<audio.getNumSamples();++i)
        if(!std::isfinite(audio.getSample(c,i)))throw std::runtime_error("Nonfinite hosted output");
    return audio.getMagnitude(0,audio.getNumSamples());
}
float render(Plugin& p,juce::AudioBuffer<float>& audio,int blocks) {
    float peak=0;for(int i=0;i<blocks;++i){juce::MidiBuffer midi;peak=std::max(peak,process(p,audio,midi));}return peak;
}
void pump(int ms) {juce::MessageManager::getInstance()->runDispatchLoopUntil(ms);}
#if JUCE_WINDOWS
HWND floatingLoop(){
    HWND found=nullptr;
    EnumWindows([](HWND window,LPARAM result)->BOOL{
        DWORD process=0;GetWindowThreadProcessId(window,&process);wchar_t title[128]{};GetWindowTextW(window,title,128);
        if(process==GetCurrentProcessId()&&(std::wcscmp(title,L"Loop Generator window")==0||std::wcscmp(title,L"Loop Generator")==0)){*reinterpret_cast<HWND*>(result)=window;return FALSE;}return TRUE;
    },reinterpret_cast<LPARAM>(&found));return found;
}
void openHostedLoop(juce::Component& parent){
    // The plugin has its own JUCE Desktop inside the DLL. Deliver a native
    // mouse click to the cartridge; the host wrapper consumes keyboard input.
    std::vector<HWND> children;
    EnumChildWindows(static_cast<HWND>(parent.getPeer()->getNativeHandle()),[](HWND child,LPARAM result)->BOOL{
        if(IsWindowVisible(child))reinterpret_cast<std::vector<HWND>*>(result)->push_back(child);return TRUE;
    },reinterpret_cast<LPARAM>(&children));
    for(auto child:children){
        RECT client{};GetClientRect(child,&client);if(client.right<100||client.bottom<100)continue;
        const auto point=MAKELPARAM(client.right*860/1280,client.bottom*260/646);
        SetFocus(child);SendMessageW(child,WM_MOUSEMOVE,0,point);
        SendMessageW(child,WM_LBUTTONDOWN,MK_LBUTTON,point);SendMessageW(child,WM_LBUTTONUP,0,point);pump(80);
        if(auto window=floatingLoop();window&&IsWindowVisible(window))return;
        wchar_t name[128]{};GetClassNameW(child,name,128);std::cout<<"Native cartridge target "<<juce::String(name)<<" "<<client.right<<"x"<<client.bottom<<std::endl;
    }
}
#endif
void* editorLifecycle(Plugin& p) {
    std::cout<<"Opening actual VST3 editor under a native parent while audio runs"<<std::endl;
    dry(p);prepare(p,48000,64);
    juce::AudioBuffer<float> warmup(2,64);juce::MidiBuffer note;
    note.addEvent(juce::MidiMessage::noteOn(1,60,.8f),0);process(p,warmup,note);
    juce::Component parent;
    parent.setName("GBA2 native embedding test (not FL Studio)");
    parent.setBounds(20,20,1400,800);
    parent.addToDesktop(juce::ComponentPeer::windowHasTitleBar);
    parent.setVisible(true);
    std::atomic<bool> bad{false},audible{false};std::atomic<int> blocks{0};
    AudioWorker audio;
    void* floating=nullptr;
    audio.thread=std::thread([&] {
        try {
            juce::AudioBuffer<float> buffer(2,64);
            while(!audio.stop.load()) {
                juce::MidiBuffer events;
                if(process(p,buffer,events)>.0001f)audible=true;
                ++blocks;
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        } catch(const std::exception&) {bad=true;}
    });
    for(int cycle=0;cycle<6;++cycle) {
        std::cout<<"Editor attach/resize/hide/reopen cycle "<<cycle+1<<std::endl;
        std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditorIfNeeded());
        check(editor!=nullptr,"Actual VST3 editor creation failed");
        parent.addAndMakeVisible(*editor);
        editor->setTopLeftPosition(0,0);pump(60);
        check(editor->isShowing()&&editor->getPeer()!=nullptr,"Hosted editor has no visible native parent");
#if JUCE_WINDOWS
        int children=0;
        EnumChildWindows(static_cast<HWND>(parent.getPeer()->getNativeHandle()),
            [](HWND child,LPARAM count)->BOOL {
                if(IsWindowVisible(child))++*reinterpret_cast<int*>(count);
                return TRUE;
            },reinterpret_cast<LPARAM>(&children));
        check(children>0,"VST3 view did not attach a visible native child window");
#endif
        for(const auto size:{juce::Point<int>(960,485),juce::Point<int>(1280,646),juce::Point<int>(1440,727)}) {
            editor->setSize(size.x,size.y);pump(20);
            check(editor->getWidth()>0&&editor->getHeight()>0,"Hosted editor lost its size");
        }
        set(p,gba::Param::Cutoff,1200.0f+float(cycle)*500);
        juce::MemoryBlock saved;p.getStateInformation(saved);
        check(saved.getSize()>0,"State serialization failed with visible VST3 editor");
        editor->setVisible(false);pump(20);editor->setVisible(true);pump(30);
        check(editor->isShowing(),"Actual VST3 editor did not reshow");
#if JUCE_WINDOWS
        openHostedLoop(parent);const auto browser=floatingLoop();
        check(browser&&IsWindowVisible(browser),"Actual VST3 cartridge did not open its floating browser");
        if(floating)check(browser==static_cast<HWND>(floating),"Actual VST3 recreated its browser when the main editor reopened");else floating=browser;
#endif
        parent.removeChildComponent(editor.get());editor.reset();pump(30);
        check(p.getActiveEditor()==nullptr,"Destroyed VST3 editor remains active");
#if JUCE_WINDOWS
        check(IsWindow(static_cast<HWND>(floating))&&IsWindowVisible(static_cast<HWND>(floating)),"Host editor teardown closed the actual VST3 loop browser");
#endif
    }
    audio.stopAndJoin();
    check(!bad&&blocks>0&&audible,"Editor lifecycle interrupted finite audible processing");
    parent.removeFromDesktop();p.reset();
#if JUCE_WINDOWS
    SendMessageW(static_cast<HWND>(floating),WM_CLOSE,0,0);pump(30);
    check(IsWindow(static_cast<HWND>(floating))&&!IsWindowVisible(static_cast<HWND>(floating)),"Explicit browser Close did not hide the actual VST3 window");
#endif
    std::cout<<"PASS native VST3 editor lifecycle; processed "<<blocks<<" concurrent audio blocks"<<std::endl;
    return floating;
}
}
int main(int argc,char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    try {
        check(argc==2||(argc==3&&juce::String(argv[2])=="--fl-hostname"),"Usage: gba2-host-tests <bundle.vst3> [--fl-hostname]");
        if(argc==3) {
            check(juce::PluginHostType().isFruityLoops(),"FL-style test executable did not activate JUCE's host detection");
            std::cout<<"FL-style executable-name coverage only; this executable is not FL Studio"<<std::endl;
        }
        auto bundle=juce::File(juce::String::fromUTF8(argv[1]));
        juce::AudioPluginFormatManager manager;manager.addFormat(new juce::VST3PluginFormat());
        juce::OwnedArray<juce::PluginDescription> types;
        manager.getFormat(0)->findAllTypesForFile(types,bundle.getFullPathName());
        check(types.size()==1&&types[0]->isInstrument,"VST3 instrument scan failed");
        auto load=[&] {
            juce::String error;auto p=manager.createPluginInstance(*types[0],48000,256,error);
            if(!p)throw std::runtime_error("VST3 load failed: "+error.toStdString());
            return p;
        };
        auto p=load();check(p->getTotalNumInputChannels()==0&&p->getTotalNumOutputChannels()==2,"Unexpected VST3 buses");
        check(p->acceptsMidi()&&!p->producesMidi(),"Unexpected VST3 MIDI contract");
        check(p->getNumPrograms()==754,"Expanded factory host program count is wrong");
        check(p->getProgramName(409)=="Handheld Pulse Motion - Afterglow","Final factory program moved");
        check(p->getProgramName(529)=="Florida High Night Whistle - Afterglow","Regional host programs are missing");
        check(p->getProgramName(649)=="80s Neon Vowel Chords","Groove-pack host programs are missing");
        const auto legacyProjects=removedVocalStateFixtures();
        for(const auto& project:*legacyProjects["projects"].getArray()) {
            const int slot=int(project["program"]);check(p->getProgramName(slot).startsWith("Reserved "),"Deleted factory sound remains advertised by the VST3 host");
            juce::MemoryBlock old;check(old.fromBase64Encoding(project["state"].toString()),"Invalid 0.16.0 hosted state fixture");
            // The JUCE host adapter wraps the component's binary state in its
            // own XML container. The fixtures contain processor state, not that
            // outer host container. Feed them to IComponent, as a real host does.
            juce::XmlElement hostState("VST3PluginState");hostState.createNewChildElement("IComponent")->addTextElement(old.toBase64Encoding());
            juce::MemoryBlock hosted;juce::AudioProcessor::copyXmlToBinary(hostState,hosted);p->setStateInformation(hosted.getData(),int(hosted.getSize()));
            check(p->getCurrentProgram()==slot,"Actual VST3 wrapper remapped an old removed-category project");
            juce::MemoryBlock saved;p->getStateInformation(saved);auto outer=juce::AudioProcessor::getXmlFromBinary(saved.getData(),int(saved.getSize()));
            const auto* component=outer?outer->getChildByName("IComponent"):nullptr;juce::MemoryBlock componentState;
            const bool decoded=component&&componentState.fromBase64Encoding(component->getAllSubText());
            auto xml=decoded?juce::AudioProcessor::getXmlFromBinary(componentState.getData(),int(componentState.getSize())):nullptr;
            check(xml&&xml->getStringAttribute("presetId")==project["id"].toString()&&xml->getStringAttribute("presetCategory")=="Saved Project","Actual VST3 wrapper lost removed-project metadata");
            p->setCurrentProgram(slot);pump(60);juce::MemoryBlock echoed;p->getStateInformation(echoed);
            check(echoed==saved,"Host program echo replaced an old removed-category project's explicit sound");
        }
        // Previous-bank parameter fixtures reconstructed into the processor's
        // schema and fed through the actual VST3 IComponent wrapper.
        for(const auto& patch:removed_percussion::patches) {
            juce::MemoryBlock seed;p->getStateInformation(seed);
            auto outer=juce::AudioProcessor::getXmlFromBinary(seed.getData(),int(seed.getSize()));
            const auto* component=outer?outer->getChildByName("IComponent"):nullptr;juce::MemoryBlock bytes;
            check(component&&bytes.fromBase64Encoding(component->getAllSubText()),"Cannot decode hosted state for percussion compatibility");
            auto xml=juce::AudioProcessor::getXmlFromBinary(bytes.getData(),int(bytes.getSize()));
            check(xml!=nullptr,"Missing hosted processor state");
            xml->setAttribute("presetId",patch.id);xml->setAttribute("presetName",patch.name);xml->setAttribute("presetCategory","Percussion");
            auto expected=patch.values;expected[gba::index(gba::Param::Volume)]*=.9f;expected[gba::index(gba::Param::EqLow)]=2.5f;
            int parameters=0;
            for(auto* child:xml->getChildIterator())for(std::size_t i=0;i<gba::parameterCount;++i)
                if(child->getStringAttribute("id")==gba::specs[i].id.data()){child->setAttribute("value",double(expected[i]));++parameters;}
            check(parameters==64,"Legacy percussion hosted fixture lost parameters");
            juce::MemoryBlock legacy;juce::AudioProcessor::copyXmlToBinary(*xml,legacy);
            juce::XmlElement envelope("VST3PluginState");envelope.createNewChildElement("IComponent")->addTextElement(legacy.toBase64Encoding());
            juce::MemoryBlock input;juce::AudioProcessor::copyXmlToBinary(envelope,input);p->setStateInformation(input.getData(),int(input.getSize()));
            check(p->getCurrentProgram()==patch.program&&p->getProgramName(patch.program).startsWith("Reserved "),"VST3 wrapper moved a retired percussion slot");
            juce::MemoryBlock saved;p->getStateInformation(saved);auto savedOuter=juce::AudioProcessor::getXmlFromBinary(saved.getData(),int(saved.getSize()));
            const auto* savedComponent=savedOuter?savedOuter->getChildByName("IComponent"):nullptr;juce::MemoryBlock savedBytes;
            check(savedComponent&&savedBytes.fromBase64Encoding(savedComponent->getAllSubText()),"Cannot decode restored percussion host state");
            auto restoredXml=juce::AudioProcessor::getXmlFromBinary(savedBytes.getData(),int(savedBytes.getSize()));
            check(restoredXml&&restoredXml->getStringAttribute("presetId")==patch.id&&restoredXml->getStringAttribute("presetCategory")=="Saved Project","Hosted percussion lost saved-project metadata");
            bool matches=true;int matched=0;
            for(auto* child:restoredXml->getChildIterator())for(std::size_t i=0;i<gba::parameterCount;++i)
                if(child->getStringAttribute("id")==gba::specs[i].id.data()){matches&=std::abs(float(child->getDoubleAttribute("value"))-expected[i])<=std::max(.0000001f,(gba::specs[i].max-gba::specs[i].min)*4*std::numeric_limits<float>::epsilon());++matched;}
            check(matches&&matched==64,"Actual VST3 percussion restore changed edited sound settings");
            p->setCurrentProgram(patch.program);pump(60);juce::MemoryBlock echo;p->getStateInformation(echo);
            check(echo==saved,"Actual VST3 program echo overwrote restored percussion settings");
            prepare(*p,48000,256);juce::AudioBuffer<float> percussionAudio(2,256);juce::MidiBuffer note;
            note.addEvent(juce::MidiMessage::noteOn(1,juce::String(patch.tags).contains("bass")?48:60,.8f),0);
            float peak=process(*p,percussionAudio,note);peak=std::max(peak,render(*p,percussionAudio,64));
            check(peak>.00001f,"Actual VST3 restored percussion project is silent");p->releaseResources();
        }
        std::cout<<"PASS 24 retired percussion VST3 parameter-state projects: settings, audible notes, reserved programs and host echo\n";
        p=load(); // Keep the general host tests independent of fixture voicings.
        // Confirm all 64 public controls are present, not just a generic host bypass.
        for(std::size_t i=0;i<gba::parameterCount;++i)check(parameter(*p,gba::Param(i))!=nullptr,"Hosted parameter missing");
        std::cout<<"Loaded actual VST3 version "<<types[0]->version<<"\n";
        for(double sr:{44100.,48000.,96000.})for(int block:{64,257,1024}) {
            dry(*p);prepare(*p,sr,block);juce::AudioBuffer<float> audio(2,block);
            check(render(*p,audio,2)==0,"Reprepared VST3 retained old audio");
            juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::noteOn(1,60,.8f),block/2);
            process(*p,audio,midi);
            check(audio.getMagnitude(0,0,block/2)==0,"VST3 note ignored MIDI sample offset");
            check(render(*p,audio,12)>.0001f,"VST3 note produced no audio");
            // A real VST3 bypass parameter/path must keep consuming note-offs.
            midi.clear();midi.addEvent(juce::MidiMessage::noteOff(1,60),0);
            check(process(*p,audio,midi,true)==0,"VST3 bypass leaked synthesized audio");
            for(int i=0;i<int(sr*.15/block)+1;++i){midi.clear();process(*p,audio,midi,true);}
            check(render(*p,audio,4)<1e-5f,"Note-off during bypass left a held note on resume");
            midi.clear();midi.addEvent(juce::MidiMessage::noteOn(1,67,.7f),0);process(*p,audio,midi);
            check(render(*p,audio,4)>.0001f,"VST3 failed to resume after bypass");
            p->releaseResources();
        }
        dry(*p);prepare(*p,48000,256);juce::AudioBuffer<float> audio(2,256);
        set(*p,gba::Param::Cutoff,4321);set(*p,gba::Param::Volume,.371f);
        render(*p,audio,2);pump(30);
        std::vector<float> expected;
        for(std::size_t i=0;i<gba::parameterCount;++i)expected.push_back(parameter(*p,gba::Param(i))->getValue());
        juce::MemoryBlock state;p->getStateInformation(state);check(state.getSize()>0,"VST3 state is empty");
        auto restored=load();restored->setStateInformation(state.getData(),int(state.getSize()));
        prepare(*restored,48000,256);render(*restored,audio,2);pump(30);
        for(std::size_t i=0;i<gba::parameterCount;++i)
            check(std::abs(parameter(*restored,gba::Param(i))->getValue()-expected[i])<1e-4f,"VST3 parameter state roundtrip failed");
        // Two loaded modules/instances: playing one must not create audio in the other.
        juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::noteOn(1,72,.8f),0);process(*p,audio,midi);
        check(render(*restored,audio,8)==0,"VST3 instances share active voices");
        check(render(*p,audio,8)>.0001f,"First VST3 instance stopped unexpectedly");
        const unsigned char sysex[]{0x7d,1,2,3};midi.clear();midi.addEvent(juce::MidiMessage::createSysExMessage(sysex,4),0);
        process(*p,audio,midi);check(render(*p,audio,2)>.0001f,"SysEx damaged hosted synthesis");
        // VST3 state calls belong on the message thread. Run actual processing
        // on a worker while the message thread serializes the component/controller.
        std::atomic<bool> badAudio{false};bool badState=false;
        AudioWorker audioWorker;
        audioWorker.thread=std::thread([&]{
            juce::AudioBuffer<float> concurrentAudio(2,256);int blocks=0;
            try {while(!audioWorker.stop.load()||blocks<80){juce::MidiBuffer events;process(*p,concurrentAudio,events);++blocks;}}
            catch(const std::exception&){badAudio=true;}
        });
        for(int i=0;i<40;++i){juce::MemoryBlock s;p->getStateInformation(s);if(s.getSize()==0)badState=true;}
        audioWorker.stopAndJoin();
        check(!badState&&!badAudio,"Concurrent VST3 processing/serialization failed");
        p->setNonRealtime(true);check(render(*p,audio,4)>.0001f,"Offline VST3 processing failed");p->setNonRealtime(false);
        // Recreate an instance from its project state, then verify release/tail bounds.
        p->releaseResources();p.reset();p=load();p->setStateInformation(state.getData(),int(state.getSize()));prepare(*p,48000,256);
        check(p->getTailLengthSeconds()>=.02&&p->getTailLengthSeconds()<1,"Dry VST3 tail estimate is incorrect");
        midi.clear();midi.addEvent(juce::MidiMessage::noteOn(1,60,.8f),0);process(*p,audio,midi);render(*p,audio,8);
        midi.clear();midi.addEvent(juce::MidiMessage::noteOff(1,60),0);process(*p,audio,midi);
        render(*p,audio,64);check(render(*p,audio,4)<1e-5f,"Dry VST3 note release did not reach silence");
        set(*p,gba::Param::Delay,.8f);set(*p,gba::Param::DelayTime,1.5f);set(*p,gba::Param::DelayFeedback,.85f);
        set(*p,gba::Param::Reverb,.8f);set(*p,gba::Param::ReverbSize,1);set(*p,gba::Param::Release,12);
        render(*p,audio,2);check(p->getTailLengthSeconds()>120,"VST3 wrapper truncated long export-tail estimate");
        p->releaseResources();restored->releaseResources();
        const auto floating=editorLifecycle(*p);
        p->releaseResources();p.reset();
#if JUCE_WINDOWS
        check(!IsWindow(static_cast<HWND>(floating)),"Removing the actual VST3 leaked its floating browser");
#else
        juce::ignoreUnused(floating);
#endif
        std::cout<<"PASS "<<checks<<" actual VST3 host checks; prepared latency 16 samples at 44.1/48/96 kHz.\n";
        return 0;
    } catch(const std::exception& ex){std::cerr<<"FAIL host acceptance: "<<ex.what()<<"\n";return 1;}
}
