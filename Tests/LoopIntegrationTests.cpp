#include "PluginEditor.h"
#include "LoopMidi.h"
#include "SoundFontFixture.h"
#include <iostream>
#include <stdexcept>
#include <set>

namespace {
int checks=0;
void ensure(bool ok,const char* text){++checks;if(!ok)throw std::runtime_error(text);}
juce::Component* named(juce::Component& c,const juce::String& name){if(c.getName()==name)return &c;for(auto* child:c.getChildren())if(auto* found=named(*child,name))return found;return nullptr;}
juce::TextButton* button(juce::Component& c,const juce::String& label){if(auto* b=dynamic_cast<juce::TextButton*>(&c);b&&b->getButtonText()==label)return b;for(auto* child:c.getChildren())if(auto* b=button(*child,label))return b;return nullptr;}
void set(GbaProcessor& p,const char* id,float value){auto* parameter=p.state.getParameter(id);ensure(parameter!=nullptr,"Loop test parameter missing");parameter->setValueNotifyingHost(parameter->convertTo0to1(value));}
float render(GbaProcessor& p,int blocks){float peak=0;juce::AudioBuffer<float> audio(2,257);for(int i=0;i<blocks;++i){juce::MidiBuffer midi;p.processBlock(audio,midi);peak=std::max(peak,audio.getMagnitude(0,257));}return peak;}
juce::DocumentWindow* window(juce::DocumentWindow* skip=nullptr){auto& desktop=juce::Desktop::getInstance();for(int i=0;i<desktop.getNumComponents();++i)if(auto* w=dynamic_cast<juce::DocumentWindow*>(desktop.getComponent(i));w&&w!=skip&&w->getName()=="Loop Generator window")return w;return nullptr;}
void picture(juce::Component& c,const juce::String& name){auto image=c.createComponentSnapshot(c.getLocalBounds());const auto file=juce::File::getCurrentWorkingDirectory().getChildFile("ui-snapshots/"+name);ensure(file.getParentDirectory().createDirectory().wasOk(),"Loop screenshot directory failed");juce::FileOutputStream output(file);ensure(output.openedOk(),"Loop screenshot file failed");ensure(juce::PNGImageFormat().writeImageToStream(image,output),"Loop screenshot encode failed");}
}
int runLoopIntegrationTests(){
    const auto folder=juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("gba2-loops-"+juce::Uuid().toString());
    {
        auto p=std::make_unique<GbaProcessor>(folder);p->setRateAndBufferSizeDetails(48000,257);p->prepareToPlay(48000,257);
        for(const char* id:{"fx.reverb","fx.delay","fx.chorus","fx.flanger","fx.phaser","fx.wow","fx.saturation","fx.distortion"})set(*p,id,0);
        set(*p,"amp.attack",.001f);set(*p,"amp.release",.01f);set(*p,"amp.sustain",.8f);set(*p,"filter.cutoff",18000);
        p->loopPlayer.select(2,7,8);p->loopPlayer.play(true);ensure(render(*p,500)>.001f,"Loop does not play the selected native synth preset");
        p->loopPlayer.play(false);render(*p,200);ensure(render(*p,4)<.00001f,"Loop Stop left a native synth note held");
        const auto bank=sf2fixture::bank();const auto bankFile=folder.getChildFile("Loop Test.sf2");ensure(folder.createDirectory().wasOk()&&bankFile.replaceWithData(bank.data(),bank.size()),"Loop SF2 fixture failed");
        p->romHacks.loadFile(bankFile);ensure(p->romHacks.waitUntilIdle(10000)&&p->romHacks.enabled(),"Loop SF2 load failed");p->loopPlayer.select(1,0,4);p->loopPlayer.play(true);
        ensure(render(*p,500)>.001f,"Loop does not play the selected SoundFont instrument");p->loopPlayer.play(false);render(*p,400);ensure(render(*p,4)<.00001f,"Loop Stop left a SoundFont note held");p->romHacks.useSoundFont(false);
        p->loopPlayer.setTempo(93);p->loopPlayer.setFollowTempo(false);p->loopPlayer.select(9,6,16);
        juce::MemoryBlock state;p->getStateInformation(state);auto restored=std::make_unique<GbaProcessor>(folder.getChildFile("Restored"));restored->setStateInformation(state.getData(),int(state.getSize()));
        const auto recipe=restored->loopPlayer.recipe();ensure(recipe.clip==9&&recipe.root==6&&recipe.bars==16&&restored->loopPlayer.manualTempo()==93&&!restored->loopPlayer.followsTempo(),"Project lost loop settings");ensure(!restored->loopPlayer.playing(),"Restoring a project auto-started loop audio");
        ensure(p->getNumPrograms()==754&&p->getParameters().size()==64,"Loop feature changed stable programs or parameters");
        // The appended bank reaches real processor audio, not just the preview drawing.
        p->loopPlayer.setTempo(150);p->loopPlayer.setFollowTempo(false);
        int ohioTakes=0;
        for(std::size_t i=0;i<gba::loops::clips.size();++i)if(gba::loops::styles[std::size_t(gba::loops::clips[i].style)]=="Ohio / Midwest Bounce"){
            ++ohioTakes;p->loopPlayer.select(int(i),0,8);p->loopPlayer.play(true);
            ensure(render(*p,500)>.001f,"New Ohio melody did not produce native synth audio");
            p->loopPlayer.play(false);render(*p,200);ensure(render(*p,4)<.00001f,"New Ohio melody left a note held after Stop");
        }
        ensure(ohioTakes==8,"Ohio bank is missing original source takes");
        // Appended original Detroit/Flint transcriptions reach real processor
        // audio through both an unchanged factory sound and the loaded SF2 bank.
        auto piano=std::find_if(p->presets.all().begin(),p->presets.all().end(),[](const auto& patch){return patch.name=="Detroit Brick Hammer Piano";});
        ensure(piano!=p->presets.all().end(),"Detroit piano fixture missing");p->presets.load(piano->id);int flintTakes=0;
        for(std::size_t i=0;i<gba::loops::clips.size();++i)if(gba::loops::styles[std::size_t(gba::loops::clips[i].style)]=="Detroit / Flint Bounce"){
            ++flintTakes;p->romHacks.useSoundFont(false);p->loopPlayer.select(int(i),0,8);p->loopPlayer.play(true);ensure(render(*p,500)>.001f,"New Flint take produced no factory piano audio");
            p->loopPlayer.play(false);render(*p,20);p->romHacks.useSoundFont(true);p->loopPlayer.play(true);ensure(render(*p,500)>.001f,"New Flint take produced no SoundFont audio");
            p->loopPlayer.play(false);render(*p,400);ensure(render(*p,4)<.00001f,"New Flint take left a SoundFont note held");
        }
        ensure(flintTakes==15,"Detroit / Flint bank is incomplete");p->romHacks.useSoundFont(false);p->presets.restoreDefault(false);
        // Preserve the short test envelope/FX setup for subsequent transfer tests.
        for(const char* id:{"fx.reverb","fx.delay","fx.chorus","fx.flanger","fx.phaser","fx.wow","fx.saturation","fx.distortion"})set(*p,id,0);
        set(*p,"amp.attack",.001f);set(*p,"amp.release",.01f);set(*p,"amp.sustain",.8f);set(*p,"filter.cutoff",18000);
        // History is owned by each processor, serialized by stable take IDs.
        for(int family=-1;family<int(gba::loops::styles.size());++family){
            const int initial=p->loopChoicesRemaining(family);ensure(initial>=(family==20?5:6),"Expanded style bank is missing takes");
            std::set<int> heard;for(int i=0;i<initial/2;++i){const int selected=p->randomLoop(family,i%12,i%2?8:16);ensure(heard.insert(selected).second,"Random repeated before project save");}
            p->getStateInformation(state);restored->setStateInformation(state.getData(),int(state.getSize()));
            ensure(restored->loopChoicesRemaining(family)==p->loopChoicesRemaining(family),"DAW state lost shuffle progress");
            for(int i=initial/2;i<initial;++i){const int selected=restored->randomLoop(family,i%12,4);ensure(heard.insert(selected).second,"Reload/key/bar change repeated a consumed take");}
            ensure(restored->loopChoicesRemaining(family)==0,"Restored shuffle did not exhaust its source set");
        }
        p->loopPlayer.play(false);restored->loopPlayer.play(false);
        for(int bars:{4,8,16})for(int key=0;key<12;++key){
            juce::MemoryBlock bytes;ensure(writeExistingLoopMidi({3,key,bars},93,bytes),"MIDI export failed");juce::MemoryInputStream input(bytes,false);juce::MidiFile file;ensure(file.readFrom(input)&&file.getNumTracks()==1&&file.getTimeFormat()==960,"Exported MIDI format is invalid");
            const auto* track=file.getTrack(0);ensure(track&&track->getEndTime()==bars*4*960,"Exported MIDI lost its requested bar length");int ons=0,offs=0;
            for(int i=0;i<track->getNumEvents();++i){const auto& m=track->getEventPointer(i)->message;if(m.isNoteOn()){++ons;ensure(m.getChannel()==1&&m.getTimeStamp()<bars*4*960,"Exported source note is out of range");}else if(m.isNoteOff())++offs;}
            ensure(ons>0&&ons==offs,"Exported MIDI contains hanging or missing notes");
        }
        std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());editor->setSize(1280,646);editor->setVisible(true);
        auto* rom=named(*editor,"ROM Hacks cartridge");auto* loop=dynamic_cast<juce::TextButton*>(named(*editor,"Loop Generator cartridge"));ensure(rom&&loop,"Loop cartridge missing");
        ensure(loop->getX()==editor->getWidth()-rom->getRight()&&loop->getWidth()==rom->getWidth()&&loop->getHeight()==rom->getHeight(),"Loop cartridge is not mirrored across the volume knob");
        for(int width:{960,1280,1920}){editor->setSize(width,int(std::round(width*646.0/1280)));ensure(rom->getWidth()==loop->getWidth()&&rom->getY()==loop->getY()&&std::abs(loop->getX()-(width-rom->getRight()))<=1,"Cartridge mirror broke when resized");}
        editor->setSize(1280,646);loop->onClick();auto* popup=window();ensure(popup&&popup->isVisible(),"Cartridge did not open a separate loop window");auto* content=popup->getContentComponent();ensure(content!=nullptr,"Loop browser content missing");
        auto* style=dynamic_cast<juce::ComboBox*>(named(*content,"Loop style"));auto* length=dynamic_cast<juce::ComboBox*>(named(*content,"Loop bars"));ensure(style&&style->getNumItems()==int(gba::loops::styles.size())+1&&length&&length->getNumItems()==3,"Loop genre or bar choices missing");
        const auto old=gba::loops::Composer::fingerprint(p->loopPlayer.selectedSnapshot());auto* random=button(*content,"RANDOM MELODY");ensure(random!=nullptr,"Random melody button missing");random->onClick();ensure(p->loopPlayer.playing()&&p->loopPlayer.recipe().imported&&p->loopPlayer.customSnapshot()->origin==1&&gba::loops::Composer::fingerprint(p->loopPlayer.selectedSnapshot())!=old,"Fresh source selection repeated its notes or did not audition");
        length->setSelectedId(16,juce::sendNotificationSync);ensure(p->loopPlayer.recipe().bars==16,"Bar selector does not reach playback");
#if JUCE_WINDOWS
        auto* keys=dynamic_cast<juce::MidiKeyboardComponent*>(named(*content,"Loop key keyboard"));ensure(keys!=nullptr,"Loop key piano missing");
        const auto key=keys->getRectangleForKey(66);const auto point=key.getCentre();const auto now=juce::Time::getCurrentTime();
        juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(),point,juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,keys,keys,now,point,now,1,false);
        keys->mouseDown(event);keys->mouseUp(event);ensure(p->loopPlayer.recipe().root==6&&p->loopPlayer.playing(),"Piano key did not select F sharp and audition the melody");
