#pragma once
#include "PluginProcessor.h"

class LoopScenesPanel final : public juce::Component,private juce::ListBoxModel {
public:
    LoopScenesPanel(GbaProcessor& p,std::function<void()> close,std::function<void(juce::String)> result):processor(p),closePanel(std::move(close)),report(std::move(result)),list("Saved loop scenes",this){
        setName("Loop scene browser");for(auto* c:std::initializer_list<juce::Component*>{&title,&search,&favorites,&list,&name,&tags,&load,&save,&update,&rename,&favorite,&remove,&refresh,&folder,&back,&status})addAndMakeVisible(c);
        title.setText("SAVED LOOP SCENES",juce::dontSendNotification);title.setFont(juce::Font(juce::FontOptions(22,juce::Font::bold)));search.setName("Scene search");search.setTextToShowWhenEmpty("Search scene names, sounds and tags...",juce::Colours::grey);name.setName("Scene name");name.setTextToShowWhenEmpty("Scene name",juce::Colours::grey);tags.setName("Scene tags");tags.setTextToShowWhenEmpty("Tags (optional)",juce::Colours::grey);favorites.setName("Favorite scenes only");list.setRowHeight(42);
        search.onTextChange=[this]{filter();};favorites.onClick=[this]{filter();};back.onClick=[this]{if(closePanel)closePanel();};refresh.onClick=[this]{reload();};folder.onClick=[this]{processor.loopScenes.userFolder().createDirectory();processor.loopScenes.userFolder().revealToUser();};
        save.onClick=[this]{auto r=processor.saveLoopScene(name.getText(),tags.getText());if(r.wasOk()){selected=processor.currentLoopSceneId();filter();}show(r,"Scene saved with notes, sound, tempo, key and profile.");};
        update.onClick=[this]{show(processor.saveLoopScene(name.getText(),tags.getText(),selected),"Selected scene updated from the current loop.");filter();};
        load.onClick=[this]{loadSelected();};rename.onClick=[this]{show(processor.loopScenes.rename(selected,name.getText()),"Scene renamed.");filter();};favorite.onClick=[this]{show(processor.loopScenes.toggleFavorite(selected),"Scene favorite updated.");filter();};
        remove.onClick=[this]{const auto id=selected;if(id.isEmpty())return;juce::Component::SafePointer<LoopScenesPanel> safe(this);juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon,"Delete loop scene?","Delete this saved user scene? Exported WAV/MIDI files and factory takes are retained.","Delete","Cancel",this,juce::ModalCallbackFunction::create([safe,id](int answer){if(safe&&answer==1){safe->show(safe->processor.loopScenes.remove(id),"Scene deleted.");safe->selected.clear();safe->filter();}}));};
        status.setJustificationType(juce::Justification::topLeft);selected=processor.currentLoopSceneId();reload();if(name.getText().isEmpty())name.setText(juce::String(processor.loopPlayer.selectedSnapshot().name).substring(0,80));
    }
    void refreshContent(){reload();}
    ~LoopScenesPanel() override {list.setModel(nullptr);}
    void paint(juce::Graphics& g) override {g.fillAll(getLookAndFeel().findColour(juce::PopupMenu::backgroundColourId).brighter(.15f));}
    void resized() override {
        const int w=getWidth(),h=getHeight();title.setBounds(22,16,w-230,30);back.setBounds(w-180,16,158,30);search.setBounds(22,60,w-230,28);favorites.setBounds(w-195,60,175,28);list.setBounds(22,102,w-44,std::max(80,h-305));
        name.setBounds(22,h-190,(w-54)/2,28);tags.setBounds(32+(w-54)/2,h-190,(w-54)/2,28);const int cell=(w-59)/4;
        juce::Button* first[]{&load,&save,&update,&favorite};juce::Button* second[]{&rename,&remove,&refresh,&folder};for(int i=0;i<4;++i){first[i]->setBounds(22+i*(cell+5),h-148,cell,30);second[i]->setBounds(22+i*(cell+5),h-108,cell,30);}status.setBounds(22,h-65,w-44,52);
    }
    bool keyPressed(const juce::KeyPress& key) override {if(key==juce::KeyPress::escapeKey){back.onClick();return true;}if(key==juce::KeyPress::returnKey){loadSelected();return true;}return false;}
