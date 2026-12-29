#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "dsp/SynthEngine.h"
#include "PresetManager.h"
#include "SoundFontManager.h"
#include "CustomSounds.h"
#include "loops/LoopPlayer.h"
#include "loops/LoopSelection.h"
#include "LoopExport.h"
#include "PerformanceProfile.h"
#include "loops/EditHistory.h"
#include "LoopScenes.h"
#include "ComposerState.h"

class GbaProcessor final : public juce::AudioProcessor, private juce::MidiKeyboardStateListener, private juce::Timer {
public:
    explicit GbaProcessor(juce::File dataRoot={});
    ~GbaProcessor() override;
    void prepareToPlay(double,int) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override {return true;}
    const juce::String getName() const override {return "G Boy Advance 2";}
    bool acceptsMidi() const override {return true;}
    bool producesMidi() const override {return false;}
    bool isMidiEffect() const override {return false;}
    double getTailLengthSeconds() const override;
    int getNumPrograms() override;
    int getCurrentProgram() override {return currentProgram.load();}
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;
    gba::Settings snapshot() const noexcept;
    gba::Settings rawSnapshot() const noexcept;
    PerformanceProfile performanceProfile() const noexcept {return PerformanceProfile::decode(performanceBits.load());}
    void setPerformanceProfile(PerformanceProfile);
    void applyPreset(const GbaPreset&);
    void setEditorSkin(int);
    void setNewSkinOnLaunch(bool);
    void renameCurrentPreset(const juce::String&);
    juce::String presetId() const;
    juce::String presetName() const;
    juce::String presetCategory() const;
    juce::String stateNotice() const;
    void preview();
    void stopPreview();
    void uiPitch(int);
    void panic();
    void servicePendingProgram();
    int voiceCount() const noexcept {return active.load();}
    float outputLevel() const noexcept {return level.load();}
    std::atomic<int> editorWidth {1280};
    std::atomic<int> editorSkin {0}; // Appearance settings never change audio parameters.
    std::atomic<bool> newSkinOnLaunch {true};
    juce::AudioProcessorValueTreeState state;
    juce::MidiKeyboardState keyboard;
    PresetManager presets;
    CustomSounds customSounds;
    SoundFontManager romHacks;
    gba::loops::Player loopPlayer;
    LoopExport loopExport;
    LoopScenes loopScenes;
    juce::Result importLoopMidi(const juce::File&);
    juce::Result shuffleLoopMidi(bool chordBlocks);
    juce::Result editLoopNote(std::size_t,const gba::loops::Note&,std::uint64_t expectedRevision);
    juce::Result deleteLoopNote(std::size_t,std::uint64_t expectedRevision);
    juce::Result editableLoopSnapshot(gba::loops::EditableSequence&,std::uint64_t& revision) const;
    juce::Result replaceLoopNotes(std::vector<gba::loops::Note>,std::uint64_t expectedRevision);
    juce::Result undoLoopMidi(bool redo=false);
    bool canUndoLoopMidi() const;
    bool canRedoLoopMidi() const;
    void clearLoopMidiHistory();
    ComposerState composerState() const;
    bool canLockComposerChords() const;
    juce::Result setComposerState(ComposerState);
    juce::Result composeLoop(int root,int bars,bool play=true);
    juce::Result varySourceLoop(int clip,int root,int bars,bool play=true,int style=-2);
    juce::Result randomSourceVariation(int style,int root,int bars);
    juce::Result prepareLoopMidi();
    // Message-thread UI services. The instrument owns the floating browser so
    // selecting another Channel Rack instrument can close/recreate the main
    // host editor without destroying the browser or its in-progress edits.
    void showLoopBrowser();
    void importLoopBrowserMidi(const juce::File&);
    juce::Result renderLoopWave(std::uint64_t signature);
    LoopScene captureLoopScene() const;
    juce::Result saveLoopScene(juce::String name,juce::String tags,juce::String replaceId={});
    juce::Result loadLoopScene(juce::String id);
    juce::String currentLoopSceneId() const;
    int randomLoop(int style,int root,int bars);
    void rememberLoop(int clip);
    int loopChoicesRemaining(int style) const;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
private:
    std::unique_ptr<juce::DocumentWindow> loopBrowserWindow;
    void syncLoopBrowserSkin();
    void destroyLoopBrowser();
    struct Command {int kind=0,channel=1,note=60;float value=0;};
    std::array<Command,256> commands{};
    juce::AbstractFifo commandFifo {256}; // Message thread produces; audio thread consumes.
    std::atomic<bool> panicRequested {false};
    std::atomic<int> pitchRequested {-1};
    std::array<std::atomic<float>*,gba::parameterCount> raw{};
    std::unique_ptr<gba::SynthEngine> engine;
    std::atomic<int> pendingProgram {-1},currentProgram {0},active {0};
    std::atomic<float> level {0};
    // State serialization and UI metadata may run on different non-audio threads.
    mutable juce::CriticalSection metadataLock;
    juce::String activePresetId,activePresetName {"Custom patch"},activePresetCategory {"User"};
    bool removedSamplePlayback=false;
    bool editorAppearanceInitialized=false;
    void initializeEditorAppearance();
    void applyCustomSound(const CustomSounds::Entry&);
    MaizePlayer* blockCustom=nullptr;bool customMode=false;
    std::atomic<int> customProgramEcho{-1};
    std::uint64_t customRevision=0;
    std::array<std::array<int,3>,256> pendingCustomMidi{};int pendingCustomCount=0;
    bool soundFontMode=false;int modeFade=0;float lastLeft=0,lastRight=0,modeLeft=0,modeRight=0;
    std::uint64_t soundFontRevision=0;
    std::uint64_t loopRevision=0;
    gba::loops::Selection loopSelection;
    gba::loops::EditHistory midiHistory;
    ComposerState composition;
    std::array<std::uint64_t,64> recentCompositions{};std::size_t recentCompositionCount=0;
    juce::String activeLoopSceneId;
    std::atomic<std::uint32_t> performanceBits{0};
    std::atomic<std::uint64_t> performanceChanges{0};std::uint64_t shownPerformanceChanges=0;
    juce::Result commitLoopMidi(gba::loops::EditableSequence,bool remember);
    std::vector<gba::loops::ComposerBasis> composerBasisHistory;
    void rememberComposerBasis(const gba::loops::ComposerBasis&);
    void restoreComposerBasis();
    void enqueue(Command) noexcept;
    void drainCommands() noexcept;
    void midi(const juce::MidiMessage&) noexcept;
    void handleNoteOn(juce::MidiKeyboardState*,int,int,float) override;
    void handleNoteOff(juce::MidiKeyboardState*,int,int,float) override;
    void timerCallback() override;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GbaProcessor)
};
