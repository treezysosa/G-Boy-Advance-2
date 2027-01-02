#pragma once
#include "PluginProcessor.h"

class ComposerControls final : public juce::Component {
public:
    explicit ComposerControls(GbaProcessor& p):processor(p){
        setName("Offline composer controls");addAndMakeVisible(view);view.setName("Composer control scroll view");view.setViewedComponent(&body,false);view.setScrollBarsShown(true,false);view.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never);
        for(auto* c:std::initializer_list<juce::Component*>{&title,&feel,&feelLabel,&scales,&parts,&low,&high,&rangeLabel,&density,&complexity,&swing,&variation,&seed,&locked,&chordsLocked,&densityLabel,&complexityLabel,&swingLabel,&variationLabel})body.addAndMakeVisible(c);
        title.setText("COMPOSITION OPTIONS",juce::dontSendNotification);title.setFont(juce::Font(juce::FontOptions(12,juce::Font::bold)));
        feel.setName("Composer genre feel");
        feelLabel.setText("MILWAUKEE FEEL",juce::dontSendNotification);rangeLabel.setText("MELODY OCTAVES: LOW / HIGH",juce::dontSendNotification);
        for(auto* label:{&feelLabel,&rangeLabel})label->setFont(juce::Font(juce::FontOptions(10)));
        scales.setName("Composer scale");for(std::size_t i=0;i<gba::loops::Composer::scaleNames.size();++i)scales.addItem(juce::String(gba::loops::Composer::scaleNames[i].data()),int(i)+1);
        parts.setName("Composer parts");parts.addItem("Melody + chords",1);parts.addItem("Melody only",2);parts.addItem("Chords only",3);
        low.setName("Composer lowest octave");high.setName("Composer highest octave");for(int octave=2;octave<=7;++octave){low.addItem("C"+juce::String(octave),octave+1);high.addItem("B"+juce::String(octave),octave+1);}
        low.onChange=[this]{if(updating)return;if(high.getSelectedId()<low.getSelectedId())high.setSelectedId(low.getSelectedId(),juce::dontSendNotification);apply();};
        high.onChange=[this]{if(updating)return;if(low.getSelectedId()>high.getSelectedId())low.setSelectedId(high.getSelectedId(),juce::dontSendNotification);apply();};
        juce::Slider* sliders[]{&density,&complexity,&swing,&variation};const char* names[]{"Composer density","Composer complexity","Composer swing","Composer variation"};juce::Label* labels[]{&densityLabel,&complexityLabel,&swingLabel,&variationLabel};const char* text[]{"DENSITY","COMPLEXITY","SWING","VARIATION %"};
        for(int i=0;i<4;++i){sliders[i]->setName(names[i]);sliders[i]->setRange(0,i==2?60:100,1);sliders[i]->setSliderStyle(juce::Slider::LinearHorizontal);sliders[i]->setTextBoxStyle(juce::Slider::TextBoxRight,false,38,18);sliders[i]->onValueChange=[this]{apply();};labels[i]->setText(text[i],juce::dontSendNotification);labels[i]->setFont(juce::Font(juce::FontOptions(10)));}
        seed.setName("Composer seed");seed.setInputRestrictions(16,"0123456789abcdefABCDEF");seed.setTooltip("Lock this seed to repeat Generate with the same settings and compatible current phrase. Changes apply on Generate.");seed.onReturnKey=[this]{applySeed();};seed.onFocusLost=[this]{applySeed();};
        locked.setName("Lock composer seed");locked.setButtonText("LOCK");locked.onClick=[this]{applySeed();};chordsLocked.setName("Lock composer chords");chordsLocked.setButtonText("LOCK CHORDS");chordsLocked.onClick=[this]{apply();};scales.onChange=[this]{apply();};parts.onChange=[this]{apply();};feel.onChange=[this]{apply();};
        feel.setTooltip("Select a feel for Dark Trap, West Coast Hip Hop, Detroit Hip Hop, Florida Hip Hop, Milwaukee Hip Hop or Detroit / Flint Bounce, or let the seed choose. Generate applies the choice.");
        low.setTooltip("Lowest melody octave, beginning on C. Applies on Generate; chord pitches stay unchanged.");high.setTooltip("Highest melody octave, ending on B. Applies on Generate.");
        chordsLocked.setTooltip("Generate Melody + chords first, then retain its exact chord notes, timing and velocities while generating melody. Unlock before changing key, scale or bars, or after manual edits/imports.");
        variation.setTooltip("Change compatible current composition by whole bars: 0 keeps it, 100 creates a fresh phrase. New key/scale/length/genre/feel starts fresh. Lock chords to vary only the melody.");
        density.setTooltip("Rhythmic activity; genre and phrase development also shape the result.");complexity.setTooltip("Motif changes, pitch motion and richer voicings. Notes remain in the selected scale.");swing.setTooltip("Delay offbeat eighth-note positions. Changes apply on Generate.");sync();
    }
    ~ComposerControls() override {seed.onFocusLost=nullptr;seed.onReturnKey=nullptr;message={};view.setViewedComponent(nullptr,false);}
    void resized() override {
        view.setBounds(getLocalBounds());for(int i=0;i<2;++i)body.setSize(std::max(170,view.getMaximumVisibleWidth()),std::max(352,view.getMaximumVisibleHeight()));const int w=body.getWidth(),half=(w-5)/2;
        title.setBounds(0,0,w,18);feelLabel.setBounds(0,20,w,11);feel.setBounds(0,33,w,24);scales.setBounds(0,62,w,24);parts.setBounds(0,91,w,24);
        rangeLabel.setBounds(0,120,w,11);low.setBounds(0,133,half,24);high.setBounds(half+5,133,half,24);
        juce::Slider* sliders[]{&density,&complexity,&swing,&variation};juce::Label* labels[]{&densityLabel,&complexityLabel,&swingLabel,&variationLabel};for(int i=0;i<4;++i){labels[i]->setBounds(0,163+i*31,w,11);sliders[i]->setBounds(0,174+i*31,w,19);}
        seed.setBounds(0,292,std::max(70,w-67),24);locked.setBounds(w-65,292,65,24);chordsLocked.setBounds(0,322,w,24);
    }
    void sync(){
        updating=true;const auto state=processor.composerState();const auto& o=state.options;const int family=o.style==20?20:o.style==5?5:o.style==1?1:o.style==6?6:o.style==19?19:2;
        if(displayedFamily!=family){feel.clear(juce::dontSendNotification);feel.addItem("Random feel",1);const auto names=gba::loops::Composer::feelNames(family);for(std::size_t i=0;i<names.size();++i)feel.addItem(juce::String(names[i].data()),int(i)+2);displayedFamily=family;}
        feelLabel.setText(o.style==20?"DARK TRAP FEEL":o.style==5?"WEST COAST FEEL":o.style==1?"DETROIT FEEL":o.style==6?"FLORIDA FEEL":o.style==19?"FLINT FEEL":o.style==2?"MILWAUKEE FEEL":"GENRE FEEL",juce::dontSendNotification);feel.setSelectedId(o.feel+2,juce::dontSendNotification);feel.setEnabled(o.style==2||o.style==19||o.style==6||o.style==1||o.style==5||o.style==20);scales.setSelectedId(o.scale+1,juce::dontSendNotification);parts.setSelectedId(o.parts+1,juce::dontSendNotification);
        low.setSelectedId(o.lowOctave+1,juce::dontSendNotification);high.setSelectedId(o.highOctave+1,juce::dontSendNotification);density.setValue(o.density,juce::dontSendNotification);complexity.setValue(o.complexity,juce::dontSendNotification);swing.setValue(o.swing,juce::dontSendNotification);variation.setValue(o.variation,juce::dontSendNotification);
        locked.setToggleState(o.lockSeed,juce::dontSendNotification);chordsLocked.setToggleState(o.lockChords,juce::dontSendNotification);chordsLocked.setEnabled(o.lockChords||(o.parts==0&&processor.canLockComposerChords()));scales.setEnabled(!o.lockChords);parts.setEnabled(!o.lockChords);
        if(!seed.hasKeyboardFocus(true))seed.setText(juce::String(gba::loops::Composer::seedText(o.seed)),false);updating=false;
    }
    std::function<void(juce::String)> message;
