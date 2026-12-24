#pragma once
#include "PluginProcessor.h"
#include "LoopMidi.h"

class LoopBrowserPanel final : public juce::Component,private juce::ListBoxModel,private juce::Timer {
    class KeyPiano final : public juce::MidiKeyboardComponent,public juce::SettableTooltipClient {
    public:
        explicit KeyPiano(juce::MidiKeyboardState& s):MidiKeyboardComponent(s,horizontalKeyboard){}
        std::function<void(int)> choose;
    private:
        bool mouseDownOnKey(int note,const juce::MouseEvent&) override {if(choose)choose(note%12);return false;}
    };
    class Roll final : public juce::Component {
    public:
        explicit Roll(gba::loops::Player& p):player(p){setName("Loop melody preview");}
        void paint(juce::Graphics& g) override {
            const auto r=player.recipe();const auto& clip=gba::loops::clips[std::size_t(r.clip)];
            const auto b=getLocalBounds().toFloat().reduced(1);g.fillAll(juce::Colour(0xff080c25));
            const auto accent=getLookAndFeel().findColour(juce::Slider::thumbColourId);
            for(int bar=0;bar<=r.bars;++bar){g.setColour(juce::Colours::white.withAlpha(bar%4==0?.22f:.09f));const float x=b.getX()+b.getWidth()*float(bar)/float(r.bars);g.drawVerticalLine(int(x),b.getY(),b.getBottom());}
            int shift=(r.root-clip.root+12)%12;if(shift>6)shift-=12;
            const int beats=r.bars*4;
            for(int repeat=0;repeat<(r.bars==16?2:1);++repeat)for(const auto& n:clip.notes){
                const float start=float(n.tick)/gba::loops::ticksPerBeat+float(repeat*32);if(start>=beats)continue;
                const float duration=std::min(float(n.duration)/gba::loops::ticksPerBeat,float(beats)-start);
                const float x=b.getX()+b.getWidth()*start/float(beats);
                const float y=b.getBottom()-b.getHeight()*float(int(n.key)+shift-36)/60.0f;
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
        for(auto* c:std::initializer_list<juce::Component*>{&style,&bars,&tempo,&follow,&piano,&roll,&takes,&random,&play,&stop,&save,&title,&keyLabel,&soundLabel,&help})addAndMakeVisible(c);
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
        piano.choose=[this](int root){chooseRandom(root);};
        style.onChange=[this]{refreshList();if(!listed.empty())choose(listed[0],processor.loopPlayer.recipe().root,false);};
        bars.onChange=[this]{const auto r=processor.loopPlayer.recipe();processor.loopPlayer.select(r.clip,r.root,bars.getSelectedId());refresh();};
        tempo.onValueChange=[this]{processor.loopPlayer.setTempo(tempo.getValue());};follow.onClick=[this]{processor.loopPlayer.setFollowTempo(follow.getToggleState());};
        random.onClick=[this]{chooseRandom(processor.loopPlayer.recipe().root);};
        play.onClick=[this]{processor.loopPlayer.play(!processor.loopPlayer.playing());refresh();};stop.onClick=[this]{processor.loopPlayer.play(false);refresh();};
        save.onClick=[this]{exportMidi();};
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
        const int w=getWidth();title.setBounds(22,14,w-44,34);style.setBounds(22,61,w-238,30);bars.setBounds(w-200,61,178,30);
        takes.setBounds(22,104,214,183);roll.setBounds(250,104,w-272,183);
        keyLabel.setBounds(22,298,210,28);soundLabel.setBounds(235,298,w-257,28);
        piano.setBounds(22,337,w-44,101);piano.setKeyWidth(float(w-44)/7);
        tempo.setBounds(22,454,w-230,30);follow.setBounds(w-198,454,176,30);
        const int cell=(w-59)/4;random.setBounds(22,502,cell,34);play.setBounds(27+cell,502,cell,34);stop.setBounds(32+cell*2,502,cell,34);save.setBounds(37+cell*3,502,cell,34);
        help.setBounds(22,552,w-44,49);
    }
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::spaceKey){play.triggerClick();return true;}
        if(key==juce::KeyPress::returnKey){random.triggerClick();return true;}
        return false;
    }
private:
    GbaProcessor& processor;juce::MidiKeyboardState keyState;KeyPiano piano;Roll roll;
    juce::TooltipWindow tooltip{this,650};
    juce::ComboBox style,bars;juce::Slider tempo;juce::ToggleButton follow{"DAW TEMPO"};
    juce::ListBox takes;juce::TextButton random{"RANDOM MELODY"},play{"PLAY LOOP"},stop{"STOP"},save{"SAVE MIDI"};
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
        const auto r=processor.loopPlayer.recipe();const auto& clip=gba::loops::clips[std::size_t(r.clip)];
        static constexpr const char* names[]{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
        keyLabel.setText(juce::String("KEY: ")+names[r.root]+(clip.minor?" MINOR":" MAJOR"),juce::dontSendNotification);
        const auto sf=processor.romHacks.display();soundLabel.setText("SOUND: "+(sf.enabled&&!sf.instrument.isEmpty()?sf.instrument:processor.presetName()),juce::dontSendNotification);
        if(shownRoot!=r.root){keyState.allNotesOff(0);keyState.noteOn(1,60+r.root,1);shownRoot=r.root;}
        bars.setSelectedId(r.bars,juce::dontSendNotification);play.setButtonText(processor.loopPlayer.playing()?"STOP LOOP":"PLAY LOOP");
        tempo.setValue(processor.loopPlayer.manualTempo(),juce::dontSendNotification);follow.setToggleState(processor.loopPlayer.followsTempo(),juce::dontSendNotification);
        if(shownClip!=r.clip){updating=true;for(std::size_t i=0;i<listed.size();++i)if(listed[i]==r.clip)takes.selectRow(int(i));updating=false;}
        const int family=style.getSelectedId()-2,remaining=processor.loopChoicesRemaining(family);
        if(shownStyle!=family||shownRemaining!=remaining){
            help.setText(juce::String(int(listed.size()))+" Sound-created takes / "+juce::String(remaining)+" unused this cycle. Random repeats after this set is exhausted.\n16 bars repeats an 8-bar phrase. Choose a sound in the main plugin; audition uses channel 16.",juce::dontSendNotification);
            shownStyle=family;shownRemaining=remaining;
        }
        const bool playing=processor.loopPlayer.playing();if(playing||wasPlaying||shownClip!=r.clip||shownBars!=r.bars)roll.repaint();
        shownClip=r.clip;shownBars=r.bars;wasPlaying=playing;
    }
    void timerCallback() override {if(isShowing())refresh();}
    void exportMidi(){
        const auto r=processor.loopPlayer.recipe();
        auto content=std::make_shared<juce::MemoryBlock>();
        if(!writeExistingLoopMidi(r,processor.loopPlayer.manualTempo(),*content)){help.setText("Could not prepare MIDI export.",juce::dontSendNotification);return;}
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
