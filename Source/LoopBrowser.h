#pragma once
#include "PluginProcessor.h"
#include "LoopMidi.h"

class LoopBrowserPanel final : public juce::Component,private juce::ListBoxModel,private juce::Timer,public juce::FileDragAndDropTarget {
    class KeyPiano final : public juce::MidiKeyboardComponent,public juce::SettableTooltipClient {
    public:
        explicit KeyPiano(juce::MidiKeyboardState& s):MidiKeyboardComponent(s,horizontalKeyboard){}
        std::function<void(int)> choose;
    private:
        bool mouseDownOnKey(int note,const juce::MouseEvent&) override {if(choose)choose(note%12);return false;}
    };
    class TransferButton final : public juce::TextButton {
    public:explicit TransferButton(const juce::String& name):TextButton(name){}std::function<void(bool)> drag;
        void mouseDrag(const juce::MouseEvent& e) override {TextButton::mouseDrag(e);if(!started&&e.getDistanceFromDragStart()>5){started=true;if(drag)drag(e.mods.isAltDown());}}
        void mouseDown(const juce::MouseEvent& e) override {started=false;TextButton::mouseDown(e);}private:bool started=false;
    };
    class Roll final : public juce::Component {
    public:
        explicit Roll(gba::loops::Player& p):player(p){setName("Loop melody preview");}
        void paint(juce::Graphics& g) override {
            const auto r=player.recipe();const auto& clip=gba::loops::clips[std::size_t(r.clip)];
            const auto custom=r.imported?player.customSnapshot():std::shared_ptr<const gba::loops::EditableSequence>();
            const std::span<const gba::loops::Note> notes=custom?std::span<const gba::loops::Note>(custom->notes):clip.notes;
            const int sourceRoot=custom?custom->root:clip.root,barTicks=custom?custom->barTicks():4*gba::loops::ticksPerBeat;
            const double end=double(r.bars*barTicks)/gba::loops::ticksPerBeat,period=custom?std::min(end,double(custom->lengthTicks)/gba::loops::ticksPerBeat):32.0;
            const auto b=getLocalBounds().toFloat().reduced(1);g.fillAll(juce::Colour(0xff080c25));
            const auto accent=getLookAndFeel().findColour(juce::Slider::thumbColourId);
            for(int bar=0;bar<=r.bars;++bar){g.setColour(juce::Colours::white.withAlpha(bar%4==0?.22f:.09f));const float x=b.getX()+b.getWidth()*float(bar)/float(r.bars);g.drawVerticalLine(int(x),b.getY(),b.getBottom());}
            int shift=(r.root-sourceRoot+12)%12;if(shift>6)shift-=12;
            const double beats=end;
            int lo=127,hi=0;for(const auto& n:notes){lo=std::min(lo,int(n.key)+shift);hi=std::max(hi,int(n.key)+shift);}const int span=std::max(24,hi-lo+8),bottom=lo-4;
            for(double repeat=0;repeat<end;repeat+=period)for(const auto& n:notes){if(double(n.tick)/gba::loops::ticksPerBeat>=period)continue;
                const float start=float(n.tick)/gba::loops::ticksPerBeat+float(repeat);if(start>=beats)continue;
                const float duration=std::min(float(n.duration)/gba::loops::ticksPerBeat,float(beats)-start);
                const float x=b.getX()+b.getWidth()*start/float(beats);
                const float y=b.getBottom()-b.getHeight()*float(int(n.key)+shift-bottom)/float(span);
                g.setColour(accent.brighter(.7f));g.fillRoundedRectangle(x,y,std::max(2.0f,b.getWidth()*duration/float(beats)),4,1);
            }
            if(player.playing()){g.setColour(juce::Colours::white);const float x=b.getX()+b.getWidth()*player.position()/float(beats);g.drawVerticalLine(int(x),b.getY(),b.getBottom());}
            g.setColour(accent);g.drawRect(b,1);
        }
    private:gba::loops::Player& player;
    };
public:
    explicit LoopBrowserPanel(GbaProcessor& p):processor(p),piano(keyState),roll(p.loopPlayer),takes("Loop takes",this) {
        setName("Loop Generator browser");setWantsKeyboardFocus(true);
        for(auto* c:std::initializer_list<juce::Component*>{&style,&bars,&tempo,&follow,&piano,&roll,&takes,&random,&play,&stop,&save,&title,&keyLabel,&soundLabel,&help,&instrument,&loadMidi,&useImported,&shuffleNotes,&shuffleChords,&playlist,&dragMidi,&copyMidi,&exports,&exportStatus})addAndMakeVisible(c);
        title.setText("LOOP GENERATOR",juce::dontSendNotification);title.setFont(juce::Font(juce::FontOptions(24,juce::Font::bold)));
        style.setName("Loop style");style.addItem("All Styles",1);
        for(std::size_t i=0;i<gba::loops::styles.size();++i)style.addItem(juce::String(gba::loops::styles[i].data()),int(i)+2);
        const auto recipe=processor.loopPlayer.recipe();style.setSelectedId(gba::loops::clips[std::size_t(recipe.clip)].style+2,juce::dontSendNotification);
        bars.setName("Loop bars");for(int n:{4,8,16})bars.addItem(juce::String(n)+" Bars",n);bars.setSelectedId(recipe.bars,juce::dontSendNotification);
        tempo.setName("Loop tempo");tempo.setSliderStyle(juce::Slider::LinearHorizontal);tempo.setTextBoxStyle(juce::Slider::TextBoxRight,false,80,25);tempo.setRange(40,240,1);tempo.setTextValueSuffix(" BPM");tempo.setValue(processor.loopPlayer.manualTempo(),juce::dontSendNotification);
        follow.setName("Follow DAW tempo");follow.setToggleState(processor.loopPlayer.followsTempo(),juce::dontSendNotification);
        follow.setTooltip("Use DAW tempo when it is available; otherwise use the BPM slider. PLAY starts a free-running audition. Export MIDI to align a loop with your DAW arrangement.");
        piano.setName("Loop key keyboard");piano.setAvailableRange(60,71);piano.setLowestVisibleKey(60);piano.setScrollButtonsVisible(false);piano.setOctaveForMiddleC(4);piano.setWantsKeyboardFocus(false);
        piano.setTooltip("Click a piano key to select the melody's tonic, choose another source take and hear it with the current plugin sound.");
        piano.choose=[this](int root){const auto r=processor.loopPlayer.recipe();if(r.imported){processor.loopPlayer.selectCustom(root,r.bars);processor.loopPlayer.play(true);refresh();}else chooseRandom(root);};
        style.onChange=[this]{refreshList();if(!listed.empty())choose(listed[0],processor.loopPlayer.recipe().root,false);};
        bars.onChange=[this]{const auto r=processor.loopPlayer.recipe();if(r.imported)processor.loopPlayer.selectCustom(r.root,bars.getSelectedId());else processor.loopPlayer.select(r.clip,r.root,bars.getSelectedId());refresh();};
        tempo.onValueChange=[this]{processor.loopPlayer.setTempo(tempo.getValue());};follow.onClick=[this]{processor.loopPlayer.setFollowTempo(follow.getToggleState());};
        random.onClick=[this]{chooseRandom(processor.loopPlayer.recipe().root);};
        play.onClick=[this]{processor.loopPlayer.play(!processor.loopPlayer.playing());refresh();};stop.onClick=[this]{processor.loopPlayer.play(false);refresh();};
        save.onClick=[this]{exportMidi();};
        loadMidi.onClick=[this]{chooseMidi();};useImported.onClick=[this]{if(auto s=processor.loopPlayer.customSnapshot()){processor.loopPlayer.selectCustom(s->root,bars.getSelectedId());refresh();}else notice("Drop a MIDI file or click LOAD MIDI first.");};
        shuffleNotes.onClick=[this]{auto result=processor.shuffleLoopMidi(false);notice(result.wasOk()?"Existing pitches shuffled; timing, duration and velocity preserved.":result.getErrorMessage());refresh();};
        shuffleChords.onClick=[this]{auto result=processor.shuffleLoopMidi(true);notice(result.wasOk()?"Existing chord blocks rearranged.":result.getErrorMessage());refresh();};
        playlist.drag=[this](bool alt){dragExport(alt,&playlist);};dragMidi.drag=[this](bool){dragExport(true,&dragMidi);};
        playlist.onClick=[this]{notice("Drag FL PLAYLIST into the Playlist. Hold Alt/Option for MIDI.");};dragMidi.onClick=[this]{notice("Drag MIDI TO INSTRUMENT onto the target Piano Roll.");};
        copyMidi.onClick=[this]{const auto view=processor.loopExport.view();if(!view.ready){notice("WAV/MIDI is still preparing. Try again when Ready.");return;}void* window=getPeer()?getPeer()->getNativeHandle():nullptr;notice(LoopExport::copyMidiFile(view.midi,window)?"MIDI file copied. Paste into a folder, or use MIDI drag for another instrument.":"Clipboard is busy; try again.");};
        exports.onClick=[this]{processor.loopExport.exportFolder().createDirectory();processor.loopExport.exportFolder().revealToUser();};
        instrument.setName("Loop instrument");instrument.setTooltip("Changes the instrument used by loop playback and the main keyboard.");instrument.onChange=[this]{if(updatingInstrument)return;const int id=instrument.getSelectedId();if(id>=100000&&id-100000<int(instrumentIds.size()))processor.presets.load(instrumentIds[id-100000]);else if(id>0)processor.romHacks.select(id-1);const auto r=processor.loopPlayer.recipe();if(r.imported)processor.loopPlayer.selectCustom(r.root,r.bars);else processor.loopPlayer.select(r.clip,r.root,r.bars);};
        exportStatus.setFont(juce::Font(juce::FontOptions(11)));exportStatus.setJustificationType(juce::Justification::centredLeft);
        loadMidi.setTooltip("Imports note timing, pitch, velocity and the first tempo/time signature. Program and controller automation are not imported.");shuffleNotes.setTooltip("Permutes only pitches already present in this source; it never invents pitches.");shuffleChords.setTooltip("Moves existing simultaneous-note groups among the source's onset positions.");

        takes.setRowHeight(34);takes.setName("Loop takes");
        help.setText("Random cycles through existing Sound-created takes.\n16 bars repeats an 8-bar phrase. Audition uses MIDI channel 16.",juce::dontSendNotification);
        help.setFont(juce::Font(juce::FontOptions(12)));help.setJustificationType(juce::Justification::topLeft);
        refreshList();refresh();startTimerHz(12);
    }
    ~LoopBrowserPanel() override {stopTimer();takes.setModel(nullptr);}
    void lookAndFeelChanged() override {
        piano.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId,getLookAndFeel().findColour(juce::Slider::thumbColourId).withAlpha(.65f));
        piano.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId,getLookAndFeel().findColour(juce::Slider::thumbColourId).withAlpha(.3f));
        repaint();
    }
    void paint(juce::Graphics& g) override {g.fillAll(getLookAndFeel().findColour(juce::PopupMenu::backgroundColourId).brighter(.25f));}
    void resized() override {
        const int w=getWidth();title.setBounds(22,10,w-44,32);
        const int styleWidth=(w-65)/3;style.setBounds(22,48,styleWidth,28);bars.setBounds(32+styleWidth,48,104,28);instrument.setBounds(146+styleWidth,48,w-168-styleWidth,28);
        const int cell=(w-59)/4;loadMidi.setBounds(22,86,cell,28);useImported.setBounds(27+cell,86,cell,28);shuffleNotes.setBounds(32+cell*2,86,cell,28);shuffleChords.setBounds(37+cell*3,86,cell,28);
        takes.setBounds(22,125,214,152);roll.setBounds(250,125,w-272,152);
        keyLabel.setBounds(22,284,210,24);soundLabel.setBounds(235,284,w-257,24);
        piano.setBounds(22,315,w-44,77);piano.setKeyWidth(float(w-44)/7);
        tempo.setBounds(22,404,w-230,28);follow.setBounds(w-198,404,176,28);
        random.setBounds(22,447,cell,32);play.setBounds(27+cell,447,cell,32);stop.setBounds(32+cell*2,447,cell,32);save.setBounds(37+cell*3,447,cell,32);
        playlist.setBounds(22,492,cell,34);dragMidi.setBounds(27+cell,492,cell,34);copyMidi.setBounds(32+cell*2,492,cell,34);exports.setBounds(37+cell*3,492,cell,34);
        exportStatus.setBounds(22,536,w-44,30);help.setBounds(22,574,w-44,35);
    }
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::spaceKey){play.triggerClick();return true;}
        if(key==juce::KeyPress::returnKey){random.triggerClick();return true;}
        return false;
    }
    bool isInterestedInFileDrag(const juce::StringArray& files) override {for(const auto& f:files)if(juce::File(f).hasFileExtension("mid;midi"))return true;return false;}
    void filesDropped(const juce::StringArray& files,int,int) override {for(const auto& f:files)if(juce::File(f).hasFileExtension("mid;midi")){loadMidiFile(juce::File(f));return;}}
