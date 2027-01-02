#include "loops/MusicalShuffle.h"
#include "PluginProcessor.h"
#include "MidiImport.h"
#include "loops/SourceVariation.h"
#include "loops/LoopRegion.h"
#include "UiSkins.h"
#include "PluginEditor.h"
#include "FactoryData.h"
#include <map>

namespace {
// Only editor creation enters this path. Scanning, state restore and audio
// callbacks do not touch the appearance file. Serialize separate DAW processes
// too, so two windows opened at once do not both choose the previous colour.
int launchSkin(const juce::File& root,bool automatic,int fixed) {
    static juce::CriticalSection io;
    static std::map<juce::String,int> previousInProcess;
    const juce::ScopedLock guard(io);
    const auto key=root.getFullPathName();
    juce::InterProcessLock processLock("GBA2-appearance-"+juce::String::toHexString(key.toLowerCase().hashCode64()));
    const bool locked=processLock.enter(250);
    auto found=previousInProcess.find(key);
    int previous=found==previousInProcess.end()?-1:found->second;
    const auto preferences=root.getChildFile("appearance.json");
    if(locked&&preferences.getSize()<=4096) {
        const auto saved=juce::JSON::parse(preferences);
        if(saved["format"].toString()=="gba2.appearance"&&int(saved["schemaVersion"])==1) {
            const auto id=saved["lastSkin"].toString();
            for(std::size_t i=0;i<gba_ui::skins.size();++i)if(id==gba_ui::skins[i].id.data())previous=int(i);
        }
    }
    auto& random=juce::Random::getSystemRandom();
    const int selected=automatic?(previous<0?random.nextInt(int(gba_ui::skins.size())):
        gba_ui::differentSkin(previous,random.nextInt(int(gba_ui::skins.size())-1))):gba_ui::validSkin(fixed);
    previousInProcess[key]=selected;
    if(locked) {
        if(!preferences.isSymbolicLink()&&(!preferences.exists()||preferences.existsAsFile())&&root.createDirectory().wasOk()) {
            auto* object=new juce::DynamicObject();juce::var saved(object);
            object->setProperty("format","gba2.appearance");object->setProperty("schemaVersion",1);
            object->setProperty("lastSkin",gba_ui::skins[std::size_t(selected)].id.data());
            juce::TemporaryFile temporary(preferences);
            if(temporary.getFile().replaceWithText(juce::JSON::toString(saved)))
                temporary.overwriteTargetFileWithTemporary();
        }
        processLock.exit();
    }
    // Read-only app data or a busy external process never prevents UI creation.
    return selected;
}
}

