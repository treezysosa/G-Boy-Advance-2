#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "CustomSoundsPanel.h"
#include "SoundFontFixture.h"
#include <iostream>
#include <stdexcept>
#include <thread>

int runCustomSoundsBatchTests();
namespace {
void pumpCustom(int ms=20){juce::MessageManager::getInstance()->runDispatchLoopUntil(ms);}
bool waitCustom(const std::function<bool()>& ready){const auto end=juce::Time::getMillisecondCounterHiRes()+20000;while(juce::Time::getMillisecondCounterHiRes()<end){pumpCustom();if(ready())return true;}return false;}
juce::Component* customNamed(juce::Component& root,const juce::String& name){if(root.getName()==name)return &root;for(auto* child:root.getChildren())if(auto* found=customNamed(*child,name))return found;return nullptr;}
juce::TextButton* customButton(juce::Component& root,const juce::String& name){if(auto* b=dynamic_cast<juce::TextButton*>(&root);b&&b->getButtonText()==name)return b;for(auto* child:root.getChildren())if(auto* found=customButton(*child,name))return found;return nullptr;}
float customNote(GbaProcessor& p,int key=48){juce::AudioBuffer<float> audio(2,257);juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::noteOn(1,key,.85f),0);float peak=0;for(int block=0;block<100;++block){p.processBlock(audio,midi);for(int c=0;c<2;++c)for(int n=0;n<257;++n)if(!std::isfinite(audio.getSample(c,n)))throw std::runtime_error("Custom player produced nonfinite audio");peak=std::max(peak,audio.getMagnitude(0,257));midi.clear();}midi.addEvent(juce::MidiMessage::noteOff(1,key),0);p.processBlock(audio,midi);return peak;}
void customSet(GbaProcessor& p,const char* id,float value){auto* param=p.state.getParameter(id);if(!param)throw std::runtime_error("Custom output parameter missing");param->setValueNotifyingHost(param->convertTo0to1(value));}
}
int runCustomSoundsTests(){
    int checks=runCustomSoundsBatchTests();auto check=[&](bool okay,const char* message){++checks;if(!okay)throw std::runtime_error(message);};
    const auto root=juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("gba2-custom-test-"+juce::Uuid().toString());
    struct Cleanup{juce::File root;~Cleanup(){root.deleteRecursively();}} cleanup{root};
    auto p=std::make_unique<GbaProcessor>(root);p->setRateAndBufferSizeDetails(48000,257);p->prepareToPlay(48000,257);
    check(waitCustom([&]{return !p->customSounds.view().loading;}),"Initial custom library scan did not complete");
    check(!p->customSounds.enabled()&&!p->customSounds.folder().exists(),"Scanning created/loaded a custom library before user opt-in");
    check(p->presets.all().size()==634&&p->getNumPrograms()==754,"Custom library moved factory host slots");
    check(CustomSounds::validReference({})&&!CustomSounds::validReference(juce::var("not a reference")),"Custom reference validation is permissive");
    check(MaizePlayer::validatePlayerFile(root.getChildFile("missing.dll")).failed(),"Missing player DLL accepted");
    check(p->customSounds.saveAs("No player",p->rawSnapshot()).failed(),"Custom Save As accepted no active instrument");
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());auto* gba=dynamic_cast<GbaEditor*>(editor.get());check(gba!=nullptr,"Custom feature has no real editor");
        auto* start=customButton(*editor,"START");check(start!=nullptr,"Preset browser START missing");start->onClick();
        auto* category=dynamic_cast<juce::ComboBox*>(customNamed(*editor,"Preset category"));check(category!=nullptr,"Preset category menu missing");
        int customId=0;for(int i=0;i<category->getNumItems();++i)if(category->getItemText(i)=="Custom Sounds")customId=category->getItemId(i);check(customId!=0,"Custom Sounds missing from preset folders");category->setSelectedId(customId,juce::sendNotificationSync);
        check(customNamed(*editor,"Custom Sounds browser")!=nullptr,"Custom Sounds category failed to open real controls");
        auto* panel=dynamic_cast<CustomSoundsPanel*>(customNamed(*editor,"Custom Sounds browser"));check(panel!=nullptr,"Custom browser import target missing");
        check(gba->isInterestedInFileDrag({root.getChildFile("bank.mse").getFullPathName()})&&panel->isInterestedInFileDrag({root.getChildFile("player.dll").getFullPathName(),root.getChildFile("bank.mse").getFullPathName()}),"MSE and matching player drag target rejected");
        juce::StringArray many;for(int i=0;i<CustomSounds::maxImportFiles;++i)many.add(root.getChildFile("Drop "+juce::String(i)+".mse").getFullPathName());
        check(gba->isInterestedInFileDrag(many)&&panel->isInterestedInFileDrag(many),"Main window or browser rejected a full multi-file MSE selection");
        many.add(root.getChildFile("player.dll").getFullPathName());check(gba->isInterestedInFileDrag(many)&&panel->isInterestedInFileDrag(many),"Batch plus matching player DLL was rejected");
        many.add(root.getChildFile("Overflow.mse").getFullPathName());check(!gba->isInterestedInFileDrag(many)&&!panel->isInterestedInFileDrag(many),"Oversized drop was accepted");
        check(customButton(*panel,"IMPORT MSE FILES")!=nullptr,"Clear multi-file import control is missing");
        check(!gba->isInterestedInFileDrag({root.getChildFile("bank.ch1").getFullPathName()})&&!panel->isInterestedInFileDrag({"../bank.mse"}),"Removed CH1 or relative path accepted");
        const auto picture=juce::File::getCurrentWorkingDirectory().getChildFile("ui-snapshots/Custom-Sounds-empty.png");picture.getParentDirectory().createDirectory();juce::FileOutputStream output(picture);output.setPosition(0);output.truncate();juce::PNGImageFormat png;check(png.writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()),output),"Custom browser screenshot failed");
    }
    const auto playerPath=juce::SystemStats::getEnvironmentVariable("GBA_MAIZE_TEST_PLAYER",{}),bankPath=juce::SystemStats::getEnvironmentVariable("GBA_MAIZE_TEST_BANK",{});
    if(playerPath.isEmpty()||bankPath.isEmpty()){std::cout<<"PASS Custom Sounds empty library, real browser, safe metadata and drop acceptance (external fixture not supplied)\n";return checks;}