private:
    GbaProcessor& processor;std::function<void()> closePanel;std::function<void(juce::String)> report;juce::Label title,status;juce::TextEditor search,name,tags;juce::ToggleButton favorites{"FAVORITES ONLY"};juce::ListBox list;
    juce::TextButton load{"LOAD SCENE"},save{"SAVE AS SCENE"},update{"UPDATE SCENE"},rename{"RENAME"},favorite{"FAVORITE"},remove{"DELETE SCENE"},refresh{"REFRESH"},folder{"SCENES FOLDER"},back{"BACK TO LOOP"};juce::String selected;std::vector<juce::String> ids;bool updating=false;
    int getNumRows() override{return int(ids.size());}
    const LoopScenes::Entry* entry(juce::String id) const {for(const auto& e:processor.loopScenes.all())if(e.id==id)return &e;return nullptr;}
    void paintListBoxItem(int row,juce::Graphics& g,int w,int h,bool chosen) override {if(row<0||row>=int(ids.size()))return;const auto* e=entry(ids[std::size_t(row)]);if(!e)return;if(chosen)g.fillAll(getLookAndFeel().findColour(juce::TextEditor::highlightColourId));g.setColour(getLookAndFeel().findColour(juce::ListBox::textColourId));g.setFont(juce::Font(juce::FontOptions(14)));g.drawText((e->favorite?"* ":"")+e->name,10,1,w-20,h/2,juce::Justification::centredLeft);g.setFont(juce::Font(juce::FontOptions(11)));g.drawText(e->instrument,10,h/2,w-20,h/2,juce::Justification::centredLeft);}
    void selectedRowsChanged(int row) override {if(updating)return;selected=row>=0&&row<int(ids.size())?ids[std::size_t(row)]:juce::String();if(const auto* e=entry(selected)){name.setText(e->name,false);tags.setText(e->tags,false);}syncButtons();}
    void listBoxItemDoubleClicked(int row,const juce::MouseEvent&) override {if(row>=0&&row<int(ids.size())){selected=ids[std::size_t(row)];loadSelected();}}
    void filter(){updating=true;ids=processor.loopScenes.filtered(search.getText(),favorites.getToggleState());list.updateContent();list.deselectAllRows();for(std::size_t i=0;i<ids.size();++i)if(ids[i]==selected)list.selectRow(int(i));updating=false;syncButtons();}
    void syncButtons(){const auto* e=entry(selected);const bool valid=e&&std::find(ids.begin(),ids.end(),selected)!=ids.end();for(auto* b:{&load,&update,&rename,&favorite,&remove})b->setEnabled(valid);favorite.setButtonText(e&&e->favorite?"UNFAVORITE":"FAVORITE");}
    void reload(){auto result=processor.loopScenes.refresh();filter();if(result.failed())status.setText(result.getErrorMessage(),juce::dontSendNotification);else status.setText(processor.loopScenes.lastError.isNotEmpty()?processor.loopScenes.lastError:"Save the current loop as a named scene. SoundFonts are referenced, not embedded.",juce::dontSendNotification);}
    void show(juce::Result result,juce::String okay){const auto text=result.wasOk()?okay:result.getErrorMessage();status.setText(text,juce::dontSendNotification);if(report)report(text);}
    void loadSelected(){if(selected.isEmpty())return;auto result=processor.loadLoopScene(selected);show(result,"Scene loaded. Press PLAY LOOP to audition.");if(result.wasOk()&&closePanel)closePanel();}
};
