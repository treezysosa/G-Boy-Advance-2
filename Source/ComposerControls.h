#pragma once
#include "PluginProcessor.h"

class ComposerControls final : public juce::Component {
public:
    explicit ComposerControls(GbaProcessor& p):processor(p){
        setName("Offline composer controls");
        for(auto* c:std::initializer_list<juce::Component*>{&title,&scales,&parts,&density,&complexity,&swing,&seed,&locked,&densityLabel,&complexityLabel,&swingLabel})addAndMakeVisible(c);
        title.setText("COMPOSITION OPTIONS",juce::dontSendNotification);title.setFont(juce::Font(juce::FontOptions(12,juce::Font::bold)));
        scales.setName("Composer scale");for(std::size_t i=0;i<gba::loops::Composer::scaleNames.size();++i)scales.addItem(juce::String(gba::loops::Composer::scaleNames[i].data()),int(i)+1);
        parts.setName("Composer parts");parts.addItem("Melody + chords",1);parts.addItem("Melody only",2);parts.addItem("Chords only",3);
        juce::Slider* sliders[]{&density,&complexity,&swing};const char* names[]{"Composer density","Composer complexity","Composer swing"};juce::Label* labels[]{&densityLabel,&complexityLabel,&swingLabel};const char* text[]{"DENSITY","COMPLEXITY","SWING"};
        for(int i=0;i<3;++i){sliders[i]->setName(names[i]);sliders[i]->setRange(0,i==2?60:100,1);sliders[i]->setSliderStyle(juce::Slider::LinearHorizontal);sliders[i]->setTextBoxStyle(juce::Slider::TextBoxRight,false,38,18);sliders[i]->onValueChange=[this]{apply();};labels[i]->setText(text[i],juce::dontSendNotification);labels[i]->setFont(juce::Font(juce::FontOptions(10)));}
        seed.setName("Composer seed");seed.setInputRestrictions(16,"0123456789abcdefABCDEF");seed.setTooltip("Copy this 16-character seed and lock it to reproduce Generate with the same settings. Changes apply on Generate.");seed.onReturnKey=[this]{applySeed();};seed.onFocusLost=[this]{applySeed();};
        locked.setName("Lock composer seed");locked.setButtonText("LOCK");locked.onClick=[this]{applySeed();};scales.onChange=[this]{apply();};parts.onChange=[this]{apply();};
        density.setTooltip("Rhythmic activity; genre and phrase development also shape the result.");complexity.setTooltip("Motif changes, pitch motion and richer voicings. Notes remain in the selected scale.");swing.setTooltip("Delay offbeat eighth-note positions. Changes apply on Generate.");sync();
    }
    ~ComposerControls() override {seed.onFocusLost=nullptr;seed.onReturnKey=nullptr;message={};}
    void resized() override {
        const int w=getWidth();title.setBounds(0,0,w,18);scales.setBounds(0,22,w,24);parts.setBounds(0,51,w,24);
        juce::Slider* sliders[]{&density,&complexity,&swing};juce::Label* labels[]{&densityLabel,&complexityLabel,&swingLabel};for(int i=0;i<3;++i){labels[i]->setBounds(0,81+i*33,w,12);sliders[i]->setBounds(0,94+i*33,w,19);}
        seed.setBounds(0,185,std::max(70,w-67),24);locked.setBounds(w-65,185,65,24);
    }
    void sync(){updating=true;const auto state=processor.composerState();scales.setSelectedId(state.options.scale+1,juce::dontSendNotification);parts.setSelectedId(state.options.parts+1,juce::dontSendNotification);density.setValue(state.options.density,juce::dontSendNotification);complexity.setValue(state.options.complexity,juce::dontSendNotification);swing.setValue(state.options.swing,juce::dontSendNotification);locked.setToggleState(state.options.lockSeed,juce::dontSendNotification);if(!seed.hasKeyboardFocus(true))seed.setText(juce::String(gba::loops::Composer::seedText(state.options.seed)),false);updating=false;}
    std::function<void(juce::String)> message;
private:
    GbaProcessor& processor;juce::Label title,densityLabel,complexityLabel,swingLabel;juce::ComboBox scales,parts;juce::Slider density,complexity,swing;juce::TextEditor seed;juce::ToggleButton locked;bool updating=false;
    void apply(){if(updating)return;auto state=processor.composerState();state.options.scale=scales.getSelectedId()-1;state.options.parts=parts.getSelectedId()-1;state.options.density=int(density.getValue());state.options.complexity=int(complexity.getValue());state.options.swing=int(swing.getValue());state.options.lockSeed=locked.getToggleState();auto result=processor.setComposerState(state);if(result.failed()&&message)message(result.getErrorMessage());}
    void applySeed(){if(updating)return;auto state=processor.composerState();std::uint64_t value=0;const auto text=seed.getText().trim();if(!composerHex(juce::var(text),value)){if(message)message("Use exactly 16 seed characters (0-9, a-f).");sync();return;}state.options.seed=value;state.options.lockSeed=locked.getToggleState();auto result=processor.setComposerState(state);if(result.failed()&&message)message(result.getErrorMessage());}
};
