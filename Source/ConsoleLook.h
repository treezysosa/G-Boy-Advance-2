#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Each independent window owns its theme. A floating browser must never hold
// a reference to a LookAndFeel owned by a host-created, short-lived editor.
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