juce::AudioProcessorValueTreeState::ParameterLayout GbaProcessor::createLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for(const auto& spec:gba::specs) {
        auto id=juce::ParameterID(juce::String(spec.id.data()),1);
        if(!spec.choices.empty()) {
            auto choices=juce::StringArray::fromTokens(juce::String(spec.choices.data()),"|","");
            layout.add(std::make_unique<juce::AudioParameterChoice>(id,juce::String(spec.name.data()),choices,int(spec.initial)));
        } else {
            juce::NormalisableRange<float> range(spec.min,spec.max,spec.step,spec.skew);
            layout.add(std::make_unique<juce::AudioParameterFloat>(id,juce::String(spec.name.data()),range,spec.initial));
        }
    }
    return layout;
}
GbaProcessor::GbaProcessor(juce::File dataRoot)
    : AudioProcessor(BusesProperties().withOutput("Stereo output",juce::AudioChannelSet::stereo(),true)),
      state(*this,nullptr,"GBA2_STATE",createLayout()),presets(*this,dataRoot),customSounds(presets.userFolder().getParentDirectory()),romHacks(presets.userFolder().getParentDirectory()),loopExport(presets.userFolder().getParentDirectory()),loopScenes(presets.userFolder().getParentDirectory()),engine(std::make_unique<gba::SynthEngine>()) {
    for(std::size_t i=0;i<raw.size();++i) raw[i]=state.getRawParameterValue(juce::String(gba::specs[i].id.data()));
    setLatencySamples(gba::SynthEngine::latencySamples);
    customSounds.onActivate=[this](const CustomSounds::Entry& e){applyCustomSound(e);};
    customSounds.settingsSnapshot=[this]{return rawSnapshot();};
    customSounds.onStartupDecision=[this](bool attempted){romHacks.completeStartupRecall(!attempted);};
    romHacks.onActivate=[this]{customSounds.use(false);};
    keyboard.addListener(this);presets.restoreDefault(false);romHacks.armStartupRecall(true);customSounds.armStartupRecall();loopRevision=loopPlayer.changeRevision();startTimerHz(20);
}
GbaProcessor::~GbaProcessor() {stopTimer();destroyLoopBrowser();customSounds.shutdown();keyboard.removeListener(this);}
double GbaProcessor::getTailLengthSeconds() const {
    const auto s=snapshot();
    // Include the envelope and cascaded echo/room decay, down to -100 dB
    // relative to their initial feedback level. This also avoids a 30-second
    // truncation estimate for a 1.5-second delay with 85% feedback.
    const auto repeats=[](double feedback) {return feedback>0?std::ceil(std::log(1e-5)/std::log(feedback)):0.0;};
    const double echo=s[gba::Param::Delay]>0?s[gba::Param::DelayTime]*(1+repeats(s[gba::Param::DelayFeedback])):0;
    const double room=s[gba::Param::Reverb]>0?.045*(1+repeats(.5+.46*s[gba::Param::ReverbSize])):0;
    return ((romHacks.enabled()||customSounds.enabled())?std::max(30.0,double(s[gba::Param::Release])):double(s[gba::Param::Release]))+echo+room+.1;
}
void GbaProcessor::prepareToPlay(double sr,int block) {customSounds.prepare(sr,block);engine->setSettings(snapshot());engine->prepare(sr);romHacks.prepare(sr);loopPlayer.prepare(sr);romHacks.startLibrary();customSounds.startLibrary();soundFontMode=romHacks.enabled();modeFade=0;lastLeft=lastRight=0;}
void GbaProcessor::releaseResources() {reset();}
void GbaProcessor::reset() {if(auto* p=customSounds.beginBlock(snapshot()))p->reset();customSounds.endBlock();pendingCustomCount=0;loopPlayer.play(false);loopPlayer.resetAudio();engine->reset();if(auto* sf=romHacks.beginBlock(snapshot()))sf->reset();romHacks.endBlock();active=0;level=0;lastLeft=lastRight=0;}
bool GbaProcessor::isBusesLayoutSupported(const BusesLayout& layout) const {
    return layout.getMainInputChannelSet().isDisabled()&&layout.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();
}
gba::Settings GbaProcessor::snapshot() const noexcept {
    return performanceProfile().apply(rawSnapshot());
}
gba::Settings GbaProcessor::rawSnapshot() const noexcept {
    gba::Settings s;for(std::size_t i=0;i<raw.size();++i)s.values[i]=raw[i]->load(std::memory_order_relaxed);return s;
}
void GbaProcessor::setPerformanceProfile(PerformanceProfile options){performanceBits.store(options.encode());++performanceChanges;}
void GbaProcessor::enqueue(Command c) noexcept {
    int first=0,count=0,second=0,count2=0;commandFifo.prepareToWrite(1,first,count,second,count2);
    if(count>0) {commands[std::size_t(first)]=c;commandFifo.finishedWrite(1);}
    else panicRequested.store(true); // Overflow cannot leave a stuck key.
}
void GbaProcessor::handleNoteOn(juce::MidiKeyboardState*,int c,int n,float v) {enqueue({1,c,n,v});}
void GbaProcessor::handleNoteOff(juce::MidiKeyboardState*,int c,int n,float) {enqueue({2,c,n,0});}
void GbaProcessor::preview() {enqueue({3,1,60,.85f});}
void GbaProcessor::stopPreview() {enqueue({4,1,60,0});}
void GbaProcessor::uiPitch(int value) {pitchRequested.store(juce::jlimit(0,16383,value));}
void GbaProcessor::panic() {loopPlayer.play(false);panicRequested.store(true);}
void GbaProcessor::drainCommands() noexcept {
    int first=0,count=0,second=0,count2=0;commandFifo.prepareToRead(255,first,count,second,count2);
    const auto process=[&](int begin,int amount) {
        for(int i=0;i<amount;++i) {const auto& c=commands[std::size_t(begin+i)];
            if(customMode){if(blockCustom){if(c.kind==1)blockCustom->midi(0x90|(c.channel-1),c.note,juce::jlimit(1,127,int(c.value*127)));if(c.kind==2)blockCustom->midi(0x80|(c.channel-1),c.note,0);if(c.kind==3)blockCustom->preview();if(c.kind==4)blockCustom->stopPreview();}continue;}
            if(soundFontMode){if(auto* sf=romHacks.audio()){
                if(c.kind==1)sf->noteOn(c.channel,c.note,c.value);
                if(c.kind==2)sf->noteOff(c.channel,c.note);
                if(c.kind==3)sf->noteOn(c.channel,c.note,c.value,true);
                if(c.kind==4)sf->stopPreview();
            }continue;}
            if(c.kind==1)engine->noteOn(c.channel,c.note,c.value);
            if(c.kind==2)engine->noteOff(c.channel,c.note);
            if(c.kind==3)engine->noteOn(c.channel,c.note,c.value,true);
            if(c.kind==4)engine->stopPreview();
        }
    };
    process(first,count);process(second,count2);commandFifo.finishedRead(count+count2);
    if(panicRequested.exchange(false)){pendingCustomCount=0;if(blockCustom)blockCustom->reset();engine->allNotesOff(true);if(auto* sf=romHacks.audio())sf->reset();}
    int pitch=pitchRequested.exchange(-1);if(pitch>=0){if(blockCustom)blockCustom->midi(0xe0,pitch&127,pitch>>7);engine->pitchWheel(1,pitch);if(auto* sf=romHacks.audio())sf->pitchWheel(1,pitch);}
}
void GbaProcessor::midi(const juce::MidiMessage& m) noexcept {
    if(customMode){const auto* b=m.getRawData();const int n=m.getRawDataSize();if(n>0&&n<=3){const std::array<int,3> event{int(b[0]),n>1?int(b[1]):0,n>2?int(b[2]):0};if(blockCustom)blockCustom->midi(event[0],event[1],event[2]);else if(pendingCustomCount<int(pendingCustomMidi.size()))pendingCustomMidi[std::size_t(pendingCustomCount++)]=event;else{pendingCustomCount=0;panicRequested=true;}}return;}
    if(soundFontMode){if(auto* sf=romHacks.audio()){
        if(m.isNoteOn())sf->noteOn(m.getChannel(),m.getNoteNumber(),m.getFloatVelocity());
        else if(m.isNoteOff())sf->noteOff(m.getChannel(),m.getNoteNumber());
        else if(m.isPitchWheel())sf->pitchWheel(m.getChannel(),m.getPitchWheelValue());
        else if(m.isController())sf->controller(m.getChannel(),m.getControllerNumber(),m.getControllerValue());
        else if(m.isProgramChange())sf->programChange(m.getChannel(),m.getProgramChangeNumber());
    }return;}
    if(m.isNoteOn())engine->noteOn(m.getChannel(),m.getNoteNumber(),m.getFloatVelocity());
    else if(m.isNoteOff())engine->noteOff(m.getChannel(),m.getNoteNumber());
    else if(m.isPitchWheel())engine->pitchWheel(m.getChannel(),m.getPitchWheelValue());
    else if(m.isController())engine->controller(m.getChannel(),m.getControllerNumber(),m.getControllerValue());
    else if(m.isProgramChange())setCurrentProgram(m.getProgramChangeNumber());
    else if(m.isAllNotesOff())engine->controller(m.getChannel(),123,0);
    else if(m.isAllSoundOff())engine->controller(m.getChannel(),120,0);
}
void GbaProcessor::processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer& messages) {
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();if(buffer.getNumChannels()<2)return;
    const auto settings=snapshot();const bool external=customSounds.enabled();const bool requested=!external&&romHacks.enabled();
    blockCustom=customSounds.beginBlock(settings);
    if(external!=customMode){customMode=external;engine->reset();if(blockCustom)blockCustom->reset();modeFade=240;modeLeft=lastLeft;modeRight=lastRight;if(!external)pendingCustomCount=0;}
    if(customMode&&blockCustom){for(int i=0;i<pendingCustomCount;++i){const auto& e=pendingCustomMidi[std::size_t(i)];blockCustom->midi(e[0],e[1],e[2]);}pendingCustomCount=0;}
    auto* sf=romHacks.beginBlock(settings);
    if(requested!=soundFontMode){soundFontMode=requested;engine->reset();if(sf)sf->reset();modeFade=240;modeLeft=lastLeft;modeRight=lastRight;}
    engine->setSettings(settings);drainCommands();
    int offset=0,total=buffer.getNumSamples();
    auto* left=buffer.getWritePointer(0);auto* right=buffer.getWritePointer(1);
    const auto render=[&](int begin,int count){if(customMode){if(blockCustom)blockCustom->render(left+begin,right+begin,count);}else if(soundFontMode){if(sf)sf->render(left+begin,right+begin,count);}else engine->render(left+begin,right+begin,count);};
    double hostTempo=0;
    if(loopPlayer.followsTempo())if(auto* head=getPlayHead())if(const auto position=head->getPosition())if(const auto bpm=position->getBpm())hostTempo=*bpm;
    const auto& loop=loopPlayer.process(total,hostTempo);int nextLoop=0;
    const auto playLoopUntil=[&](int end){
        while(nextLoop<loop.count&&loop.events[std::size_t(nextLoop)].sample<=end){
            const auto e=loop.events[std::size_t(nextLoop++)];const int at=juce::jlimit(offset,total,e.sample);
            render(offset,at-offset);offset=at;
            if(e.allOff)midi(juce::MidiMessage::controllerEvent(gba::loops::Player::channel,123,0));
            else if(e.on)midi(juce::MidiMessage::noteOn(gba::loops::Player::channel,int(e.key),e.velocity));
            else midi(juce::MidiMessage::noteOff(gba::loops::Player::channel,int(e.key)));
        }
    };
    for(const auto metadata:messages) {
        int at=juce::jlimit(offset,total,metadata.samplePosition);
        playLoopUntil(at);
        render(offset,at-offset);offset=at;if(metadata.numBytes<=3)midi(metadata.getMessage());
    }
    playLoopUntil(total);
    render(offset,total-offset);
    for(int i=0;modeFade>0&&i<total;++i){const float f=float(modeFade--)/240;left[i]=left[i]*(1-f)+modeLeft*f;right[i]=right[i]*(1-f)+modeRight*f;}
    if(total>0){lastLeft=left[total-1];lastRight=right[total-1];}
    messages.clear();active.store(customMode?(blockCustom?blockCustom->activeKeys():0):soundFontMode?(sf?sf->activeVoices():0):engine->activeVoices(),std::memory_order_relaxed);
    romHacks.endBlock();customSounds.endBlock();blockCustom=nullptr;
    level.store(total>0?buffer.getMagnitude(0,total):0,std::memory_order_relaxed);
}
int GbaProcessor::getNumPrograms() {return int(gba::factoryPrograms.size());}
void GbaProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer,juce::MidiBuffer& messages) {
    // Keep MIDI, envelopes and effects moving while the zero-input instrument
    // is muted. In particular, note-offs during bypass must not leave held notes
    // when the host resumes. The fixed-latency DSP path remains warm.
    processBlock(buffer,messages);
    buffer.clear();
}
void GbaProcessor::setCurrentProgram(int i) {if(i>=0&&i<getNumPrograms())pendingProgram.store(i);}
const juce::String GbaProcessor::getProgramName(int i) {return i>=0&&i<getNumPrograms()?juce::String(gba::factoryPrograms[std::size_t(i)].name):juce::String();}
void GbaProcessor::timerCallback(){servicePendingProgram();syncLoopBrowserSkin();const auto r=romHacks.revision(),l=loopPlayer.changeRevision(),p=performanceChanges.load();const auto c=customSounds.revision();if(c!=customRevision||r!=soundFontRevision||l!=loopRevision||p!=shownPerformanceChanges){customRevision=c;soundFontRevision=r;loopRevision=l;shownPerformanceChanges=p;updateHostDisplay(juce::AudioProcessorListener::ChangeDetails{}.withNonParameterStateChanged(true));}}
void GbaProcessor::servicePendingProgram() {
    const int i=pendingProgram.exchange(-1);if(i<0||i>=getNumPrograms())return;
    if(customSounds.enabled()&&customProgramEcho.exchange(-1)==i)return;
    const auto& program=gba::factoryPrograms[std::size_t(i)];
    if(program.patchIndex>=0){presets.load(program.id);return;}
    {
        const juce::ScopedLock lock(metadataLock);
        // Hosts may echo the current program after restoring a project. A
        // retired slot must not replace that project's explicit sound settings.
        if(currentProgram.load()==i&&activePresetId==program.id&&activePresetCategory=="Saved Project")return;
    }
    // Removed categories have no runtime recipes. Keep their host numbers reserved
    // so program automation for every surviving sound continues selecting it.
    presets.restoreDefault(false);
    const juce::ScopedLock lock(metadataLock);
    activePresetId=program.id;activePresetName=program.name;currentProgram.store(i);
}
void GbaProcessor::applyCustomSound(const CustomSounds::Entry& e) {
    const juce::ScopedLock lock(metadataLock);romHacks.useSoundFont(false);removedSamplePlayback=false;
    for(std::size_t i=0;i<gba::parameterCount;++i){auto* p=state.getParameter(gba::specs[i].id.data());p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(e.settings.values[i]));p->endChangeGesture();}
    activePresetId=e.id;activePresetName=e.name;activePresetCategory="Custom Sounds";currentProgram=0;customProgramEcho=0;++performanceChanges;
}
void GbaProcessor::applyPreset(const GbaPreset& p) {
    const juce::ScopedLock lock(metadataLock);
    removedSamplePlayback=false;customSounds.use(false);romHacks.useSoundFont(false);
    // All changes use host-visible parameter notifications; the audio thread reads atomics only.
    for(std::size_t i=0;i<gba::parameterCount;++i) {
        auto* parameter=state.getParameter(juce::String(gba::specs[i].id.data()));
        parameter->beginChangeGesture();parameter->setValueNotifyingHost(parameter->convertTo0to1(p.settings.values[i]));parameter->endChangeGesture();
    }
    activePresetId=p.id;activePresetName=p.name;activePresetCategory=p.category;
    currentProgram.store(0);
    for(std::size_t i=0;i<gba::factoryPrograms.size();++i)if(p.id==gba::factoryPrograms[i].id) {currentProgram.store(int(i));break;}
    stopPreview();
}
juce::String GbaProcessor::presetId() const {const juce::ScopedLock lock(metadataLock);return activePresetId;}
juce::String GbaProcessor::presetName() const {if(customSounds.enabled())return customSounds.displayName();const juce::ScopedLock lock(metadataLock);return activePresetName;}
juce::String GbaProcessor::presetCategory() const {if(customSounds.enabled())return "Custom Sounds";const juce::ScopedLock lock(metadataLock);return activePresetCategory;}
juce::String GbaProcessor::stateNotice() const {
    const juce::ScopedLock lock(metadataLock);
    if(removedSamplePlayback)return "Sample playback was removed. Only synthesis settings were restored; the original project file is unchanged.";
    const int program=currentProgram.load();
    if(activePresetCategory=="Saved Project"&&program>=0&&std::size_t(program)<gba::factoryPrograms.size()
       &&gba::factoryPrograms[std::size_t(program)].patchIndex<0)
        return "This factory category was removed. The sound saved in your project was restored. Use Save As to keep a user preset.";
    return {};
}
void GbaProcessor::setEditorSkin(int index) {
    const int selected=gba_ui::validSkin(index);
    if(editorSkin.exchange(selected)!=selected)
        updateHostDisplay(juce::AudioProcessorListener::ChangeDetails{}.withNonParameterStateChanged(true));
}
void GbaProcessor::setNewSkinOnLaunch(bool enabled) {
    if(newSkinOnLaunch.exchange(enabled)!=enabled)
        updateHostDisplay(juce::AudioProcessorListener::ChangeDetails{}.withNonParameterStateChanged(true));
}
void GbaProcessor::initializeEditorAppearance() {
    const juce::ScopedLock lock(metadataLock);
    if(editorAppearanceInitialized)return;
    editorSkin.store(launchSkin(presets.userFolder().getParentDirectory(),newSkinOnLaunch.load(),editorSkin.load()));
    editorAppearanceInitialized=true;
}
void GbaProcessor::renameCurrentPreset(const juce::String& name) {const juce::ScopedLock lock(metadataLock);activePresetName=name;}
juce::Result GbaProcessor::importLoopMidi(const juce::File& file) {
    gba::loops::EditableSequence sequence;auto result=readSuppliedMidi(file,sequence);if(result.failed())return result;
    const juce::ScopedLock lock(metadataLock);const int root=sequence.root;const double bpm=sequence.sourceTempo;const int bar=sequence.barTicks();const int bars=sequence.lengthTicks<=bar*4?4:sequence.lengthTicks<=bar*8?8:16;
    if(!loopPlayer.setCustom(std::move(sequence)))return juce::Result::fail("Could not prepare MIDI source.");
    midiHistory.clear();composition.enabled=false;composition.sourceId.clear();activeLoopSceneId.clear();++performanceChanges;loopPlayer.play(false);loopPlayer.selectCustom(root,bars);loopPlayer.setTempo(bpm);return juce::Result::ok();
}
juce::Result GbaProcessor::shuffleLoopMidi(bool chordBlocks) {
    const juce::ScopedLock lock(metadataLock);auto source=loopPlayer.selectedSnapshot();
    if(source.notes.empty())return juce::Result::fail("This loop is empty. Undo an edit to restore its notes.");
    const auto random=[](std::uint64_t bound){return std::uint64_t(juce::Random::getSystemRandom().nextInt64())%bound;};
    if(chordBlocks? !source.shuffleChordBlocks(random):!gba::loops::MusicalShuffle::apply(source,random))return juce::Result::fail(chordBlocks?"Could not rearrange these chord blocks.":"No movable melody notes in this region. Chords, held bass and phrase endpoints stay intact; try SHUFFLE CHORDS for a chord-only loop.");
    if(!juce::String(source.name).endsWith(" (edited)"))source.name=juce::String(source.name).substring(0,150).toStdString()+" (edited)";
    auto result=commitLoopMidi(std::move(source),true);if(result.wasOk()){composition.sourceId.clear();activeLoopSceneId.clear();++performanceChanges;}return result;
}
juce::Result GbaProcessor::commitLoopMidi(gba::loops::EditableSequence source,bool remember){
    if(!source.finish())return juce::Result::fail("The edited note data is outside supported limits.");
    const auto previous=loopPlayer.selectedSnapshot();const auto recipe=loopPlayer.recipe();
    if(!loopPlayer.setCustom(std::move(source)))return juce::Result::fail("Could not publish edited MIDI.");
    if(remember)midiHistory.remember(previous,recipe.root,recipe.bars);loopPlayer.selectCustom(recipe.root,recipe.bars);return juce::Result::ok();
}
juce::Result GbaProcessor::editableLoopSnapshot(gba::loops::EditableSequence& result,std::uint64_t& revision) const {
    const juce::ScopedLock lock(metadataLock);const auto recipe=loopPlayer.recipe();auto source=loopPlayer.selectedSnapshot();gba::loops::LoopRegion region;
    if(!gba::loops::renderLoopRegion(source,recipe.root,recipe.bars,region,gba::loops::EditableSequence::maxNotes))return juce::Result::fail("This region exceeds 4096 editable notes. Choose fewer bars before editing.");
    source.notes=std::move(region.notes);if(source.rootReference<0)source.rootReference=source.root;source.root=recipe.root;source.lengthTicks=region.endTick;source.serial=0;
    if(!source.finish())return juce::Result::fail("This region is too long to edit. Choose fewer bars.");
    result=std::move(source);revision=loopPlayer.changeRevision();return juce::Result::ok();
}
juce::Result GbaProcessor::replaceLoopNotes(std::vector<gba::loops::Note> notes,std::uint64_t expected){
    const juce::ScopedLock lock(metadataLock);if(loopPlayer.changeRevision()!=expected)return juce::Result::fail("The source changed during the edit. Try the edit again.");
    gba::loops::EditableSequence source;std::uint64_t revision=0;auto result=editableLoopSnapshot(source,revision);if(result.failed())return result;
    const auto equal=[](const auto& a,const auto& b){return a.tick==b.tick&&a.duration==b.duration&&a.key==b.key&&a.velocity==b.velocity;};
    if(notes.size()==source.notes.size()&&std::equal(notes.begin(),notes.end(),source.notes.begin(),equal))return juce::Result::ok();
    source.notes=std::move(notes);if(!juce::String(source.name).endsWith(" (edited)"))source.name=juce::String(source.name).substring(0,150).toStdString()+" (edited)";
    result=commitLoopMidi(std::move(source),true);if(result.wasOk()){composition.sourceId.clear();activeLoopSceneId.clear();++performanceChanges;}return result;
}
juce::Result GbaProcessor::editLoopNote(std::size_t index,const gba::loops::Note& note,std::uint64_t expected){
    const juce::ScopedLock lock(metadataLock);if(loopPlayer.changeRevision()!=expected)return juce::Result::fail("The source changed during the edit. Select the note again.");
    auto source=loopPlayer.selectedSnapshot();if(index>=source.notes.size())return juce::Result::fail("Select a note first.");
    const auto& old=source.notes[index];if(old.tick==note.tick&&old.duration==note.duration&&old.key==note.key&&old.velocity==note.velocity)return juce::Result::ok();
    source.notes[index]=note;return commitLoopMidi(std::move(source),true);
}
juce::Result GbaProcessor::deleteLoopNote(std::size_t index,std::uint64_t expected){
    const juce::ScopedLock lock(metadataLock);if(loopPlayer.changeRevision()!=expected)return juce::Result::fail("The source changed during the edit. Select the note again.");
    auto source=loopPlayer.selectedSnapshot();if(index>=source.notes.size())return juce::Result::fail("Select a note first.");source.notes.erase(source.notes.begin()+std::ptrdiff_t(index));return commitLoopMidi(std::move(source),true);
}
juce::Result GbaProcessor::undoLoopMidi(bool redo){const juce::ScopedLock lock(metadataLock);gba::loops::EditableSequence source;const auto current=loopPlayer.selectedSnapshot();const auto recipe=loopPlayer.recipe();int root=recipe.root,bars=recipe.bars;if(!(redo?midiHistory.redo(current,recipe.root,recipe.bars,source,root,bars):midiHistory.undo(current,recipe.root,recipe.bars,source,root,bars)))return juce::Result::fail(redo?"No MIDI edit to redo.":"No MIDI edit to undo.");rememberComposerBasis(composition.basis);auto result=commitLoopMidi(std::move(source),false);if(result.wasOk()){loopPlayer.selectCustom(root,bars);restoreComposerBasis();}return result;}
bool GbaProcessor::canUndoLoopMidi() const {const juce::ScopedLock lock(metadataLock);return midiHistory.canUndo();}
bool GbaProcessor::canRedoLoopMidi() const {const juce::ScopedLock lock(metadataLock);return midiHistory.canRedo();}
void GbaProcessor::clearLoopMidiHistory(){const juce::ScopedLock lock(metadataLock);midiHistory.clear();composerBasisHistory.clear();}
ComposerState GbaProcessor::composerState() const {const juce::ScopedLock lock(metadataLock);return composition;}
bool GbaProcessor::canLockComposerChords() const {const juce::ScopedLock lock(metadataLock);const auto r=loopPlayer.recipe();return !composition.basis.chords.empty()&&composition.basis.matches(loopPlayer.selectedSnapshot(),r.root,r.bars);}
void GbaProcessor::rememberComposerBasis(const gba::loops::ComposerBasis& basis){if(!gba::loops::Composer::validBasis(basis))return;std::erase_if(composerBasisHistory,[&](const auto& b){return b.style==basis.style&&b.scaleId==basis.scaleId&&b.root==basis.root&&b.bars==basis.bars&&b.feel==basis.feel&&gba::loops::ComposerBasis::sameNotes(b.chords,basis.chords)&&gba::loops::ComposerBasis::sameNotes(b.melody,basis.melody);});if(composerBasisHistory.size()>=gba::loops::EditHistory::limit+1)composerBasisHistory.erase(composerBasisHistory.begin());composerBasisHistory.push_back(basis);}
void GbaProcessor::restoreComposerBasis(){const auto r=loopPlayer.recipe();const auto source=loopPlayer.selectedSnapshot();if(composition.basis.matches(source,r.root,r.bars))return;for(auto i=composerBasisHistory.rbegin();i!=composerBasisHistory.rend();++i)if(i->matches(source,r.root,r.bars)){composition.basis=*i;return;}composition.basis={};}
juce::Result GbaProcessor::setComposerState(ComposerState next){
    if(next.sourceId.length()>96)return juce::Result::fail("Invalid source reference.");
    if(!gba::loops::Composer::valid(next.options)||next.lastStyle<0||next.lastStyle>=int(gba::loops::Composer::styles.size())||next.lastScale<1||next.lastScale>=int(gba::loops::Composer::scaleNames.size()))return juce::Result::fail("Invalid composer settings.");
    const juce::ScopedLock lock(metadataLock);composition=next;++performanceChanges;return juce::Result::ok();
}
juce::Result GbaProcessor::composeLoop(int root,int bars,bool play){
    // Control thread only; publish immutable completed note data to the player.
    const juce::ScopedLock lock(metadataLock);auto next=composition;next.options.root=root;next.options.bars=bars;
    if(!gba::loops::Composer::valid(next.options))return juce::Result::fail("Choose a valid composer key, genre and 4/8/16-bar length.");
    const auto currentRecipe=loopPlayer.recipe();const auto current=loopPlayer.selectedSnapshot();const auto* basis=composition.basis.matches(current,currentRecipe.root,currentRecipe.bars)?&composition.basis:nullptr;
    if(next.options.lockChords){
        if(!basis||basis->chords.empty())return juce::Result::fail("Generate a Melody + chords loop first, or unlock chords after editing/importing MIDI.");
        if(root!=basis->root||bars!=basis->bars||(next.options.scale!=0&&next.options.scale!=basis->scaleId))return juce::Result::fail("Unlock chords before changing the key, scale or loop length.");
    }
    gba::loops::EditableSequence notes;std::uint64_t hash=0;bool prepared=false;
    for(int attempt=0;attempt<64;++attempt){
        if(!next.options.lockSeed)next.options.seed=std::uint64_t(juce::Random::getSystemRandom().nextInt64())^(next.generations+1)*0x9e3779b97f4a7c15ULL;
        if(!gba::loops::Composer::compose(next.options,notes,next.lastStyle,next.lastScale,basis,&next.basis))return juce::Result::fail("Could not compose valid MIDI.");
        hash=gba::loops::Composer::fingerprint(notes);
        const auto end=recentCompositions.begin()+std::ptrdiff_t(recentCompositionCount);
        const bool duplicate=std::find(recentCompositions.begin(),end,hash)!=end;
        const bool previous=recentCompositionCount>0&&hash==recentCompositions[recentCompositionCount-1];
        // Constrained chord-only requests may have fewer than 64 outcomes.
        if(next.options.lockSeed||next.options.variation==0||!duplicate||(attempt>=32&&!previous)){prepared=true;break;}
    }
    if(!prepared)return juce::Result::fail("Try more complexity or another scale to find a different phrase.");
    notes.sourceTempo=loopPlayer.effectiveTempo();auto result=commitLoopMidi(std::move(notes),true);if(result.failed())return result;
    rememberComposerBasis(composition.basis);rememberComposerBasis(next.basis);next.enabled=true;++next.generations;composition=next;++performanceChanges;activeLoopSceneId.clear();
    if(recentCompositionCount==recentCompositions.size()){std::move(recentCompositions.begin()+1,recentCompositions.end(),recentCompositions.begin());--recentCompositionCount;}
    recentCompositions[recentCompositionCount++]=hash;loopPlayer.selectCustom(root,bars);loopPlayer.play(play);return juce::Result::ok();
}
juce::Result GbaProcessor::varySourceLoop(int clip,int root,int bars,bool play,int style){
    if(clip<0||clip>=int(gba::loops::clips.size())||root<0||root>11||(bars!=4&&bars!=8&&bars!=16)||style< -2||style>=int(gba::loops::styles.size()))return juce::Result::fail("Choose a valid source, key and length.");
    const juce::ScopedLock lock(metadataLock);gba::loops::EditableSequence notes;std::uint64_t hash=0;bool ready=false;
    for(int attempt=0;attempt<64;++attempt){
        const auto seed=std::uint64_t(juce::Random::getSystemRandom().nextInt64());
        if(!gba::loops::SourceVariation::create(gba::loops::clips[std::size_t(clip)],root,bars,seed,notes))return juce::Result::fail("Could not vary this source.");
        hash=gba::loops::Composer::fingerprint(notes);
        if(std::find(recentCompositions.begin(),recentCompositions.begin()+std::ptrdiff_t(recentCompositionCount),hash)==recentCompositions.begin()+std::ptrdiff_t(recentCompositionCount)){ready=true;break;}
    }
    if(!ready)return juce::Result::fail("Try another source for a fresh variation.");
    const auto& reference=gba::loops::clips[std::size_t(clip)];if(reference.userReference&&composition.sourceId!=reference.id.data())loopPlayer.setTempo(reference.sourceTempo);
    notes.sourceTempo=loopPlayer.effectiveTempo();auto result=commitLoopMidi(std::move(notes),true);if(result.failed())return result;
    loopSelection.remember(clip);composition.enabled=false;composition.sourceId=juce::String(gba::loops::clips[std::size_t(clip)].id.data());gba::loops::Composer::setStyle(composition.options,style== -2?gba::loops::clips[std::size_t(clip)].style:style);
    ++performanceChanges;activeLoopSceneId.clear();
    if(recentCompositionCount==recentCompositions.size()){std::move(recentCompositions.begin()+1,recentCompositions.end(),recentCompositions.begin());--recentCompositionCount;}
    recentCompositions[recentCompositionCount++]=hash;loopPlayer.selectCustom(root,bars);loopPlayer.play(play);return juce::Result::ok();
}
juce::Result GbaProcessor::randomSourceVariation(int style,int root,int bars){
    if(style< -1||style>=int(gba::loops::styles.size())||root<0||root>11||(bars!=4&&bars!=8&&bars!=16))return juce::Result::fail("Choose a valid source genre, key and length.");
    const juce::ScopedLock lock(metadataLock);int previous=loopPlayer.recipe().clip;
    for(std::size_t i=0;i<gba::loops::clips.size();++i)if(composition.sourceId==gba::loops::clips[i].id.data())previous=int(i);
    const int clip=loopSelection.choose(style,previous,std::uint64_t(juce::Random::getSystemRandom().nextInt64()));
    return varySourceLoop(clip,root,bars,true,style);
}
juce::Result GbaProcessor::prepareLoopMidi(){return loopExport.prepareMidi(loopPlayer.selectedSnapshot(),loopPlayer.recipe(),loopPlayer.effectiveTempo());}
juce::Result GbaProcessor::renderLoopWave(std::uint64_t signature){
    const auto view=loopExport.view();if(view.signature==signature&&(view.busy||view.ready))return juce::Result::ok();
    LoopExport::Job job;job.source=loopPlayer.selectedSnapshot();if(job.source.notes.empty())return juce::Result::fail("There are no notes to render. MIDI export and Undo are still available.");
    job.recipe=loopPlayer.recipe();job.settings=snapshot();job.tempo=loopPlayer.effectiveTempo();job.rate=getSampleRate()>0?getSampleRate():48000;
    if(customSounds.enabled()){juce::String error;job.customPlayback=customSounds.playbackCopy(job.rate,512,job.settings,error);if(!job.customPlayback)return juce::Result::fail(error);loopExport.request(std::move(job),signature);return juce::Result::ok();}
    auto result=romHacks.offlineSnapshot(job.soundFont,job.playback);if(result.failed())return result;loopExport.request(std::move(job),signature);return juce::Result::ok();
}
LoopScene GbaProcessor::captureLoopScene() const {
    const juce::ScopedLock lock(metadataLock);LoopScene scene;scene.composer=composition;scene.source=loopPlayer.selectedSnapshot();scene.recipe=loopPlayer.recipe();scene.settings=rawSnapshot();scene.performance=performanceBits.load();scene.tempo=loopPlayer.manualTempo();scene.followTempo=loopPlayer.followsTempo();scene.soundFont=romHacks.saveState();scene.customSound=customSounds.saveState(scene.settings);scene.presetId=activePresetId;scene.presetName=activePresetName;scene.presetCategory=activePresetCategory;const auto sf=romHacks.display();scene.instrument=customSounds.enabled()?"Custom Sounds / "+customSounds.displayName():sf.enabled?sf.fileName+" / "+sf.instrument:activePresetCategory+" / "+activePresetName;return scene;
}
juce::Result GbaProcessor::saveLoopScene(juce::String name,juce::String tags,juce::String replaceId){
    if(customSounds.view().loading)return juce::Result::fail("Wait for the custom sound to finish loading before saving a scene.");
    if(romHacks.view().loading)return juce::Result::fail("Wait for the SoundFont to finish loading before saving a scene.");
    auto scene=captureLoopScene();scene.tags=tags.substring(0,256);juce::String id=replaceId;
    auto result=replaceId.isEmpty()?loopScenes.saveAs(std::move(scene),name,id):loopScenes.update(replaceId,std::move(scene));
    if(result.wasOk()){const juce::ScopedLock lock(metadataLock);activeLoopSceneId=id;++performanceChanges;}return result;
}
juce::Result GbaProcessor::loadLoopScene(juce::String id){
    LoopScene scene;auto result=loopScenes.read(id,scene);if(result.failed())return result;
    if(scene.customSound.isObject()){auto valid=customSounds.canRestore(scene.customSound);if(valid.failed())return valid;}
    if(scene.soundFont.isObject()){
        const juce::File bank(scene.soundFont["path"].toString());if(!bank.existsAsFile()||bank.isSymbolicLink()||bank.getSize()>juce::int64(gba::SoundFont::maxBytes))return juce::Result::fail("The scene's cached SoundFont is missing. Load the bank again before using this scene.");
    }
    const juce::ScopedLock lock(metadataLock);loopPlayer.play(false);scene.source.name=scene.name.toStdString();
    if(!loopPlayer.setCustom(std::move(scene.source)))return juce::Result::fail("Could not prepare this scene's MIDI.");
    GbaPreset sound;sound.id=scene.presetId;sound.name=scene.presetName;sound.category=scene.presetCategory;sound.settings=scene.settings;applyPreset(sound);
    performanceBits.store(scene.performance);++performanceChanges;romHacks.restore(scene.soundFont);customSounds.restore(scene.customSound);midiHistory.clear();composition=scene.composer;recentCompositionCount=0;activeLoopSceneId=id;
    loopPlayer.selectCustom(scene.recipe.root,scene.recipe.bars);loopPlayer.setTempo(scene.tempo);loopPlayer.setFollowTempo(scene.followTempo);panicRequested=true;return juce::Result::ok();
}
juce::String GbaProcessor::currentLoopSceneId() const {const juce::ScopedLock lock(metadataLock);return activeLoopSceneId;}
int GbaProcessor::randomLoop(int style,int root,int bars) {
    const juce::ScopedLock lock(metadataLock);
    midiHistory.clear();composition.enabled=false;++performanceChanges;
    const int clip=loopSelection.choose(style,loopPlayer.recipe().clip,std::uint64_t(juce::Random::getSystemRandom().nextInt64()));
    composition.sourceId.clear();if(gba::loops::clips[std::size_t(clip)].userReference)loopPlayer.setTempo(gba::loops::clips[std::size_t(clip)].sourceTempo);loopPlayer.select(clip,root,bars);loopPlayer.play(true);return clip;
}
void GbaProcessor::rememberLoop(int clip) {const juce::ScopedLock lock(metadataLock);if(clip>=0&&clip<int(gba::loops::clips.size())&&gba::loops::clips[std::size_t(clip)].userReference)loopPlayer.setTempo(gba::loops::clips[std::size_t(clip)].sourceTempo);midiHistory.clear();composition.enabled=false;composition.sourceId.clear();++performanceChanges;loopSelection.remember(clip);}
int GbaProcessor::loopChoicesRemaining(int style) const {const juce::ScopedLock lock(metadataLock);return loopSelection.remaining(style);}
void GbaProcessor::getStateInformation(juce::MemoryBlock& destination) {
    const juce::ScopedLock lock(metadataLock);
    auto copy=state.copyState();copy.setProperty("presetId",activePresetId,nullptr);copy.setProperty("presetName",activePresetName,nullptr);copy.setProperty("presetCategory",activePresetCategory,nullptr);copy.setProperty("schemaVersion",1,nullptr);copy.setProperty("editorWidth",editorWidth.load(),nullptr);
    copy.setProperty("editorSkin",juce::String(gba_ui::skins[std::size_t(gba_ui::validSkin(editorSkin.load()))].id.data()),nullptr);
    copy.setProperty("newSkinOnLaunch",newSkinOnLaunch.load(),nullptr);
    copy.setProperty("performanceProfile",int(performanceBits.load()),nullptr);
    copy.setProperty("loopSceneId",activeLoopSceneId,nullptr);
    copy.setProperty("offlineComposer",juce::JSON::toString(composerStateJson(composition)),nullptr);
    copy.removeProperty("sampleData",nullptr);
    if(auto old=copy.getChildWithName("GBA2_LOOP");old.isValid())copy.removeChild(old,nullptr);
    const auto recipe=loopPlayer.recipe();juce::ValueTree loop("GBA2_LOOP");
    loop.setProperty("version",3,nullptr);loop.setProperty("clip",juce::String(gba::loops::clips[std::size_t(recipe.clip)].id.data()),nullptr);
    loop.setProperty("importedActive",recipe.imported,nullptr);if(auto custom=loopPlayer.customSnapshot())loop.addChild(editableMidiState(*custom),-1,nullptr);
    for(std::size_t scope=0;scope<gba::loops::Selection::scopeCount;++scope){
        juce::StringArray ids;for(std::size_t i=0;i<gba::loops::clips.size();++i)if(loopSelection.used[scope][i])ids.add(juce::String(gba::loops::clips[i].id.data()));
        juce::ValueTree history("RANDOM_HISTORY");history.setProperty("style",int(scope)-1,nullptr);history.setProperty("used",ids.joinIntoString(","),nullptr);loop.addChild(history,-1,nullptr);
    }
    loop.setProperty("root",recipe.root,nullptr);loop.setProperty("bars",recipe.bars,nullptr);loop.setProperty("tempo",loopPlayer.manualTempo(),nullptr);loop.setProperty("followTempo",loopPlayer.followsTempo(),nullptr);copy.addChild(loop,-1,nullptr);
    auto custom=customSounds.saveState(rawSnapshot());if(custom.isVoid())copy.removeProperty("customSounds",nullptr);else copy.setProperty("customSounds",juce::JSON::toString(custom),nullptr);
    auto rom=romHacks.saveState();if(rom.isVoid())copy.removeProperty("romHacks",nullptr);else copy.setProperty("romHacks",juce::JSON::toString(rom),nullptr);
    if(removedSamplePlayback)copy.setProperty("samplePlaybackRemoved",true,nullptr);else copy.removeProperty("samplePlaybackRemoved",nullptr);
    if(auto xml=copy.createXml())copyXmlToBinary(*xml,destination);
}
void GbaProcessor::setStateInformation(const void* data,int bytes) {
    // Accept the old 0.12.0 project size limit solely to discard embedded audio.
    // No audio decoder, sample allocation or sample playback path remains.
    if(bytes<=0||bytes>16*1024*1024)return;
    auto xml=getXmlFromBinary(data,bytes);if(!xml)return;
    auto restored=juce::ValueTree::fromXml(*xml);
    if(!restored.hasType("GBA2_STATE")||int(restored.getProperty("schemaVersion",1))!=1)return;
    const int performance=int(restored.getProperty("performanceProfile",0));if(performance<0||!PerformanceProfile::valid(std::uint32_t(performance)))return;
    const bool removed=restored.hasProperty("sampleData")||bool(restored.getProperty("samplePlaybackRemoved",false));
    restored.removeProperty("sampleData",nullptr);
    // Validate parameter domains before replacing host state. Malformed projects keep the current patch.
    for(auto child:restored) {
        auto id=child.getProperty("id").toString();
        for(const auto& spec:gba::specs) if(id==spec.id.data()) {
            float value=float(child.getProperty("value",spec.initial));if(!std::isfinite(value))return;
            child.setProperty("value",juce::jlimit(spec.min,spec.max,value),nullptr);
        }
    }
    juce::var custom;if(restored.hasProperty("customSounds")&&(juce::JSON::parse(restored.getProperty("customSounds").toString(),custom).failed()||!CustomSounds::validReference(custom)))return;
    juce::var rom;if(restored.hasProperty("romHacks")&&juce::JSON::parse(restored.getProperty("romHacks").toString(),rom).failed())return;
    gba::loops::EditableSequence imported;const auto midiSource=restored.getChildWithName("GBA2_LOOP").getChildWithName("MIDI_SOURCE");if(midiSource.isValid()&&!readEditableMidiState(midiSource,imported))return;
    ComposerState restoredComposer;if(restored.hasProperty("offlineComposer")){juce::var json;if(juce::JSON::parse(restored.getProperty("offlineComposer").toString(),json).failed()||!readComposerState(json,restoredComposer))return;}
    const juce::ScopedLock lock(metadataLock);
    composition=restoredComposer;recentCompositionCount=0;
    performanceBits.store(std::uint32_t(performance));++performanceChanges;midiHistory.clear();
    activeLoopSceneId=restored.getProperty("loopSceneId").toString().substring(0,128);
    romHacks.completeStartupRecall(false);romHacks.restore(rom);romHacks.waitUntilIdle(30000);
    loopPlayer.play(false);
    const auto loop=restored.getChildWithName("GBA2_LOOP");int loopClip=0;
    loopSelection={};
    for(const auto& history:loop)if(history.hasType("RANDOM_HISTORY")){
        const int style=int(history.getProperty("style",-2));if(style< -1||style>=int(gba::loops::styles.size()))continue;
        const auto ids=juce::StringArray::fromTokens(history.getProperty("used").toString(),",","");
        for(std::size_t i=0;i<gba::loops::clips.size();++i)if(gba::loops::Selection::belongs(int(i),style)&&ids.contains(juce::String(gba::loops::clips[i].id.data())))loopSelection.used[std::size_t(style+1)][i]=true;
    }
    const auto clipId=loop.getProperty("clip").toString();
    for(std::size_t i=0;i<gba::loops::clips.size();++i)if(clipId==gba::loops::clips[i].id.data())loopClip=int(i);
    loopPlayer.clearCustom();if(midiSource.isValid())loopPlayer.setCustom(std::move(imported));
    if(bool(loop.getProperty("importedActive",false))&&midiSource.isValid())loopPlayer.selectCustom(int(loop.getProperty("root",0)),int(loop.getProperty("bars",4)));
    else loopPlayer.select(loopClip,int(loop.getProperty("root",0)),int(loop.getProperty("bars",4)));
    loopPlayer.setTempo(double(loop.getProperty("tempo",120)));loopPlayer.setFollowTempo(bool(loop.getProperty("followTempo",true)));
    removedSamplePlayback=removed;
    pendingProgram.store(-1);state.replaceState(restored);
    activePresetId=restored.getProperty("presetId").toString();activePresetName=restored.getProperty("presetName","Custom patch").toString();activePresetCategory=restored.getProperty("presetCategory","User").toString();
    if(removed&&!activePresetName.startsWith("SYNTH ONLY: "))activePresetName="SYNTH ONLY: "+activePresetName;
    editorWidth.store(juce::jlimit(960,1920,int(restored.getProperty("editorWidth",1280))));
    const bool automatic=bool(restored.getProperty("newSkinOnLaunch",true));
    newSkinOnLaunch.store(automatic);
    // A newly loaded instance chooses once when its first window opens. State
    // refresh/undo and reopening that same window must never reroll its colour.
    if(!automatic||!editorAppearanceInitialized)
        editorSkin.store(gba_ui::skinIndex(restored.getProperty("editorSkin","purple").toString().toStdString()));
    currentProgram.store(0);
    for(std::size_t i=0;i<gba::factoryPrograms.size();++i)if(activePresetId==gba::factoryPrograms[i].id){
        currentProgram.store(int(i));
        if(gba::factoryPrograms[i].patchIndex<0)activePresetCategory="Saved Project";
        else activePresetCategory=gba::factoryPatches[std::size_t(gba::factoryPrograms[i].patchIndex)].category;
        break;
    }
    panicRequested.store(true);
    if(custom.isObject()){customSounds.restore(custom);customProgramEcho=currentProgram.load();}else customSounds.use(false);
}
juce::AudioProcessorEditor* GbaProcessor::createEditor() {initializeEditorAppearance();romHacks.startLibrary();return new GbaEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {return new GbaProcessor();}