private:
    GbaProcessor& processor;juce::MidiKeyboardState keyState;KeyPiano piano;Roll roll;
    juce::TooltipWindow tooltip{this,650};
    juce::ComboBox style,bars,instrument;juce::Slider tempo;juce::ToggleButton follow{"DAW TEMPO"};
    juce::ListBox takes;juce::TextButton random{"RANDOM MELODY"},play{"PLAY LOOP"},stop{"STOP"},save{"SAVE MIDI"};
    juce::TextButton loadMidi{"LOAD MIDI"},useImported{"USE IMPORTED"},shuffleNotes{"SHUFFLE NOTES"},shuffleChords{"SHUFFLE CHORDS"},copyMidi{"COPY MIDI FILE"},exports{"EXPORTS FOLDER"};
    TransferButton playlist{"FL PLAYLIST / DRAG"},dragMidi{"MIDI TO INSTRUMENT"};
    juce::Label exportStatus;juce::String userNotice;double noticeUntil=0;std::uint64_t exportHash=0,soundRevision=~std::uint64_t(0),presetRevision=~std::uint64_t(0);juce::StringArray instrumentIds;bool updatingInstrument=false,cachedSfEnabled=false;int cachedSfSelected=0;
    juce::Label title,keyLabel,soundLabel,help;std::vector<int> listed;bool updating=false;int shownRoot=-1,shownClip=-1,shownBars=-1,shownStyle=-99,shownRemaining=-1;bool wasPlaying=false;
    std::unique_ptr<juce::FileChooser> chooser;
    int getNumRows() override{return int(listed.size());}
    void paintListBoxItem(int row,juce::Graphics& g,int width,int height,bool selected) override {
        if(row<0||row>=int(listed.size()))return;const auto& clip=gba::loops::clips[std::size_t(listed[std::size_t(row)])];
        if(selected)g.fillAll(getLookAndFeel().findColour(juce::TextEditor::highlightColourId));g.setColour(getLookAndFeel().findColour(juce::ListBox::textColourId));g.setFont(juce::Font(juce::FontOptions(13)));
        g.drawFittedText(juce::String(clip.name.data()),8,0,width-16,height,juce::Justification::centredLeft,2);
    }
    void selectedRowsChanged(int row) override {if(!updating&&row>=0&&row<int(listed.size()))choose(listed[std::size_t(row)],processor.loopPlayer.recipe().root,false);}
    void listBoxItemDoubleClicked(int row,const juce::MouseEvent&) override {if(row>=0&&row<int(listed.size()))choose(listed[std::size_t(row)],processor.loopPlayer.recipe().root,true);}
    void refreshList(){updating=true;listed.clear();const int family=style.getSelectedId()-2;for(std::size_t i=0;i<gba::loops::clips.size();++i)if(gba::loops::Selection::belongs(int(i),family))listed.push_back(int(i));takes.updateContent();shownClip=-1;updating=false;}
    void choose(int clip,int root,bool start){processor.rememberLoop(clip);processor.loopPlayer.select(clip,root,bars.getSelectedId());if(start)processor.loopPlayer.play(true);refresh();}
    void chooseRandom(int root){
        if(listed.empty())return;processor.randomLoop(style.getSelectedId()-2,root,bars.getSelectedId());refresh();
    }
    void refresh(){
        const auto r=processor.loopPlayer.recipe();const auto& clip=gba::loops::clips[std::size_t(r.clip)];const auto custom=r.imported?processor.loopPlayer.customSnapshot():std::shared_ptr<const gba::loops::EditableSequence>();
        static constexpr const char* names[]{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
        keyLabel.setText(custom&&!custom->keyKnown?juce::String("MIDI SHIFT: ")+juce::String(r.root>6?r.root-12:r.root)+" st":juce::String("KEY: ")+names[r.root]+((custom?custom->minor:clip.minor)?" MINOR":" MAJOR"),juce::dontSendNotification);
        const auto sf=processor.romHacks.display();soundLabel.setText(custom?"MIDI: "+juce::String(custom->name):"SOURCE: "+juce::String(clip.name.data()),juce::dontSendNotification);
        if(shownRoot!=r.root){keyState.allNotesOff(0);keyState.noteOn(1,60+r.root,1);shownRoot=r.root;}
        bars.setSelectedId(r.bars,juce::dontSendNotification);play.setButtonText(processor.loopPlayer.playing()?"STOP LOOP":"PLAY LOOP");
        tempo.setValue(processor.loopPlayer.manualTempo(),juce::dontSendNotification);follow.setToggleState(processor.loopPlayer.followsTempo(),juce::dontSendNotification);
        const int shownId=r.imported?-2:r.clip;
        if(shownClip!=shownId){updating=true;if(r.imported)takes.deselectAllRows();else for(std::size_t i=0;i<listed.size();++i)if(listed[i]==r.clip)takes.selectRow(int(i));updating=false;}
        syncInstruments();prepareTransfer();const auto transfer=processor.loopExport.view();if(juce::Time::getMillisecondCounterHiRes()>=noticeUntil)userNotice.clear();exportStatus.setText(userNotice.isNotEmpty()?userNotice:transfer.status,juce::dontSendNotification);
        const int family=style.getSelectedId()-2,remaining=processor.loopChoicesRemaining(family);
        if(shownStyle!=family||shownRemaining!=remaining){
            help.setText(juce::String(int(listed.size()))+" source takes / "+juce::String(remaining)+" unused. Drop MIDI anywhere here; shuffles use existing notes only.\nDrag WAV to Playlist; Alt/Option drags MIDI. Imported meter is preserved; 4/8/16 bars crops or repeats the source.",juce::dontSendNotification);
            shownStyle=family;shownRemaining=remaining;
        }
        const bool playing=processor.loopPlayer.playing();if(playing||wasPlaying||shownClip!=shownId||shownBars!=r.bars||r.imported)roll.repaint();
        shownClip=shownId;shownBars=r.bars;wasPlaying=playing;
    }
    void timerCallback() override {if(isShowing())refresh();}
    void notice(const juce::String& message){userNotice=message;noticeUntil=juce::Time::getMillisecondCounterHiRes()+4500;exportStatus.setText(message,juce::dontSendNotification);}
    void loadMidiFile(const juce::File& file){auto result=processor.importLoopMidi(file);notice(result.wasOk()?"MIDI loaded. PLAY auditions the selected bars with the chosen instrument.":result.getErrorMessage());refresh();}
    void chooseMidi(){chooser=std::make_unique<juce::FileChooser>("Import MIDI notes",juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),"*.mid;*.midi");juce::Component::SafePointer<LoopBrowserPanel> safe(this);chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[safe](const juce::FileChooser& c){if(safe&&c.getResult()!=juce::File())safe->loadMidiFile(c.getResult());});}
    void syncInstruments(){
        const auto revision=processor.romHacks.revision(),presets=processor.presets.revision();if(revision!=soundRevision||presets!=presetRevision){
            updatingInstrument=true;instrument.clear(juce::dontSendNotification);instrumentIds.clear();const auto sf=processor.romHacks.view();if(!sf.instruments.isEmpty()){instrument.addSectionHeading("Loaded SoundFont");for(int i=0;i<sf.instruments.size();++i)instrument.addItem("SF2: "+sf.instruments[i],i+1);}
            instrument.addSectionHeading("Synth presets");for(const auto& p:processor.presets.all()){instrumentIds.add(p.id);instrument.addItem(p.category+" / "+p.name,100000+instrumentIds.size()-1);}soundRevision=revision;presetRevision=presets;cachedSfEnabled=sf.enabled;cachedSfSelected=sf.selected;updatingInstrument=false;
        }
        updatingInstrument=true;if(cachedSfEnabled)instrument.setSelectedId(cachedSfSelected+1,juce::dontSendNotification);else{const int index=instrumentIds.indexOf(processor.presetId());instrument.setSelectedId(index>=0?100000+index:0,juce::dontSendNotification);}updatingInstrument=false;
    }
    void prepareTransfer(){
        const auto settings=processor.snapshot();std::uint64_t hash=processor.loopPlayer.changeRevision()*1099511628211ULL+processor.romHacks.revision();
        for(float value:settings.values){std::uint32_t bits=0;std::memcpy(&bits,&value,sizeof(bits));hash=(hash^bits)*1099511628211ULL;}
        const double bpm=processor.loopPlayer.followsTempo()?processor.loopPlayer.effectiveTempo():processor.loopPlayer.manualTempo();hash^=std::uint64_t(std::llround(bpm*1000));if(hash==exportHash)return;exportHash=hash;
        LoopExport::Job job;job.source=processor.loopPlayer.selectedSnapshot();job.recipe=processor.loopPlayer.recipe();job.settings=settings;job.soundFont=processor.romHacks.saveState();job.tempo=bpm;job.rate=processor.getSampleRate()>0?processor.getSampleRate():48000;processor.loopExport.request(std::move(job),hash);
    }
    void dragExport(bool midi,juce::Component* source){const auto transfer=processor.loopExport.view();if(!transfer.ready){notice("Preparing the export. Drag again when Ready.");return;}juce::StringArray files{(midi?transfer.midi:transfer.wav).getFullPathName()};if(!juce::DragAndDropContainer::performExternalDragDropOfFiles(files,false,source))notice("This host could not start file dragging. Use SAVE MIDI or EXPORTS FOLDER.");}
    void exportMidi(){
        const auto r=processor.loopPlayer.recipe();
        auto content=std::make_shared<juce::MemoryBlock>();
        if(!writeEditedLoopMidi(processor.loopPlayer.selectedSnapshot(),r,processor.loopPlayer.followsTempo()?processor.loopPlayer.effectiveTempo():processor.loopPlayer.manualTempo(),*content)){help.setText("Could not prepare MIDI export.",juce::dontSendNotification);return;}
        chooser=std::make_unique<juce::FileChooser>("Save current melody as MIDI",juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("GBA2 Loop.mid"),"*.mid");
        juce::Component::SafePointer<LoopBrowserPanel> safe(this);
        chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting,[safe,content](const juce::FileChooser& dialog){if(safe!=nullptr&&dialog.getResult()!=juce::File()){auto target=dialog.getResult().withFileExtension(".mid");juce::TemporaryFile temp(target);const bool ok=temp.getFile().replaceWithData(content->getData(),content->getSize())&&temp.overwriteTargetFileWithTemporary();safe->help.setText(ok?"MIDI saved. Drop it onto a MIDI track that plays G Boy Advance 2.":"MIDI export failed; the previous file was retained.",juce::dontSendNotification);}});
    }
};

class LoopBrowserWindow final : public juce::DocumentWindow {
public:
    LoopBrowserWindow(GbaProcessor& p,juce::LookAndFeel& look):DocumentWindow("Loop Generator",juce::Colour(0xff11143d),DocumentWindow::closeButton),processor(p){
        setName("Loop Generator window");setLookAndFeel(&look);setUsingNativeTitleBar(true);setResizable(true,false);setResizeLimits(740,635,1200,900);
        auto* content=new LoopBrowserPanel(p);content->setSize(820,615);setContentOwned(content,true);content->sendLookAndFeelChange();centreWithSize(getWidth(),getHeight());setVisible(true);
#if JUCE_WINDOWS && GBA_WINDOWS_SOFTWARE_EDITOR
        if(auto* peer=getPeer()){const int software=peer->getAvailableRenderingEngines().indexOf("Software Renderer");if(software>=0)peer->setCurrentRenderingEngine(software);}
#endif
    }
    ~LoopBrowserWindow() override {processor.loopPlayer.play(false);clearContentComponent();setLookAndFeel(nullptr);}
    void closeButtonPressed() override {processor.loopPlayer.play(false);setVisible(false);}
private:GbaProcessor& processor;
};
