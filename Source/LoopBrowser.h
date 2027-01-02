#pragma once
#include "PluginProcessor.h"
#include "LoopMidi.h"
#include "MidiNoteEditor.h"
#include "LoopScenesPanel.h"
#include "ComposerControls.h"
#include "ConsoleKeyboard.h"
#include "ConsoleLook.h"
#include "UiSkins.h"

class LoopBrowserPanel final : public juce::Component,private juce::ListBoxModel,private juce::Timer,public juce::FileDragAndDropTarget {
    class KeyPiano final : public ConsoleKeyboard,public juce::SettableTooltipClient {
    public:
        explicit KeyPiano(juce::MidiKeyboardState& state):ConsoleKeyboard(state){}
        std::function<void(int)> choose;
        void setPlayMode(bool value){if(playMode==value)return;focusLost(juce::Component::focusChangedDirectly);playMode=value;repaint();}
        void setRoot(int value){if(root!=value){root=value;repaint();}}
    private:
        bool playMode=false;int root=0;
        bool mouseDownOnKey(int note,const juce::MouseEvent&) override {if(playMode)return true;if(choose)choose(note%12);return false;}
        void paintOverChildren(juce::Graphics& g) override {if(playMode)return;g.setColour(getLookAndFeel().findColour(juce::Slider::thumbColourId));for(int note=24;note<=108;++note)if(note%12==root){const auto r=getRectangleForKey(note);if(r.intersects(getLocalBounds().toFloat()))g.fillEllipse(r.getCentreX()-3,r.getBottom()-13,6,6);}}
    };
    class TransferButton final : public juce::TextButton {
    public:explicit TransferButton(const juce::String& name):TextButton(name){}std::function<void(bool)> drag;
        void mouseDrag(const juce::MouseEvent& e) override {TextButton::mouseDrag(e);if(!started&&e.getDistanceFromDragStart()>5){started=true;if(drag)drag(e.mods.isAltDown());}}
        void mouseDown(const juce::MouseEvent& e) override {started=false;TextButton::mouseDown(e);}private:bool started=false;
    };

public:
    explicit LoopBrowserPanel(GbaProcessor& p):processor(p),piano(p.keyboard),roll(p),composerControls(p),takes("Loop takes",this) {
        setName("Loop Generator browser");setWantsKeyboardFocus(true);
        addAndMakeVisible(body);body.setName("Loop Generator fitted layout");
        body.addAndMakeVisible(keepOnTop);body.addAndMakeVisible(freshSources);
        keepOnTop.setName("Keep loop window on top");keepOnTop.setTooltip("Keep the floating browser above the DAW while switching instruments or transferring MIDI. It stays open when the main plugin editor closes; close this browser with its own X button.");
        keepOnTop.onClick=[this]{auto state=processor.composerState();state.keepOnTop=keepOnTop.getToggleState();processor.setComposerState(state);getTopLevelComponent()->setAlwaysOnTop(state.keepOnTop);};
        freshSources.setName("Fresh source variations");freshSources.setTooltip("New MIDI variations from the selected source performance. Turn off to audition the original, unchanged library takes.");
        freshSources.onClick=[this]{auto state=processor.composerState();state.freshSources=freshSources.getToggleState();processor.setComposerState(state);refresh();};
        for(auto* c:std::initializer_list<juce::Component*>{&style,&bars,&tempo,&follow,&piano,&roll,&takes,&random,&play,&stop,&save,&title,&keyLabel,&soundLabel,&help,&instrument,&loadMidi,&useImported,&shuffleNotes,&shuffleChords,&playlist,&dragMidi,&copyMidi,&exports,&exportStatus,&undo,&redo,&erase,&snap,&editHelp,&prepareWave,&cancelWave,&scenesButton,&noteStart,&noteLength,&notePitch,&noteVelocity,&startLabel,&lengthLabel,&pitchLabel,&velocityLabel,&mode,&generate,&composerControls})body.addAndMakeVisible(c);
        title.setText("LOOP GENERATOR",juce::dontSendNotification);title.setFont(juce::Font(juce::FontOptions(20,juce::Font::bold)));
        mode.setName("Loop composition mode");mode.addItem("Source library",1);mode.addItem("Offline composer",2);mode.setSelectedId(processor.composerState().enabled?2:1,juce::dontSendNotification);
        mode.onChange=[this]{if(updatingMode)return;auto s=processor.composerState();s.enabled=mode.getSelectedId()==2;gba::loops::Composer::setStyle(s.options,style.getSelectedId()-2);if(!s.enabled)s.options.lockChords=false;processor.setComposerState(s);if(!s.enabled)refreshList();refresh();};
        generate.setName("Generate new MIDI composition");generate.onClick=[this]{generateNew(processor.loopPlayer.recipe().root);};composerControls.message=[this](juce::String text){notice(text);};
        style.setName("Loop style");style.addItem("All Styles",1);
        style.setTooltip("All 21 genres are available in both Source library and Offline composer.");
        for(std::size_t i=0;i<gba::loops::styles.size();++i)style.addItem(juce::String(gba::loops::styles[i].data()),int(i)+2);
        const auto recipe=processor.loopPlayer.recipe();style.setSelectedId(processor.composerState().enabled||recipe.imported?processor.composerState().options.style+2:gba::loops::clips[std::size_t(recipe.clip)].style+2,juce::dontSendNotification);
        bars.setName("Loop bars");for(int n:{4,8,16})bars.addItem(juce::String(n)+" Bars",n);bars.setSelectedId(recipe.bars,juce::dontSendNotification);
        tempo.setName("Loop tempo");tempo.setSliderStyle(juce::Slider::LinearHorizontal);tempo.setTextBoxStyle(juce::Slider::TextBoxRight,false,80,25);tempo.setRange(40,240,1);tempo.setTextValueSuffix(" BPM");tempo.setValue(processor.loopPlayer.manualTempo(),juce::dontSendNotification);
        follow.setName("Follow DAW tempo");follow.setToggleState(processor.loopPlayer.followsTempo(),juce::dontSendNotification);
        follow.setTooltip("Use DAW tempo when it is available; otherwise use the BPM slider. PLAY starts a free-running audition. Export MIDI to align a loop with your DAW arrangement.");
        piano.setName("Loop key keyboard");piano.setAvailableRange(24,108);piano.setLowestVisibleKey(48);piano.setScrollButtonsVisible(true);piano.setOctaveForMiddleC(4);piano.setWantsKeyboardFocus(false);
        for(auto* c:std::initializer_list<juce::Component*>{&editTool,&drawLength,&timeOut,&timeIn,&pitchOut,&pitchIn,&fitRoll,&rollZoomLabel,&keyboardMode,&rootChoice,&keyboardLabel})body.addAndMakeVisible(c);
        editTool.setName("Piano roll tool");editTool.addItem("Select",1);editTool.addItem("Draw",2);editTool.addItem("Erase",3);editTool.setSelectedId(2,juce::dontSendNotification);editTool.onChange=[this]{roll.setTool(MidiNoteEditor::Tool(editTool.getSelectedId()-1));};
        drawLength.setName("New note length");for(auto item:std::initializer_list<std::pair<const char*,int>>{{"1/16 note",240},{"1/8 note",480},{"1/4 note",960},{"1/2 note",1920},{"1 bar",3840}})drawLength.addItem(item.first,item.second);drawLength.setSelectedId(960,juce::dontSendNotification);drawLength.onChange=[this]{roll.drawLengthTicks=drawLength.getSelectedId();};
        timeOut.setName("Piano roll time zoom out");timeIn.setName("Piano roll time zoom in");pitchOut.setName("Piano roll pitch zoom out");pitchIn.setName("Piano roll pitch zoom in");fitRoll.setName("Piano roll fit");
        timeOut.setTooltip("Zoom out horizontally to show more time.");timeIn.setTooltip("Zoom in horizontally for detailed note timing.");pitchOut.setTooltip("Show more pitches with smaller semitone rows.");pitchIn.setTooltip("Enlarge semitone rows for precise pitch editing.");fitRoll.setTooltip("Show the entire loop and fit its note range.");
        timeOut.onClick=[this]{roll.zoomTime(false);};timeIn.onClick=[this]{roll.zoomTime(true);};pitchOut.onClick=[this]{roll.zoomPitch(false);};pitchIn.onClick=[this]{roll.zoomPitch(true);};fitRoll.onClick=[this]{roll.fitToNotes();};roll.viewChanged=[this]{updateRollView();};roll.midiDropped=[this](const juce::File& f){loadMidiFile(f);};
        editTool.setTooltip("Draw: click empty space and drag for length. Select: move/resize or double-click to add. Erase: click/drag notes. Right-click also erases. One gesture is one Undo.");rollZoomLabel.setFont(juce::Font(juce::FontOptions(10)));rollZoomLabel.setName("Piano roll zoom status");
        keyboardMode.setName("Loop keyboard mode");keyboardMode.addItem("Choose loop key",1);keyboardMode.addItem("Play instrument",2);keyboardMode.setSelectedId(processor.composerState().keyboardPlay?2:1,juce::dontSendNotification);keyboardMode.onChange=[this]{auto state=processor.composerState();state.keyboardPlay=keyboardMode.getSelectedId()==2;processor.setComposerState(state);piano.setPlayMode(state.keyboardPlay);};
        rootChoice.setName("Loop root key");const char* roots[]{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};for(int i=0;i<12;++i)rootChoice.addItem(roots[i],i+1);rootChoice.onChange=[this]{if(piano.choose)piano.choose(rootChoice.getSelectedId()-1);};keyboardLabel.setText("KEYBOARD",juce::dontSendNotification);keyboardLabel.setFont(juce::Font(juce::FontOptions(11,juce::Font::bold)));
        piano.setTooltip("Choose loop key generates/transposes in the clicked tonic. Play instrument auditions the selected sound. The root menu always selects the loop key.");
        piano.choose=[this](int root){if(processor.composerState().enabled){generateNew(root);return;}const auto r=processor.loopPlayer.recipe();const auto custom=processor.loopPlayer.customSnapshot();if(r.imported&&!(processor.composerState().freshSources&&custom&&custom->origin==1&&currentSource()>=0)){processor.loopPlayer.selectCustom(root,r.bars);processor.loopPlayer.play(true);roll.fitToNotes();refresh();}else chooseRandom(root);};
        style.onChange=[this]{if(updatingMode)return;auto s=processor.composerState();if(s.enabled){gba::loops::Composer::setStyle(s.options,style.getSelectedId()-2);processor.setComposerState(s);refresh();}else {refreshList();if(!listed.empty())choose(listed[0],processor.loopPlayer.recipe().root,false);}};
        bars.onChange=[this]{if(processor.composerState().enabled){generateNew(processor.loopPlayer.recipe().root);return;}const auto r=processor.loopPlayer.recipe();const auto custom=processor.loopPlayer.customSnapshot();if(r.imported&&processor.composerState().freshSources&&custom&&custom->origin==1&&currentSource()>=0){auto result=processor.varySourceLoop(currentSource(),r.root,bars.getSelectedId(),processor.loopPlayer.playing(),style.getSelectedId()-2);if(result.failed())notice(result.getErrorMessage());}else if(r.imported)processor.loopPlayer.selectCustom(r.root,bars.getSelectedId());else processor.loopPlayer.select(r.clip,r.root,bars.getSelectedId());refresh();};
        tempo.onValueChange=[this]{processor.loopPlayer.setTempo(tempo.getValue());};follow.onClick=[this]{processor.loopPlayer.setFollowTempo(follow.getToggleState());};
        random.onClick=[this]{chooseRandom(processor.loopPlayer.recipe().root);};
        play.onClick=[this]{processor.loopPlayer.play(!processor.loopPlayer.playing());refresh();};stop.onClick=[this]{processor.loopPlayer.play(false);refresh();};
        save.onClick=[this]{exportMidi();};
        loadMidi.onClick=[this]{chooseMidi();};useImported.onClick=[this]{if(auto s=processor.loopPlayer.customSnapshot()){processor.loopPlayer.selectCustom(s->root,bars.getSelectedId());refresh();}else notice("Drop a MIDI file or click LOAD MIDI first.");};
        shuffleNotes.onClick=[this]{auto result=processor.shuffleLoopMidi(false);notice(result.wasOk()?"Melody shuffled within each bar/register. Chords, held bass, timing and dynamics retained.":result.getErrorMessage());refresh();};
        shuffleChords.onClick=[this]{auto result=processor.shuffleLoopMidi(true);notice(result.wasOk()?"Existing chord blocks rearranged.":result.getErrorMessage());refresh();};
        playlist.drag=[this](bool alt){dragExport(alt,&playlist);};dragMidi.drag=[this](bool){dragExport(true,&dragMidi);};
        playlist.onClick=[this]{if(!processor.loopExport.view().ready)requestWave();else notice("Drag FL PLAYLIST into the Playlist. Hold Alt/Option for immediate MIDI.");};dragMidi.onClick=[this]{notice("Drag MIDI TO INSTRUMENT onto the target Piano Roll.");};
        copyMidi.setName("Copy MIDI to clipboard");
        copyMidi.setTooltip("Copies MIDI notes and a .mid file. In FL Studio open the destination instrument's Piano Roll, then use File > Paste from MIDI clipboard (Ctrl+Shift+V). Channel Rack Ctrl+V uses FL's internal clipboard. This browser stays open.");
        dragMidi.setTooltip("Drag the .mid file into the destination Piano Roll. In FL Studio this keeps the destination instrument. The Loop Generator stays open while you select another channel.");
        copyMidi.onClick=[this]{prepareTransfer(true);const auto view=processor.loopExport.view();if(!view.midiReady){notice("MIDI export is unavailable. Check the source and export folder.");return;}void* window=getPeer()?getPeer()->getNativeHandle():nullptr;notice(LoopExport::copyMidiFile(view.midi,window)?"MIDI copied. FL: destination Piano Roll > File > Paste from MIDI clipboard (Ctrl+Shift+V).":"MIDI clipboard copy failed. Close any clipboard popup and try again, or drag MIDI.");};
        exports.onClick=[this]{processor.loopExport.exportFolder().createDirectory();processor.loopExport.exportFolder().revealToUser();};
        instrument.setName("Loop instrument");instrument.setTooltip("Changes the instrument used by loop playback and the main keyboard.");instrument.onChange=[this]{if(updatingInstrument)return;const int id=instrument.getSelectedId();if(id>=200000&&id-200000<int(customInstrumentIds.size()))processor.customSounds.load(customInstrumentIds[id-200000]);else if(id>=100000&&id-100000<int(instrumentIds.size()))processor.presets.load(instrumentIds[id-100000]);else if(id>0)processor.romHacks.select(id-1);const auto r=processor.loopPlayer.recipe();if(r.imported)processor.loopPlayer.selectCustom(r.root,r.bars);else processor.loopPlayer.select(r.clip,r.root,r.bars);};
        exportStatus.setFont(juce::Font(juce::FontOptions(11)));exportStatus.setJustificationType(juce::Justification::centredLeft);
        loadMidi.setTooltip("Imports note timing, pitch, velocity and the first tempo/time signature. Program and controller automation are not imported.");shuffleNotes.setTooltip("Rearranges existing single melody notes within each bar and octave. Preserves simultaneous chords, held bass, opening/final notes, timing and dynamics. Chord-only clips use SHUFFLE CHORDS.");shuffleChords.setTooltip("Moves existing simultaneous-note groups among the source's onset positions.");

        undo.setName("Undo MIDI edit");redo.setName("Redo MIDI edit");erase.setName("Delete selected MIDI note");snap.setName("MIDI grid snap");snap.addItem("Snap off",1);snap.addItem("1/8 note",480);snap.addItem("1/16 note",240);snap.addItem("1/32 note",120);snap.setSelectedId(240,juce::dontSendNotification);snap.onChange=[this]{roll.snapTicks=snap.getSelectedId()==1?0:snap.getSelectedId();};
        undo.onClick=[this]{auto r=processor.undoLoopMidi();if(r.failed())notice(r.getErrorMessage());roll.synchronize();refresh();};redo.onClick=[this]{auto r=processor.undoLoopMidi(true);if(r.failed())notice(r.getErrorMessage());roll.synchronize();refresh();};erase.onClick=[this]{roll.deleteSelected();};
        roll.changed=[this]{refresh();};roll.message=[this](juce::String text){notice(text);};roll.selectionChanged=[this](std::optional<gba::loops::Note> note){syncNoteControls(note);};
        editHelp.setText("Draw empty space. Right-click: erase. Ctrl+wheel: zoom. Shift+wheel: time scroll.",juce::dontSendNotification);editHelp.setFont(juce::Font(juce::FontOptions(11)));
        juce::Slider* fields[]{&noteStart,&noteLength,&notePitch,&noteVelocity};const char* fieldNames[]{"Note start","Note length","Note pitch","Note velocity"};juce::Label* labels[]{&startLabel,&lengthLabel,&pitchLabel,&velocityLabel};const char* labelNames[]{"START (TICKS)","LENGTH (TICKS)","MIDI NOTE","VELOCITY"};
        for(int i=0;i<4;++i){auto* field=fields[i];field->setName(fieldNames[i]);field->setSliderStyle(juce::Slider::IncDecButtons);field->setTextBoxStyle(juce::Slider::TextBoxLeft,false,100,24);field->setRange(i==1||i==3?1:0,i==2||i==3?127:gba::loops::EditableSequence::maxTicks,1);field->onValueChange=[this,i]{editNoteField(i);};labels[i]->setText(labelNames[i],juce::dontSendNotification);labels[i]->setFont(juce::Font(juce::FontOptions(11)));}
        syncNoteControls({});prepareWave.onClick=[this]{requestWave();};cancelWave.onClick=[this]{processor.loopExport.cancelWave();refresh();};scenesButton.onClick=[this]{showScenes();};
        prepareWave.setTooltip("Render audio only when requested. MIDI drag/copy never waits for this render.");
        takes.setRowHeight(34);takes.setName("Loop takes");
        help.setText("Random cycles through existing Sound-created takes.\n16 bars repeats an 8-bar phrase. Audition uses MIDI channel 16.",juce::dontSendNotification);
        help.setFont(juce::Font(juce::FontOptions(11)));help.setJustificationType(juce::Justification::topLeft);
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
        if(getWidth()<=0||getHeight()<=0)return;
        // Reflow at normal sizes. Below the compact reference size, fit the
        // complete control surface uniformly instead of introducing UI scroll.
        const float scale=std::min({1.0f,float(getWidth())/1040.0f,float(getHeight())/640.0f});
        const int w=std::max(1040,int(std::floor(float(getWidth())/scale))),h=std::max(640,int(std::floor(float(getHeight())/scale)));
        body.setBounds(0,0,w,h);body.setTransform(juce::AffineTransform::scale(scale));
        constexpr int right=244;const int rw=w-right-12,cell=(rw-18)/4;
        const int pianoHeight=std::clamp(80+(h-640)/5,80,128),extra=pianoHeight-80,end=h-208-extra;
        title.setBounds(12,8,198,26);mode.setBounds(218,10,180,24);keepOnTop.setBounds(404,10,144,24);freshSources.setBounds(554,10,174,24);scenesButton.setBounds(w-192,10,180,24);
        style.setBounds(12,40,230,26);bars.setBounds(248,40,82,26);instrument.setBounds(336,40,w-348,26);
        takes.setBounds(12,76,220,end-76);composerControls.setBounds(takes.getBounds());
        juce::Button* imports[]{&loadMidi,&useImported,&shuffleNotes,&shuffleChords};for(int i=0;i<4;++i)imports[i]->setBounds(right+i*(cell+6),76,cell,24);
        editTool.setBounds(right,106,84,24);drawLength.setBounds(right+90,106,88,24);undo.setBounds(right+184,106,80,24);redo.setBounds(right+270,106,80,24);erase.setBounds(right+356,106,88,24);snap.setBounds(right+450,106,100,24);
        juce::Button* zoomButtons[]{&timeOut,&timeIn,&pitchOut,&pitchIn};for(int i=0;i<4;++i)zoomButtons[i]->setBounds(right+i*70,136,64,24);fitRoll.setBounds(right+280,136,48,24);rollZoomLabel.setBounds(right+334,136,124,24);keyLabel.setBounds(right+464,136,rw-464,24);
        roll.setBounds(right,168,rw,end-238);soundLabel.setBounds(right,end-66,rw,18);
        juce::Slider* fields[]{&noteStart,&noteLength,&notePitch,&noteVelocity};juce::Label* labels[]{&startLabel,&lengthLabel,&pitchLabel,&velocityLabel};for(int i=0;i<4;++i){labels[i]->setBounds(right+i*(cell+6),end-44,cell,12);fields[i]->setBounds(right+i*(cell+6),end-30,cell,24);}
        keyboardLabel.setBounds(12,end+6,78,24);keyboardMode.setBounds(96,end+6,170,24);rootChoice.setBounds(272,end+6,66,24);tempo.setBounds(344,end+6,w-516,24);follow.setBounds(w-166,end+6,154,24);
        piano.setBounds(12,end+36,w-24,pianoHeight);piano.setKeyWidth(std::clamp(float(w-24)/42.f,18.f,30.f));
        juce::Button* primary[]{&random,&play,&stop,&save,&prepareWave,&cancelWave};constexpr int widths[]{144,104,64,100,138,100};int x=12;for(int i=0;i<6;++i){primary[i]->setBounds(x,end+122+extra,widths[i],26);x+=widths[i]+6;}generate.setBounds(random.getBounds());help.setBounds(x,end+122+extra,w-x-12,26);
        juce::Button* transfers[]{&playlist,&dragMidi,&copyMidi,&exports};constexpr int transferWidths[]{170,184,118,140};x=12;for(int i=0;i<4;++i){transfers[i]->setBounds(x,end+154+extra,transferWidths[i],26);x+=transferWidths[i]+6;}editHelp.setBounds(x,end+154+extra,w-x-12,26);
        exportStatus.setBounds(12,h-22,w-24,16);
        if(scenesOverlay)scenesOverlay->setBounds(getLocalBounds().reduced(10));
    }
    bool keyPressed(const juce::KeyPress& key) override {
        if(key.getModifiers().isCommandDown()&&(key.getKeyCode()=='Z'||key.getKeyCode()=='z'||key.getKeyCode()=='Y'||key.getKeyCode()=='y')){auto r=processor.undoLoopMidi((key.getKeyCode()=='Y'||key.getKeyCode()=='y')||key.getModifiers().isShiftDown());if(r.failed())notice(r.getErrorMessage());roll.synchronize();refresh();return true;}
        if(key==juce::KeyPress::spaceKey){play.triggerClick();return true;}
        if(key==juce::KeyPress::returnKey){if(processor.composerState().enabled)generate.triggerClick();else random.triggerClick();return true;}
        return false;
    }
    bool isInterestedInFileDrag(const juce::StringArray& files) override {return files.size()==1&&juce::File::isAbsolutePath(files[0])&&juce::File(files[0]).hasFileExtension("mid;midi");}
    void fileDragEnter(const juce::StringArray& files,int,int) override {midiDragging=isInterestedInFileDrag(files);repaint();}
    void fileDragExit(const juce::StringArray&) override {midiDragging=false;repaint();}
    void filesDropped(const juce::StringArray& files,int,int) override {midiDragging=false;repaint();if(isInterestedInFileDrag(files))loadMidiFile(juce::File(files[0]));}
    void paintOverChildren(juce::Graphics& g) override {if(!midiDragging)return;const auto box=getLocalBounds().toFloat().reduced(10);g.setColour(juce::Colours::black.withAlpha(.7f));g.fillRoundedRectangle(box,12);g.setColour(juce::Colours::white);g.drawRoundedRectangle(box,12,2);g.setFont(juce::Font(juce::FontOptions(24,juce::Font::bold)));g.drawFittedText("DROP MIDI - WINDOW STAYS OPEN",getLocalBounds().reduced(30),juce::Justification::centred,2);}
    void loadMidiFile(const juce::File& file){auto result=processor.importLoopMidi(file);if(result.wasOk()&&scenesOverlay)scenesOverlay->setVisible(false);notice(result.wasOk()?"MIDI loaded. Draw/erase directly in the piano roll; PLAY auditions the selected bars.":result.getErrorMessage());if(result.wasOk())roll.fitToNotes();refresh();}
private:
    GbaProcessor& processor;juce::Component body;KeyPiano piano;MidiNoteEditor roll;ComposerControls composerControls;
    juce::TooltipWindow tooltip{this,650};
    juce::ToggleButton keepOnTop{"KEEP ON TOP"},freshSources{"FRESH VARIATIONS"};bool midiDragging=false;
    juce::ComboBox editTool,drawLength,keyboardMode,rootChoice;juce::TextButton timeOut{"TIME -"},timeIn{"TIME +"},pitchOut{"PITCH -"},pitchIn{"PITCH +"},fitRoll{"FIT"};juce::Label rollZoomLabel,keyboardLabel;
    juce::ComboBox style,bars,instrument,mode;juce::TextButton generate{"GENERATE NEW"};bool updatingMode=false;juce::Slider tempo;juce::ToggleButton follow{"DAW TEMPO"};
    juce::ListBox takes;juce::TextButton random{"RANDOM MELODY"},play{"PLAY LOOP"},stop{"STOP"},save{"SAVE MIDI"};
    juce::TextButton loadMidi{"LOAD MIDI"},useImported{"USE IMPORTED"},shuffleNotes{"SHUFFLE NOTES"},shuffleChords{"SHUFFLE CHORDS"},copyMidi{"COPY MIDI"},exports{"EXPORTS FOLDER"};
    TransferButton playlist{"FL PLAYLIST / DRAG"},dragMidi{"MIDI TO INSTRUMENT"};
    juce::TextButton undo{"UNDO MIDI"},redo{"REDO MIDI"},erase{"DELETE NOTE"},prepareWave{"PREPARE WAV"},cancelWave{"CANCEL WAV"},scenesButton{"SCENES / FAVORITES"};juce::ComboBox snap;juce::Label editHelp,startLabel,lengthLabel,pitchLabel,velocityLabel;juce::Slider noteStart,noteLength,notePitch,noteVelocity;bool updatingNote=false;std::unique_ptr<LoopScenesPanel> scenesOverlay;
    std::uint64_t midiHash=~std::uint64_t(0);
    juce::Label exportStatus;juce::String userNotice;double noticeUntil=0;std::uint64_t exportHash=0,soundRevision=~std::uint64_t(0),presetRevision=~std::uint64_t(0);juce::StringArray instrumentIds,customInstrumentIds;std::uint64_t customSoundRevision=~std::uint64_t(0);bool updatingInstrument=false,cachedSfEnabled=false;int cachedSfSelected=0;
    juce::Label title,keyLabel,soundLabel,help;std::vector<int> listed;bool updating=false;int shownRoot=-1,shownClip=-1,shownBars=-1,shownStyle=-99,shownRemaining=-1;bool wasPlaying=false,shownFresh=false;
    std::unique_ptr<juce::FileChooser> chooser;
    int getNumRows() override{return int(listed.size());}
    void paintListBoxItem(int row,juce::Graphics& g,int width,int height,bool selected) override {
        if(row<0||row>=int(listed.size()))return;const auto& clip=gba::loops::clips[std::size_t(listed[std::size_t(row)])];
        if(selected)g.fillAll(getLookAndFeel().findColour(juce::TextEditor::highlightColourId));g.setColour(getLookAndFeel().findColour(juce::ListBox::textColourId));g.setFont(juce::Font(juce::FontOptions(13)));
        g.drawFittedText(juce::String(clip.name.data()),8,0,width-16,height,juce::Justification::centredLeft,2);
    }
    void selectedRowsChanged(int row) override {if(!updating&&row>=0&&row<int(listed.size()))choose(listed[std::size_t(row)],processor.loopPlayer.recipe().root,false);}
    void listBoxItemDoubleClicked(int row,const juce::MouseEvent&) override {if(row>=0&&row<int(listed.size()))choose(listed[std::size_t(row)],gba::loops::clips[std::size_t(listed[std::size_t(row)])].userReference?gba::loops::clips[std::size_t(listed[std::size_t(row)])].root:processor.loopPlayer.recipe().root,true);}
    void refreshList(){updating=true;listed.clear();const int family=style.getSelectedId()-2;for(std::size_t i=0;i<gba::loops::clips.size();++i)if(gba::loops::Selection::belongs(int(i),family))listed.push_back(int(i));takes.updateContent();shownClip=-1;updating=false;}
    int currentSource() const {const auto id=processor.composerState().sourceId;for(std::size_t i=0;i<gba::loops::clips.size();++i)if(id==gba::loops::clips[i].id.data())return int(i);const auto recipe=processor.loopPlayer.recipe();return recipe.imported?-1:recipe.clip;}
    void choose(int clip,int root,bool start){if(processor.composerState().freshSources){auto result=processor.varySourceLoop(clip,root,bars.getSelectedId(),start||processor.loopPlayer.playing(),style.getSelectedId()-2);if(result.failed())notice(result.getErrorMessage());}else {processor.rememberLoop(clip);processor.loopPlayer.select(clip,root,bars.getSelectedId());if(start)processor.loopPlayer.play(true);}roll.fitToNotes();refresh();}
    void chooseRandom(int root){
        if(listed.empty())return;if(processor.composerState().freshSources){auto result=processor.randomSourceVariation(style.getSelectedId()-2,root,bars.getSelectedId());if(result.failed())notice(result.getErrorMessage());}else processor.randomLoop(style.getSelectedId()-2,root,bars.getSelectedId());roll.fitToNotes();refresh();
    }
    void generateNew(int root){auto s=processor.composerState();s.enabled=true;gba::loops::Composer::setStyle(s.options,style.getSelectedId()-2);auto settings=processor.setComposerState(s);auto result=settings.wasOk()?processor.composeLoop(root,bars.getSelectedId(),true):settings;if(result.failed())notice(result.getErrorMessage());else {notice("New local MIDI composed. Draw/erase notes, save a scene or drag MIDI; WAV renders on request.");roll.fitToNotes();}refresh();}
    void refresh(){
        const auto composition=processor.composerState();keyboardMode.setSelectedId(composition.keyboardPlay?2:1,juce::dontSendNotification);piano.setPlayMode(composition.keyboardPlay);updatingMode=true;mode.setSelectedId(composition.enabled?2:1,juce::dontSendNotification);if(composition.enabled)style.setSelectedId(composition.options.style+2,juce::dontSendNotification);updatingMode=false;
        keepOnTop.setToggleState(composition.keepOnTop,juce::dontSendNotification);freshSources.setToggleState(composition.freshSources,juce::dontSendNotification);freshSources.setVisible(!composition.enabled);
        if(auto* top=getTopLevelComponent();top!=this&&top->isAlwaysOnTop()!=composition.keepOnTop)top->setAlwaysOnTop(composition.keepOnTop);
        takes.setVisible(!composition.enabled);composerControls.setVisible(composition.enabled);random.setVisible(!composition.enabled);generate.setVisible(composition.enabled);if(composition.enabled)composerControls.sync();
        piano.setTooltip(keyboardMode.getSelectedId()==2?"Play the selected synth or SoundFont instrument. Use the root menu to change loop key.":"Choose a tonic in any octave. Composer creates a new phrase; imported/edited MIDI transposes.");
        const auto r=processor.loopPlayer.recipe();const auto& clip=gba::loops::clips[std::size_t(r.clip)];const auto custom=r.imported?processor.loopPlayer.customSnapshot():std::shared_ptr<const gba::loops::EditableSequence>();
        if(!composition.enabled&&custom&&custom->origin==1&&currentSource()>=0&&style.getSelectedId()!=composition.options.style+2){style.setSelectedId(composition.options.style+2,juce::dontSendNotification);refreshList();}
        static constexpr const char* names[]{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
        keyLabel.setText(custom&&!custom->keyKnown?juce::String("MIDI SHIFT: ")+juce::String(r.root>6?r.root-12:r.root)+" st":juce::String("KEY: ")+names[r.root]+((custom?custom->minor:clip.minor)?" MINOR":" MAJOR"),juce::dontSendNotification);
        if(custom&&(custom->origin==2||custom->scaleId>2)&&custom->scaleId>0)keyLabel.setText(juce::String("KEY: ")+names[r.root]+" "+juce::String(gba::loops::Composer::scaleNames[std::size_t(custom->scaleId)].data()),juce::dontSendNotification);
        if(!custom&&clip.scaleId>2)keyLabel.setText(juce::String("KEY: ")+names[r.root]+" "+juce::String(gba::loops::Composer::scaleNames[std::size_t(clip.scaleId)].data()),juce::dontSendNotification);
        const auto sf=processor.romHacks.display();soundLabel.setText(custom?"MIDI: "+juce::String(custom->name):"SOURCE: "+juce::String(clip.name.data()),juce::dontSendNotification);
        if(shownRoot!=r.root){piano.setRoot(r.root);shownRoot=r.root;}rootChoice.setSelectedId(r.root+1,juce::dontSendNotification);
        bars.setSelectedId(r.bars,juce::dontSendNotification);play.setButtonText(processor.loopPlayer.playing()?"STOP LOOP":"PLAY LOOP");
        tempo.setValue(processor.loopPlayer.manualTempo(),juce::dontSendNotification);follow.setToggleState(processor.loopPlayer.followsTempo(),juce::dontSendNotification);
        const int shownId=r.imported?(custom&&custom->origin==1?currentSource():-2):r.clip;
        if(shownClip!=shownId){updating=true;if(shownId<0)takes.deselectAllRows();else for(std::size_t i=0;i<listed.size();++i)if(listed[i]==shownId)takes.selectRow(int(i));updating=false;}
        syncInstruments();prepareTransfer();roll.synchronize();updateRollView();const auto transfer=processor.loopExport.view();undo.setEnabled(processor.canUndoLoopMidi());redo.setEnabled(processor.canRedoLoopMidi());erase.setEnabled(roll.selectedNote().has_value());prepareWave.setEnabled(!transfer.busy);prepareWave.setButtonText(transfer.busy?"RENDERING "+juce::String(int(transfer.progress*100))+"%":"PREPARE WAV");cancelWave.setEnabled(transfer.busy);if(juce::Time::getMillisecondCounterHiRes()>=noticeUntil)userNotice.clear();exportStatus.setText(userNotice.isNotEmpty()?userNotice:transfer.status,juce::dontSendNotification);exportStatus.setTooltip(exportStatus.getText());
        const int family=style.getSelectedId()-2,remaining=processor.loopChoicesRemaining(family);
        if(composition.enabled){
            auto applied=composition.options;applied.root=r.root;applied.bars=r.bars;
            const juce::String heading=applied.lockChords?"CHORDS LOCKED: exact chord notes retained.":juce::String(gba::loops::Composer::progressionText(applied));
            const juce::String hint=applied.lockChords?"Unlock before changing key, scale or bars.":applied.style==5?"West Coast: try 91-93 BPM. Choose a feel.":applied.style==1?"Detroit: try 165-170 BPM. Choose a Detroit feel.":applied.style==6?"Florida: try 145 BPM. Choose a Florida feel.":applied.style==20?"Dark Trap: try 160 BPM with the new feels.":applied.style==19?"Flint: try 170 BPM with the four new feels.":applied.style==2?"Milwaukee: try 176-190 BPM. Apply with Generate.":"Generate applies the settings and locks at left.";
            help.setText(heading+"\n"+hint,juce::dontSendNotification);shownStyle=-99;
        }
        else if(shownStyle!=family||shownRemaining!=remaining||shownFresh!=composition.freshSources){
            help.setText(juce::String(int(listed.size()))+" takes / "+juce::String(remaining)+" unused. "+(composition.freshSources?"Fresh variations on.":"Original takes.")+"\nDouble-click reference takes for source key; BPM follows source (DAW sync wins). Drop MIDI here.",juce::dontSendNotification);
            shownStyle=family;shownRemaining=remaining;shownFresh=composition.freshSources;
        }
        help.setTooltip(help.getText());
        const bool playing=processor.loopPlayer.playing();if(playing||wasPlaying||shownClip!=shownId||shownBars!=r.bars||r.imported)roll.repaint();
        shownClip=shownId;shownBars=r.bars;wasPlaying=playing;
    }
    void timerCallback() override {if(isShowing())refresh();}
    void notice(const juce::String& message){userNotice=message;noticeUntil=juce::Time::getMillisecondCounterHiRes()+4500;exportStatus.setText(message,juce::dontSendNotification);exportStatus.setTooltip(message);}
    void chooseMidi(){chooser=std::make_unique<juce::FileChooser>("Import MIDI notes",juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),"*.mid;*.midi",true,false,this);juce::Component::SafePointer<LoopBrowserPanel> safe(this);chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[safe](const juce::FileChooser& c){if(safe&&c.getResult()!=juce::File())safe->loadMidiFile(c.getResult());});}
    void syncInstruments(){
        const auto revision=processor.romHacks.revision(),presets=processor.presets.revision();const auto customRevision=processor.customSounds.revision();if(customRevision!=customSoundRevision||revision!=soundRevision||presets!=presetRevision){
            updatingInstrument=true;instrument.clear(juce::dontSendNotification);instrumentIds.clear();customInstrumentIds.clear();const auto custom=processor.customSounds.view();if(!custom.entries.empty()){instrument.addSectionHeading("Custom Sounds");for(const auto& e:custom.entries){customInstrumentIds.add(e.id);instrument.addItem("Custom Sounds / "+e.name,200000+customInstrumentIds.size()-1);}}const auto sf=processor.romHacks.view();if(!sf.instruments.isEmpty()){instrument.addSectionHeading("Loaded SoundFont");for(int i=0;i<sf.instruments.size();++i)instrument.addItem("SF2: "+sf.instruments[i],i+1);}
            instrument.addSectionHeading("Synth presets");for(const auto& p:processor.presets.all()){instrumentIds.add(p.id);instrument.addItem(p.category+" / "+p.name,100000+instrumentIds.size()-1);}customSoundRevision=customRevision;soundRevision=revision;presetRevision=presets;cachedSfEnabled=sf.enabled;cachedSfSelected=sf.selected;updatingInstrument=false;
        }
        updatingInstrument=true;if(processor.customSounds.enabled()){const auto selected=processor.customSounds.view().selected;const int i=customInstrumentIds.indexOf(selected);instrument.setSelectedId(i>=0?200000+i:0,juce::dontSendNotification);}else if(cachedSfEnabled)instrument.setSelectedId(cachedSfSelected+1,juce::dontSendNotification);else{const int index=instrumentIds.indexOf(processor.presetId());instrument.setSelectedId(index>=0?100000+index:0,juce::dontSendNotification);}updatingInstrument=false;
    }
    void prepareTransfer(bool force=false){
        const double bpm=processor.loopPlayer.effectiveTempo();const std::uint64_t notes=processor.loopPlayer.changeRevision()*1099511628211ULL^std::uint64_t(std::llround(bpm*1000));
        const auto settings=processor.snapshot();std::uint64_t hash=notes+processor.customSounds.revision()+processor.romHacks.revision()+processor.performanceProfile().encode();for(float value:settings.values){std::uint32_t bits=0;std::memcpy(&bits,&value,sizeof(bits));hash=(hash^bits)*1099511628211ULL;}hash^=std::uint64_t(std::llround(processor.getSampleRate()));
        if(hash!=exportHash){exportHash=hash;processor.loopExport.invalidateWave(hash);}
        if(force||notes!=midiHash||!processor.loopExport.view().midiReady){auto result=processor.prepareLoopMidi();midiHash=notes;if(result.failed())notice(result.getErrorMessage());}
    }
    void requestWave(){prepareTransfer();auto result=processor.renderLoopWave(exportHash);if(result.failed())notice(result.getErrorMessage());else userNotice.clear();refresh();}
    void dragExport(bool midi,juce::Component* source){prepareTransfer(true);const auto transfer=processor.loopExport.view();if(midi?!transfer.midiReady:!transfer.ready){if(!midi)requestWave();notice(midi?"MIDI is unavailable.":"WAV is rendering. Drag again when WAV ready; MIDI is already available.");return;}juce::StringArray files{(midi?transfer.midi:transfer.wav).getFullPathName()};if(!juce::DragAndDropContainer::performExternalDragDropOfFiles(files,false,source))notice("This host could not start file dragging. Use SAVE MIDI or EXPORTS FOLDER.");}
    void updateRollView(){rollZoomLabel.setText(juce::String(int(roll.timeZoom()))+"x / "+juce::String(roll.visiblePitchCount())+" rows",juce::dontSendNotification);timeOut.setEnabled(roll.timeZoom()>1);timeIn.setEnabled(roll.timeZoom()<64);pitchOut.setEnabled(roll.visiblePitchCount()<128);pitchIn.setEnabled(roll.visiblePitchCount()>12);}
    void syncNoteControls(std::optional<gba::loops::Note> note){updatingNote=true;for(auto* s:{&noteStart,&noteLength,&notePitch,&noteVelocity})s->setEnabled(note.has_value());if(note){noteStart.setValue(note->tick,juce::dontSendNotification);noteLength.setValue(note->duration,juce::dontSendNotification);notePitch.setValue(note->key,juce::dontSendNotification);noteVelocity.setValue(note->velocity,juce::dontSendNotification);}updatingNote=false;}
    void editNoteField(int field){if(updatingNote)return;auto note=roll.selectedNote();if(!note)return;const int regionLength=roll.regionLengthTicks();if(field==0){note->tick=std::clamp(int(noteStart.getValue()),0,regionLength-1);note->duration=std::min(note->duration,regionLength-note->tick);}if(field==1)note->duration=std::clamp(int(noteLength.getValue()),1,regionLength-note->tick);if(field==2)note->key=std::uint8_t(notePitch.getValue());if(field==3)note->velocity=std::uint8_t(noteVelocity.getValue());roll.updateSelected(*note);}
    void showScenes(){if(!scenesOverlay){scenesOverlay=std::make_unique<LoopScenesPanel>(processor,[this]{scenesOverlay->setVisible(false);refresh();grabKeyboardFocus();},[this](juce::String text){notice(text);});addAndMakeVisible(*scenesOverlay);}else {scenesOverlay->refreshContent();scenesOverlay->setVisible(true);}scenesOverlay->setBounds(getLocalBounds().reduced(10));scenesOverlay->toFront(true);scenesOverlay->grabKeyboardFocus();}

    void exportMidi(){
        const auto r=processor.loopPlayer.recipe();
        auto content=std::make_shared<juce::MemoryBlock>();
        if(!writeEditedLoopMidi(processor.loopPlayer.selectedSnapshot(),r,processor.loopPlayer.followsTempo()?processor.loopPlayer.effectiveTempo():processor.loopPlayer.manualTempo(),*content)){help.setText("Could not prepare MIDI export.",juce::dontSendNotification);return;}
        chooser=std::make_unique<juce::FileChooser>("Save current melody as MIDI",juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("GBA2 Loop.mid"),"*.mid",true,false,this);
        juce::Component::SafePointer<LoopBrowserPanel> safe(this);
        chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting,[safe,content](const juce::FileChooser& dialog){if(safe!=nullptr&&dialog.getResult()!=juce::File()){auto target=dialog.getResult().withFileExtension(".mid");juce::TemporaryFile temp(target);const bool ok=temp.getFile().replaceWithData(content->getData(),content->getSize())&&temp.overwriteTargetFileWithTemporary();safe->help.setText(ok?"MIDI saved. Drop it onto a MIDI track that plays G Boy Advance 2.":"MIDI export failed; the previous file was retained.",juce::dontSendNotification);}});
    }
};