#endif
        auto* drop=dynamic_cast<juce::FileDragAndDropTarget*>(content);ensure(drop!=nullptr,"MIDI drop target missing");
        juce::MemoryBlock supplied;ensure(writeExistingLoopMidi({int(gba::loops::clips.size())-1,0,8},120,supplied),"Supplied source MIDI preparation failed");const auto dropped=folder.getChildFile("Supplied chords.mid");ensure(dropped.replaceWithData(supplied.getData(),supplied.getSize()),"Supplied MIDI write failed");
        ensure(drop->isInterestedInFileDrag({dropped.getFullPathName()}),"MIDI drag target rejected .mid");drop->filesDropped({dropped.getFullPathName()},300,160);ensure(p->loopPlayer.recipe().imported&&p->loopPlayer.customSnapshot()!=nullptr,"Dropping MIDI did not select editable source");
        auto* shuffle=button(*content,"SHUFFLE NOTES");ensure(shuffle!=nullptr,"Shuffle Notes control missing");const auto importedKeys=p->loopPlayer.customSnapshot();shuffle->onClick();const auto movedKeys=p->loopPlayer.customSnapshot();std::multiset<int> aKeys,bKeys;for(const auto& n:importedKeys->notes)aKeys.insert(n.key);for(const auto& n:movedKeys->notes)bKeys.insert(n.key);ensure(aKeys==bKeys,"UI shuffle inserted new pitches");
        ensure(p->prepareLoopMidi().wasOk()&&p->loopExport.view().midiReady&&!p->loopExport.view().busy&&!p->loopExport.view().ready,"MIDI import/shuffle started an unwanted WAV render");
        auto* prepare=button(*content,"PREPARE WAV");ensure(prepare!=nullptr,"Explicit WAV render control missing");prepare->onClick();
        const auto limit=juce::Time::getMillisecondCounterHiRes()+30000;while(!p->loopExport.view().ready&&juce::Time::getMillisecondCounterHiRes()<limit)juce::MessageManager::getInstance()->runDispatchLoopUntil(25);
        const auto transfer=p->loopExport.view();ensure(transfer.ready&&transfer.wav.existsAsFile()&&transfer.midi.existsAsFile(),"UI background transfer never became ready");
        ensure(button(*content,"FL PLAYLIST / DRAG")&&button(*content,"MIDI TO INSTRUMENT"),"WAV/MIDI drag controls missing");