private:
    GbaProcessor& processor;juce::Viewport view;juce::Component body;juce::Label title,feelLabel,rangeLabel,densityLabel,complexityLabel,swingLabel,variationLabel;juce::ComboBox feel,scales,parts,low,high;juce::Slider density,complexity,swing,variation;juce::TextEditor seed;juce::ToggleButton locked,chordsLocked;bool updating=false;int displayedFamily=-1;
    void apply(){if(updating)return;auto state=processor.composerState();auto& o=state.options;o.scale=scales.getSelectedId()-1;o.parts=parts.getSelectedId()-1;o.feel=feel.getSelectedId()-2;o.lowOctave=low.getSelectedId()-1;o.highOctave=high.getSelectedId()-1;o.density=int(density.getValue());o.complexity=int(complexity.getValue());o.swing=int(swing.getValue());o.variation=int(variation.getValue());o.lockSeed=locked.getToggleState();o.lockChords=chordsLocked.getToggleState();auto result=processor.setComposerState(state);if(result.failed()&&message)message(result.getErrorMessage());sync();}
    void applySeed(){if(updating)return;auto state=processor.composerState();std::uint64_t value=0;const auto text=seed.getText().trim();if(!composerHex(juce::var(text),value)){if(message)message("Use exactly 16 seed characters (0-9, a-f).");sync();return;}state.options.seed=value;state.options.lockSeed=locked.getToggleState();auto result=processor.setComposerState(state);if(result.failed()&&message)message(result.getErrorMessage());}
};
