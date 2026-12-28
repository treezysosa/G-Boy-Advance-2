#pragma once
#include "PluginProcessor.h"
#include "UiSkins.h"

class ConsoleLook final : public juce::LookAndFeel_V4 {
public:
    ConsoleLook();
    void setSkin(int);
    int skin() const noexcept {return currentSkin;}
    juce::Colour colour(juce::Colour) const;
    juce::Colour shell(juce::Colour,bool body=false) const;
    void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&,juce::Button&,const juce::Colour&,bool,bool) override;
    void drawButtonText(juce::Graphics&,juce::TextButton&,bool,bool) override;
    void drawLinearSlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider::SliderStyle,juce::Slider&) override;
private:
    int currentSkin=0;
};
class DirectionPad final : public juce::Component {
public:
    std::function<void(int)> onDirection;
    DirectionPad();
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
private:
    std::array<std::unique_ptr<juce::Button>,4> directions;
};
class ConsoleKeyboard final : public juce::MidiKeyboardComponent {
public:
    explicit ConsoleKeyboard(juce::MidiKeyboardState& state):MidiKeyboardComponent(state,horizontalKeyboard) {}
private:
    void drawWhiteNote(int,juce::Graphics&,juce::Rectangle<float>,bool,bool,juce::Colour,juce::Colour) override;
    void drawBlackNote(int,juce::Graphics&,juce::Rectangle<float>,bool,bool,juce::Colour) override;
};
class ConsoleRoundButton final : public juce::TextButton {
public:
    explicit ConsoleRoundButton(const juce::String& label):TextButton(label) {getProperties().set("round",true);}
    bool hitTest(int x,int y) override {
        const auto b=getLocalBounds().toFloat().reduced(3);
        if(b.isEmpty())return false;
        const float dx=(float(x)-b.getCentreX())/(b.getWidth()*.5f),dy=(float(y)-b.getCentreY())/(b.getHeight()*.5f);
        return dx*dx+dy*dy<=1;
    }
};
class RomCartridgeButton final : public juce::TextButton {
public:explicit RomCartridgeButton(const juce::String& label="ROM Hacks"):TextButton(label){}
    void paintButton(juce::Graphics&,bool,bool) override;
};
class GbaEditor final : public juce::AudioProcessorEditor,public juce::FileDragAndDropTarget,private juce::Timer {
public:
    explicit GbaEditor(GbaProcessor&);
    ~GbaEditor() override;
    void paint(juce::Graphics&) override;
    void paintOverChildren(juce::Graphics&) override;
    bool isInterestedInFileDrag(const juce::StringArray&) override;
    void fileDragEnter(const juce::StringArray&,int,int) override;
    void fileDragExit(const juce::StringArray&) override;
    void filesDropped(const juce::StringArray&,int,int) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
    void parentHierarchyChanged() override;
    void visibilityChanged() override;
private:
    GbaProcessor& processor;
    ConsoleLook look;
    juce::TooltipWindow tooltip {this,650};
    ConsoleKeyboard keyboard;
    juce::TextButton previous {"<"},next {">"},presetDisplay,start {"START"},select {"SELECT"};
    ConsoleRoundButton aButton {"A"},bButton {"B"};
    DirectionPad dpad;
    RomCartridgeButton romCartridge;
    RomCartridgeButton loopCartridge {"Loop Generator"};
    std::unique_ptr<juce::DocumentWindow> loopWindow;
    juce::Slider volume,glide,pitch;
    std::array<juce::Slider,4> macros;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> volumeAttachment,glideAttachment;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>,4> macroAttachments;
    std::array<int,4> mapping {{-1,-1,-1,-1}};
    std::unique_ptr<juce::Component> overlay;
    bool signalLed=false;
    bool soundFontDrag=false,midiFileDrag=false;
    juce::Image housingCache;
    float housingScale=0;
    int housingSkin=-1;
    void paintHousing(juce::Graphics&);
    void timerCallback() override;
    void updateMacros();
    void showBrowser();
    void showAdvanced();
    void showSoundFonts();
    void showLoopGenerator();
    void closeOverlay();
    void setMainControlsEnabled(bool);
    void configureRenderer();
    void applySkin();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GbaEditor)
};