#if JUCE_WINDOWS
        auto* copy=dynamic_cast<juce::TextButton*>(named(*content,"Copy MIDI to clipboard"));ensure(copy!=nullptr,"MIDI clipboard control missing");
        const auto beforeCopy=p->loopPlayer.selectedSnapshot();copy->onClick();
        ensure(OpenClipboard(static_cast<HWND>(popup->getPeer()->getNativeHandle()))!=FALSE,"Could not inspect MIDI clipboard");
        const auto standard=GetClipboardData(RegisterClipboardFormatW(L"Standard MIDI File"));
        juce::MemoryBlock actual;const auto* pointer=standard?GlobalLock(standard):nullptr;
        juce::MemoryBlock expected;transfer.midi.loadFileAsData(expected);
        if(pointer&&GlobalSize(standard)>=expected.getSize())actual.append(pointer,expected.getSize());if(pointer)GlobalUnlock(standard);
        const auto data=GetClipboardData(CF_HDROP);wchar_t copied[32768]{};const auto copiedLength=data?DragQueryFileW(static_cast<HDROP>(data),0,copied,32768):0;
        CloseClipboard();
        ensure(actual==expected&&actual.getSize()>14,"Standard MIDI clipboard is not the exact SMF payload");
        juce::MemoryInputStream clipboardInput(actual,false);juce::MidiFile clipboardMidi;ensure(clipboardMidi.readFrom(clipboardInput)&&clipboardMidi.getNumTracks()==1&&clipboardMidi.getTimeFormat()==960,"MIDI clipboard cannot be parsed as a note track");
        ensure(copiedLength>0&&juce::File(juce::String(copied))==transfer.midi,"Clipboard file path does not match exported MIDI");
        ensure(popup->isVisible()&&gba::loops::Composer::fingerprint(p->loopPlayer.selectedSnapshot())==gba::loops::Composer::fingerprint(beforeCopy)&&!p->loopExport.view().busy,"MIDI copy closed the browser, changed notes or started a WAV render");
        const auto sequence=GetClipboardSequenceNumber();const auto malformed=folder.getChildFile("Invalid clipboard.mid");ensure(malformed.replaceWithText("not MIDI"),"Invalid clipboard fixture failed");
        ensure(!LoopExport::copyMidiFile(malformed,popup->getPeer()->getNativeHandle())&&GetClipboardSequenceNumber()==sequence,"Invalid MIDI destroyed the existing clipboard");
        const auto unicode=folder.getChildFile(juce::String::fromUTF8("Copied Notes \xc3\xa9.mid"));ensure(transfer.midi.copyFileTo(unicode)&&LoopExport::copyMidiFile(unicode,popup->getPeer()->getNativeHandle()),"Unicode MIDI clipboard copy failed");
        ensure(OpenClipboard(static_cast<HWND>(popup->getPeer()->getNativeHandle()))!=FALSE,"Could not inspect Unicode MIDI clipboard");const auto unicodeData=GetClipboardData(CF_HDROP);wchar_t unicodePath[32768]{};const auto unicodeLength=unicodeData?DragQueryFileW(static_cast<HDROP>(unicodeData),0,unicodePath,32768):0;CloseClipboard();ensure(unicodeLength>0&&juce::File(juce::String(unicodePath))==unicode,"Unicode MIDI path was corrupted");
