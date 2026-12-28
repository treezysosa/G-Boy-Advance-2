#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

// Shared bevelled key rendering for the main instrument and Loop Generator.
class ConsoleKeyboard : public juce::MidiKeyboardComponent {
public:
    explicit ConsoleKeyboard(juce::MidiKeyboardState& state):MidiKeyboardComponent(state,horizontalKeyboard) {}
private:
    void drawWhiteNote(int,juce::Graphics&,juce::Rectangle<float>,bool,bool,juce::Colour,juce::Colour) override;
    void drawBlackNote(int,juce::Graphics&,juce::Rectangle<float>,bool,bool,juce::Colour) override;
};