class LoopBrowserWindow final : public juce::DocumentWindow {
public:
    explicit LoopBrowserWindow(GbaProcessor& p):DocumentWindow("Loop Generator",juce::Colour(0xff11143d),DocumentWindow::closeButton),processor(p){
        look.setSkin(p.editorSkin.load());setName("Loop Generator window");setLookAndFeel(&look);setUsingNativeTitleBar(true);setResizable(true,false);
        auto* content=new LoopBrowserPanel(p);content->setSize(1040,640);setContentOwned(content,true);content->sendLookAndFeelChange();
        if(const auto* display=juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()){
            // userArea excludes the taskbar. Reserve space for the native frame
            // and title bar as well, including on a high-DPI laptop display.
            const auto area=display->userArea;const int availableWidth=std::max(320,area.getWidth()-40),availableHeight=std::max(240,area.getHeight()-64);
            setResizeLimits(std::min(832,availableWidth),std::min(512,availableHeight),1800,1400);
            centreWithSize(std::min(getWidth(),availableWidth),std::min(getHeight(),availableHeight));
        }else {setResizeLimits(832,512,1800,1400);centreWithSize(getWidth(),getHeight());}
        setVisible(true);
        setAlwaysOnTop(p.composerState().keepOnTop);
#if JUCE_WINDOWS && GBA_WINDOWS_SOFTWARE_EDITOR
        if(auto* peer=getPeer()){const int software=peer->getAvailableRenderingEngines().indexOf("Software Renderer");if(software>=0)peer->setCurrentRenderingEngine(software);}
#endif
    }
    ~LoopBrowserWindow() override {processor.loopPlayer.play(false);clearContentComponent();setLookAndFeel(nullptr);}
    void syncSkin(){if(look.skin()!=gba_ui::validSkin(processor.editorSkin.load())){look.setSkin(processor.editorSkin.load());sendLookAndFeelChange();repaint();}}
    void closeButtonPressed() override {processor.loopPlayer.play(false);setVisible(false);}
    void importMidi(const juce::File& file){if(auto* panel=dynamic_cast<LoopBrowserPanel*>(getContentComponent()))panel->loadMidiFile(file);setVisible(true);toFront(true);}
private:GbaProcessor& processor;ConsoleLook look;
};
