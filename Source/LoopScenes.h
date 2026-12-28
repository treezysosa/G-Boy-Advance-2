#pragma once
#include <juce_core/juce_core.h>
#include "loops/LoopPlayer.h"
#include "PerformanceProfile.h"
#include "ComposerState.h"

struct LoopScene {
    juce::String id,name,tags,instrument,presetId,presetName,presetCategory;
    bool favorite=false,followTempo=true;double tempo=120;
    gba::loops::EditableSequence source;gba::loops::Player::Recipe recipe;
    gba::Settings settings;std::uint32_t performance=0;juce::var soundFont,customSound;ComposerState composer;
};

// Application-data files contain existing note events, settings and optional
// SoundFont references only. No WAVs, samples, voices or credentials are stored.
class LoopScenes {
public:
    struct Entry {juce::String id,name,tags,instrument;bool favorite=false;};
    explicit LoopScenes(juce::File root):folder(root.getChildFile("Loop Scenes")){}
    juce::File userFolder() const {return folder;}
    const std::vector<Entry>& all() const noexcept{return entries;}
    std::vector<juce::String> filtered(juce::String query,bool favorites) const;
    juce::Result refresh();
    juce::Result read(juce::String id,LoopScene&) const;
    juce::Result saveAs(LoopScene,juce::String name,juce::String& savedId);
    juce::Result update(juce::String id,LoopScene);
    juce::Result rename(juce::String id,juce::String name);
    juce::Result remove(juce::String id);
    juce::Result toggleFavorite(juce::String id);
    juce::String lastError;
    static juce::var encode(const LoopScene&);
    static juce::Result decode(const juce::var&,LoopScene&);
    static bool validId(const juce::String&);
private:
    juce::File folder;std::vector<Entry> entries;
    juce::Result write(const LoopScene&);
    bool nameExists(juce::String name,juce::String except={}) const;
    void remember(const LoopScene&);
};