#endif
        auto* instrument=dynamic_cast<juce::ComboBox*>(named(*content,"Loop instrument"));ensure(instrument&&instrument->getNumItems()>=int(p->presets.all().size()),"Loop instrument selector is missing presets");
        instrument->setSelectedId(2,juce::sendNotificationSync);ensure(p->romHacks.enabled()&&p->romHacks.view().selected==1,"Loop instrument selector did not choose loaded SoundFont");instrument->setSelectedId(100000,juce::sendNotificationSync);ensure(!p->romHacks.enabled(),"Loop instrument selector did not switch back to synth");
        picture(*content,"Loop-Generator-0231.png");picture(*editor,"Loop-Cartridges-0231.png");
        for(int skin=0;skin<50;++skin){p->setEditorSkin(skin);juce::MessageManager::getInstance()->runDispatchLoopUntil(65);auto* theme=dynamic_cast<ConsoleLook*>(&content->getLookAndFeel());ensure(theme&&theme->skin()==skin&& &content->getLookAndFeel()!=&editor->getLookAndFeel(),"Independent loop window lost the selected skin");}
        popup->closeButtonPressed();ensure(!p->loopPlayer.playing()&&!popup->isVisible(),"Closing the loop browser left hidden playback running");loop->onClick();ensure(window()==popup&&popup->isVisible(),"Reopening created a duplicate loop browser");
        const int beforeClose=p->loopChoicesRemaining(style->getSelectedId()-2);popup->closeButtonPressed();loop->onClick();ensure(p->loopChoicesRemaining(style->getSelectedId()-2)==beforeClose,"Closing the loop window reset its shuffle history");
        const auto retainedNotes=gba::loops::Composer::fingerprint(p->loopPlayer.selectedSnapshot());
        p->loopPlayer.play(true);editor.reset();ensure(p->loopPlayer.playing()&&window()==popup&&popup->isVisible()&&popup->getContentComponent()==content,"Host editor shutdown destroyed the floating browser or its playback");
        p->setEditorSkin(3);juce::MessageManager::getInstance()->runDispatchLoopUntil(75);auto* retainedTheme=dynamic_cast<ConsoleLook*>(&content->getLookAndFeel());ensure(retainedTheme&&retainedTheme->skin()==3,"Floating browser's theme depended on a destroyed editor");
        editor.reset(p->createEditor());editor->setVisible(true);auto* reopened=dynamic_cast<juce::TextButton*>(named(*editor,"Loop Generator cartridge"));ensure(reopened!=nullptr,"Recreated host editor lost cartridge");reopened->onClick();ensure(window()==popup&&popup->getContentComponent()==content&&gba::loops::Composer::fingerprint(p->loopPlayer.selectedSnapshot())==retainedNotes,"Editor recreation replaced the browser or its notes");
        restored->showLoopBrowser();auto* second=window(popup);ensure(second&&second!=popup&&second->isVisible(),"Two instances shared a floating browser");
        restored->loopPlayer.play(true);popup->closeButtonPressed();ensure(!p->loopPlayer.playing()&&restored->loopPlayer.playing()&&second->isVisible(),"Closing one browser stopped or hid another instance");
        juce::Component::SafePointer<juce::DocumentWindow> secondLifetime(second);restored.reset();ensure(secondLifetime==nullptr&&window()==popup,"Removing one instance damaged another browser");
        juce::Component::SafePointer<juce::DocumentWindow> lifetime(popup);editor.reset();p->releaseResources();p.reset();ensure(lifetime==nullptr&&window()==nullptr,"Instrument removal leaked its floating browser");
    }
    folder.deleteRecursively();std::cout<<"PASS "<<checks<<" Loop Generator integration checks: synth audio, stop, project state, MIDI export, mirrored cartridge, separate browser, genre/bar/key controls and 50 skins.\n";return checks;
}