#if JUCE_WINDOWS
    const juce::File player(playerPath),bank(bankPath);check(player.existsAsFile()&&bank.existsAsFile(),"Private player fixture missing");
    p->customSounds.configurePlayer(player);p->customSounds.importBank(bank);
    check(waitCustom([&]{const auto v=p->customSounds.view();return v.enabled&&!v.loading&&!v.entries.empty();}),"Private MSE import/player initialization did not finish");
    const auto original=p->customSounds.view().selected;check(p->presetCategory()=="Custom Sounds"&&!p->romHacks.enabled(),"Custom activation did not switch the source");
    const float peak=customNote(*p);check(peak>.0001f&&peak<=.951f,"Imported MSE produced no audible safe output");
    customSet(*p,"volume",0);p->reset();{juce::AudioBuffer<float> warm(2,257);juce::MidiBuffer none;for(int i=0;i<32;++i)p->processBlock(warm,none);}check(customNote(*p)<.00001f,"Custom master volume is inactive");customSet(*p,"volume",.61f);customSet(*p,"filter.cutoff",4321);customSet(*p,"filter.resonance",.3f);customSet(*p,"amp.attack",.02f);customSet(*p,"fx.reverb",.22f);
    check(p->customSounds.saveAs("Private custom variation",p->rawSnapshot()).wasOk(),"Custom Save As failed");const auto variation=p->customSounds.view().selected;check(variation!=original&&p->customSounds.view().entries.size()==2,"Custom Save As overwrote imported instrument");
    check(p->customSounds.rename(variation,"Private renamed sound").wasOk()&&p->customSounds.displayName()=="Private renamed sound","Custom rename not reflected in display");
    check(p->presets.saveAs("Wrong synthesis format").failed(),"Synthesis Save As silently stripped the custom instrument");
    auto descriptor=p->customSounds.saveState(p->rawSnapshot());check(CustomSounds::validReference(descriptor)&&descriptor["playerState"].toString().isNotEmpty(),"Opaque player state was not captured");
    auto bad=juce::JSON::parse(juce::JSON::toString(descriptor));bad.getDynamicObject()->setProperty("asset","../escape");check(!CustomSounds::validReference(bad),"Custom asset traversal accepted");
    bad=juce::JSON::parse(juce::JSON::toString(descriptor));bad["parameters"].getDynamicObject()->setProperty("volume",1e99);check(!CustomSounds::validReference(bad),"Out-of-range custom output value accepted");
    juce::MemoryBlock state;p->getStateInformation(state);const auto settings=p->rawSnapshot();
    auto restored=std::make_unique<GbaProcessor>(root);restored->setRateAndBufferSizeDetails(48000,257);restored->prepareToPlay(48000,257);restored->setStateInformation(state.getData(),int(state.getSize()));
    check(waitCustom([&]{return restored->customSounds.enabled()&&!restored->customSounds.view().loading;}),"Project custom state failed to restore without an editor");restored->setCurrentProgram(restored->getCurrentProgram());restored->servicePendingProgram();
    check(restored->customSounds.enabled()&&restored->presetName()=="Private renamed sound","DAW program echo replaced restored custom sound");
    for(std::size_t i=0;i<gba::parameterCount;++i)check(std::abs(restored->rawSnapshot().values[i]-settings.values[i])<std::max(.00001f,(gba::specs[i].max-gba::specs[i].min)*.000001f),"Project custom output parameters changed");
    check(customNote(*restored)>.0001f,"Restored project is silent");
    check(restored->customSounds.saveAs("Duplicate instance copy",restored->rawSnapshot()).wasOk(),"Second instance could not save custom preset");
    p->loopPlayer.select(0,0,4);p->loopPlayer.setTempo(150);p->loopPlayer.setFollowTempo(false);check(p->saveLoopScene("Private custom scene","").wasOk(),"Custom loop scene could not save");const auto scene=p->currentLoopSceneId();
    check(p->renderLoopWave(28001).wasOk(),"Custom loop WAV did not start");check(waitCustom([&]{return !p->loopExport.view().busy;}),"Custom loop WAV render stalled");const auto wave=p->loopExport.view();check(wave.ready&&wave.wav.existsAsFile(),"Custom loop WAV export failed");
    juce::AudioFormatManager formats;formats.registerBasicFormats();std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(wave.wav));check(reader&&reader->lengthInSamples>1000,"Custom WAV is not readable");juce::AudioBuffer<float> exported(2,int(reader->lengthInSamples));check(reader->read(&exported,0,exported.getNumSamples(),0,true,true)&&exported.getMagnitude(0,exported.getNumSamples())>.0001f,"Custom exported loop has no audio");
    p->presets.restoreDefault();check(!p->customSounds.enabled(),"Native preset did not exit custom mode");check(p->loadLoopScene(scene).wasOk()&&p->customSounds.enabled(),"Loop scene did not restore custom instrument");
    check(p->customSounds.remove(variation).wasOk(),"Custom delete failed");p->customSounds.refresh();check(waitCustom([&]{return !p->customSounds.view().loading;}),"Custom refresh failed");
    check(p->customSounds.canRestore(descriptor).wasOk(),"Deleting a preset broke saved project assets");
    for(double rate:{44100.,48000.,96000.}){p->prepareToPlay(rate,257);p->reset();check(customNote(*p)>.0001f,"Custom player sample-rate change failed");}
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());auto* select=customButton(*editor,"SELECT");check(select!=nullptr,"Custom advanced SELECT missing");select->onClick();auto* skins=dynamic_cast<juce::ComboBox*>(customNamed(*editor,"UI skin"));check(skins&&skins->getNumItems()==50,"Custom mode blocked skin controls");check(customButton(*editor,"EDIT MAIZE PLAYER")!=nullptr,"Advanced player controls missing");
        auto* tabs=dynamic_cast<juce::TabbedComponent*>(customNamed(*editor,"Advanced tabs"));check(tabs&&tabs->getTabNames().contains("OUTPUT & VOICES"),"Custom output effects editor missing");
    }
    p->customSounds.showEditor();restored->customSounds.showEditor();pumpCustom(100);p->customSounds.closeEditor();restored->customSounds.closeEditor();
    const auto sf=root.getChildFile("switch.sf2");auto fixture=sf2fixture::bank();check(sf.replaceWithData(fixture.data(),fixture.size()),"Source-switch SF2 fixture failed");p->romHacks.loadFile(sf);check(p->romHacks.waitUntilIdle(10000),"SoundFont switch stalled");check(p->romHacks.enabled()&&!p->customSounds.enabled(),"SoundFont activation did not release custom mode");
    p->customSounds.load(original);check(waitCustom([&]{return p->customSounds.enabled()&&!p->customSounds.view().loading;}),"Returning to custom bank failed");check(!p->romHacks.enabled(),"Returning to custom bank left SoundFont enabled");
    {
        juce::String error;auto offline=p->customSounds.playbackCopy(48000,257,p->snapshot(),error);check(offline&&offline.use_count()>=2,"Export player has no UI lifetime owner");
        p->presets.restoreDefault();pumpCustom(150);
        check(offline.use_count()>=2,"Switching source released the export player's UI owner");
        std::thread worker([copy=std::move(offline)]() mutable {std::array<float,257> l{},r{};copy->midi(0x90,48,100);copy->render(l.data(),r.data(),257);copy.reset();});worker.join();pumpCustom(150);
        p->customSounds.load(original);check(waitCustom([&]{return p->customSounds.enabled()&&!p->customSounds.view().loading;}),"Custom instrument failed after worker retirement/source switch");
    }
    {
        const auto before=p->customSounds.view();const auto active=p->presetId();const auto saved=p->rawSnapshot();
        const auto one=root.getChildFile("Multi one"),two=root.getChildFile("Multi two");one.createDirectory();two.createDirectory();
        const auto first=one.getChildFile(bank.getFileName()),second=two.getChildFile(bank.getFileName());check(bank.copyFileTo(first)&&bank.copyFileTo(second),"Private batch fixture copy failed");
        std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());auto* gba=dynamic_cast<GbaEditor*>(editor.get());check(gba!=nullptr,"Real batch drop editor missing");
        struct BatchAudio {
            std::atomic<bool> stop{false},finite{true};std::atomic<float> peak{0};std::thread thread;
            void join(){stop=true;if(thread.joinable())thread.join();}~BatchAudio(){join();}
        } sounding;
        sounding.thread=std::thread([&]{juce::AudioBuffer<float> audio(2,257);int blocks=0;while(!sounding.stop.load()||blocks<8){juce::MidiBuffer midi;if(blocks++==0)midi.addEvent(juce::MidiMessage::noteOn(1,48,.8f),0);p->processBlock(audio,midi);for(int c=0;c<2;++c)for(int i=0;i<257;++i)if(!std::isfinite(audio.getSample(c,i)))sounding.finite=false;sounding.peak=std::max(sounding.peak.load(),audio.getMagnitude(0,257));std::this_thread::sleep_for(std::chrono::milliseconds(1));}juce::MidiBuffer off;off.addEvent(juce::MidiMessage::noteOff(1,48),0);p->processBlock(audio,off);});
        gba->filesDropped({first.getFullPathName(),second.getFullPathName()},100,100);
        check(waitCustom([&]{auto v=p->customSounds.view();return !v.loading&&v.batch.total==2;}),"Multi-file UI drop did not finish importing real MSE banks");
        sounding.join();check(sounding.finite&&sounding.peak.load()>.0001f,"Live audio stopped or became nonfinite during multi-file copying");
        const auto imported=p->customSounds.view();check(imported.entries.size()==before.entries.size()+2&&imported.batch.imported==2&&imported.batch.failed==0,"Real MSE batch dropped files");
        check(imported.enabled&&imported.selected==before.selected&&p->presetId()==active&&p->rawSnapshot().values==saved.values,"Bulk import replaced the currently playing instrument or settings");
        check(customNote(*p)>.0001f,"Current instrument stopped playing after bulk import");
        for(const auto& e:imported.entries)if(std::none_of(before.entries.begin(),before.entries.end(),[&](const auto& old){return old.id==e.id;})){
            p->customSounds.load(e.id);check(waitCustom([&]{auto v=p->customSounds.view();return !v.loading&&v.selected==e.id&&v.enabled;}),"A newly batch-imported bank could not load");check(customNote(*p)>.0001f,"A newly batch-imported MSE bank is silent");
        }
    }
    const auto hostFixture=juce::SystemStats::getEnvironmentVariable("GBA_MAIZE_HOST_STATE_FILE",{});
    if(hostFixture.isNotEmpty()){
        auto hosted=std::make_unique<GbaProcessor>();hosted->setRateAndBufferSizeDetails(48000,257);hosted->prepareToPlay(48000,257);hosted->customSounds.configurePlayer(player);hosted->customSounds.importBank(bank);
        check(waitCustom([&]{return hosted->customSounds.enabled()&&!hosted->customSounds.view().loading;}),"Hosted bank fixture did not load into the standard AppData library");
        juce::MemoryBlock bytes;hosted->getStateInformation(bytes);check(juce::File(hostFixture).replaceWithData(bytes.getData(),bytes.getSize()),"Could not save the private VST3 state fixture");
    }
    std::cout<<"PASS private native MSE: audible/finite peak="<<peak<<", output volume, custom Save As/rename/delete, project and scene recall, WAV export, three sample rates, native editor and source switching\n";
#else
    check(false,"Private Maize playback requires Windows x64");
#endif
    return checks;
}
