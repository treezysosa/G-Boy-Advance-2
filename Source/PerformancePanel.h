#pragma once
#include "PluginProcessor.h"

class PerformancePanel final : public juce::Component,private juce::Timer {
public:
    explicit PerformancePanel(GbaProcessor& p):processor(p){
        setName("Performance settings");for(auto* c:std::initializer_list<juce::Component*>{&title,&mode,&light,&release,&description,&voices,&review,&reviewHelp})content.addAndMakeVisible(c);
        addAndMakeVisible(viewport);viewport.setViewedComponent(&content,false);viewport.setScrollBarsShown(true,false);
        title.setText("OPTIONAL OLDER PC PROFILE",juce::dontSendNotification);title.setFont(juce::Font(juce::FontOptions(18,juce::Font::bold)));
        mode.setName("Performance profile");mode.addItem("Original patch - no overrides",1);mode.addItem("Older PC - maximum 12 voices/layers",2);mode.addItem("Older PC - maximum 8 voices/layers",3);
        light.setName("Lighter effects");release.setName("Shorter release tails");mode.onChange=[this]{apply();};light.onClick=[this]{apply();};release.onClick=[this]{apply();};
        description.setText("The voice cap applies to synth voices and SoundFont sample layers. Optional effects bypass and shorter releases change the sound. Original parameter values stay intact; choose Original patch to restore them. Caps affect new notes.\n\nWAV export now runs only when requested. MIDI drag/copy stays available without a render. SoundFont exports share decoded sample data with independent playback state.",juce::dontSendNotification);description.setJustificationType(juce::Justification::topLeft);description.setFont(juce::Font(juce::FontOptions(13)));
        if(processor.customSounds.enabled())description.setText("For a custom Maize instrument, the 8/12-note cap releases older held keys. The player controls its release tails and sample-layer count; use its native editor for those settings. Lighter effects bypasses G Boy output effects. No percentage CPU improvement is promised for an external instrument. WAV export creates a separate player instance only when requested.",juce::dontSendNotification);
        review.setName("Open preset listening review");review.onClick=[this]{chooser=std::make_unique<juce::FileChooser>("Open an extracted preset review pack (Listen.html)",juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),"*.html");juce::Component::SafePointer<PerformancePanel> safe(this);chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[safe](const juce::FileChooser& c){if(safe&&c.getResult().existsAsFile())c.getResult().startAsProcess();});};
        reviewHelp.setText("Factory listening review: open the existing offline review pack for loudness-matched A/B, ratings and feedback export. The 634 retained factory sounds keep their settings. Human listening verdicts are still needed before sound replacements or level changes.",juce::dontSendNotification);reviewHelp.setJustificationType(juce::Justification::topLeft);reviewHelp.setFont(juce::Font(juce::FontOptions(12)));
        sync();startTimerHz(5);
    }
    ~PerformancePanel() override {stopTimer();}
    void resized() override {viewport.setBounds(getLocalBounds());content.setSize(std::max(200,getWidth()-viewport.getScrollBarThickness()),440);const int w=content.getWidth();title.setBounds(20,14,w-40,28);mode.setBounds(20,53,std::min(460,w-40),30);light.setBounds(20,94,w-40,26);release.setBounds(20,126,w-40,26);voices.setBounds(20,160,w-40,25);description.setBounds(20,194,w-40,140);review.setBounds(20,354,245,28);reviewHelp.setBounds(280,350,std::max(60,w-300),80);}
private:
    GbaProcessor& processor;juce::Component content;juce::Viewport viewport;juce::Label title,description,voices,reviewHelp;juce::ComboBox mode;juce::ToggleButton light{"Bypass ambience, modulation and distortion"},release{"Limit synth/SoundFont releases to 0.65 s"};juce::TextButton review{"OPEN LISTENING REVIEW"};std::unique_ptr<juce::FileChooser> chooser;
    void apply(){processor.setPerformanceProfile({mode.getSelectedId()-1,light.getToggleState(),release.getToggleState()});sync();}
    void sync(){const auto options=processor.performanceProfile();mode.setSelectedId(options.mode+1,juce::dontSendNotification);light.setToggleState(options.lightEffects,juce::dontSendNotification);release.setToggleState(options.shortRelease,juce::dontSendNotification);light.setEnabled(options.mode>0);release.setEnabled(options.mode>0&&!processor.customSounds.enabled());release.setTooltip(processor.customSounds.enabled()?"Use the Maize player to change sampled instrument release tails.":"Limit synthesis and SoundFont release tails.");voices.setText("Active voices/layers: "+juce::String(processor.voiceCount())+"    Effective limit: "+juce::String(int(processor.snapshot()[gba::Param::Voices])),juce::dontSendNotification);}
    void timerCallback() override {if(isShowing())sync();}
};
