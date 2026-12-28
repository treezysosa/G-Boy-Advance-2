#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "dsp/Effects.h"
// Uses a user-supplied x64 player through its standard VST2 interface. The MSE
// format and any instrument activation remain entirely with that player.
class MaizePlayer final {
public:
    static std::unique_ptr<MaizePlayer> create(const juce::File&,double,int,const juce::MemoryBlock&,bool offline,juce::String& error);
    static juce::Result validatePlayerFile(const juce::File&);
    ~MaizePlayer();
    void prepare(double,int);
    void settings(const gba::Settings&) noexcept;
    void midi(int status,int data1,int data2) noexcept;
    void preview() noexcept;
    void stopPreview() noexcept;
    void reset() noexcept;
    void render(float*,float*,int) noexcept;
    int activeKeys() const noexcept;
    juce::MemoryBlock saveState() const;
    juce::String playerName() const;
    void showEditor();
    void closeEditor();
    bool editorOpen() const noexcept;
    static constexpr std::size_t maxStateBytes=1024*1024;
private:
    struct Impl;
    std::unique_ptr<Impl> impl;
    MaizePlayer();
};
