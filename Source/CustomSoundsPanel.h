#pragma once
#include "PluginProcessor.h"

// Real components; the vendor editor is opened separately through its player.
class CustomSoundsPanel final : public juce::Component, public juce::FileDragAndDropTarget,
                                private juce::ListBoxModel, private juce::Timer {
public:
    CustomSoundsPanel(GbaProcessor& p, std::function<void()> close, bool embedded=false)
        : processor(p), closePanel(std::move(close)), inBrowser(embedded), list("Custom instruments",this) {
        setName("Custom Sounds browser");setWantsKeyboardFocus(true);
        for(auto* c:std::initializer_list<juce::Component*>{&back,&player,&import,&refreshButton,&folder,&search,&list,&load,&preview,&stop,&editor,&synth,&name,&save,&rename,&remove,&status,&playerLabel})addAndMakeVisible(c);
        back.setVisible(!inBrowser);search.setName("Custom sound search");name.setName("Custom preset name");status.setName("Custom Sounds status");
        search.setTextToShowWhenEmpty("Search custom instruments...",juce::Colours::lightgrey);search.onTextChange=[this]{refresh(true);};
        name.setInputRestrictions(100);name.setTextToShowWhenEmpty("Name for Save As / Rename",juce::Colours::lightgrey);
        back.onClick=[this]{juce::Component::SafePointer<CustomSoundsPanel> safe(this);juce::MessageManager::callAsync([safe]{if(safe)safe->closePanel();});};
        player.onClick=[this]{choose(true);};import.onClick=[this]{choose(false);};refreshButton.onClick=[this]{processor.customSounds.refresh();};folder.onClick=[this]{processor.customSounds.folder().revealToUser();};
        load.onClick=[this]{activate(false);};preview.onClick=[this]{activate(true);};stop.onClick=[this]{processor.stopPreview();};
        editor.onClick=[this]{processor.customSounds.showEditor();};synth.onClick=[this]{processor.presets.restoreDefault();refresh(true);};
        save.onClick=[this]{showResult(processor.customSounds.saveAs(name.getText(),processor.rawSnapshot()));};
        rename.onClick=[this]{showResult(processor.customSounds.rename(selectedId(),name.getText()));};
        remove.onClick=[this]{auto id=selectedId();if(id.isEmpty())return;juce::Component::SafePointer<CustomSoundsPanel> safe(this);
            (void)juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon,"Delete custom preset?","Remove this preset from Custom Sounds? Cached instruments remain available to saved projects.","Delete","Cancel",this,juce::ModalCallbackFunction::create([safe,id](int answer){if(safe&&answer==1)safe->showResult(safe->processor.customSounds.remove(id));}));};
        player.setTooltip("Choose the exported Windows x64 Maize player DLL that belongs to your instrument library. The player is copied privately; the authoring installer is not a player.");
        import.setName("Import MSE files");import.setTooltip("Select multiple files with Ctrl/Shift, or drag up to 512 .mse files here together. Files are copied in one background batch; your current instrument keeps playing.");
        editor.setTooltip("Open the active instrument's original player controls.");save.setTooltip("Save this instrument's player state and the plugin's current output settings as another custom preset.");
        list.setRowHeight(34);list.setMultipleSelectionEnabled(false);processor.customSounds.refresh();refresh(true);startTimerHz(10);
    }
    ~CustomSoundsPanel() override {stopTimer();list.setModel(nullptr);}
    static bool acceptsFiles(const juce::StringArray& paths){
        if(paths.isEmpty()||paths.size()>CustomSounds::maxImportFiles+1)return false;
        int players=0,banks=0;for(const auto& path:paths){if(!juce::File::isAbsolutePath(path))return false;const juce::File file(path);if(file.hasFileExtension("dll"))++players;else if(file.hasFileExtension("mse"))++banks;else return false;}
        return players<=1&&banks<=CustomSounds::maxImportFiles;
    }
    bool isInterestedInFileDrag(const juce::StringArray& paths) override {return acceptsFiles(paths);}
    void filesDropped(const juce::StringArray& paths,int,int) override {
        dragging=false;if(!acceptsFiles(paths)){notice="Drop up to "+juce::String(CustomSounds::maxImportFiles)+" .mse files and at most one matching player DLL.";refresh(true);return;}
        std::vector<juce::File> banks;
        for(const auto& path:paths){const juce::File file(path);if(file.hasFileExtension("dll"))processor.customSounds.configurePlayer(file);else banks.push_back(file);}
        if(!banks.empty())processor.customSounds.importBanks(banks);notice.clear();refresh(true);
    }
    void fileDragEnter(const juce::StringArray& f,int,int) override {dragging=isInterestedInFileDrag(f);repaint();}
    void fileDragExit(const juce::StringArray&) override {dragging=false;repaint();}
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xff111a42));g.fillRoundedRectangle(getLocalBounds().toFloat(),14);
        g.setColour(juce::Colour(0xffc8b5ff));g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1),14,1);
        g.setColour(juce::Colours::white);g.setFont(juce::Font(juce::FontOptions(20,juce::Font::bold)));g.drawText("CUSTOM SOUNDS",20,10,getWidth()-250,30,juce::Justification::centredLeft);
        if(dragging){g.setColour(juce::Colours::violet.withAlpha(.2f));g.fillAll();}
    }
    void resized() override {
        const int w=getWidth(),h=getHeight();back.setBounds(w-200,10,180,30);
        player.setBounds(20,48,185,30);import.setBounds(215,48,145,30);refreshButton.setBounds(370,48,100,30);folder.setBounds(480,48,135,30);playerLabel.setBounds(630,48,w-650,30);
        search.setBounds(20,88,w-40,30);list.setBounds(20,127,w-40,std::max(35,h-263));
        const int y=h-128;load.setBounds(20,y,95,29);preview.setBounds(125,y,115,29);stop.setBounds(250,y,90,29);editor.setBounds(350,y,155,29);synth.setBounds(w-240,y,220,29);
        name.setBounds(20,h-88,w-505,30);save.setBounds(w-475,h-88,140,30);rename.setBounds(w-325,h-88,145,30);remove.setBounds(w-170,h-88,150,30);status.setBounds(20,h-51,w-40,43);
    }
private:
    GbaProcessor& processor;std::function<void()> closePanel;bool inBrowser=false,dragging=false,refreshing=false,pendingPreview=false;juce::String previewId;std::uint64_t seen=~std::uint64_t(0);juce::String notice,shown;
    juce::TextButton back{"BACK / START"},player{"CHOOSE PLAYER DLL"},import{"IMPORT MSE FILES"},refreshButton{"REFRESH"},folder{"OPEN FOLDER"},load{"LOAD"},preview{"A PREVIEW"},stop{"B STOP"},editor{"EDIT PLAYER"},synth{"RETURN TO SYNTH"},save{"SAVE AS"},rename{"RENAME"},remove{"DELETE"};
    juce::TextEditor search,name;juce::ListBox list;juce::Label status,playerLabel;std::vector<CustomSounds::Entry> rows;std::unique_ptr<juce::FileChooser> chooser;
    juce::String selectedId() const {auto row=list.getSelectedRow();return row>=0&&row<int(rows.size())?rows[std::size_t(row)].id:juce::String();}
    void choose(bool dll){chooser=std::make_unique<juce::FileChooser>(dll?"Choose matching exported x64 Maize player":"Import MSE files (Ctrl/Shift selects multiple)",juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),dll?"*.dll":"*.mse",true);juce::Component::SafePointer<CustomSoundsPanel> safe(this);
        chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles|(dll?0:juce::FileBrowserComponent::canSelectMultipleItems),[safe](const juce::FileChooser& f){if(!safe)return;juce::StringArray paths;for(const auto& file:f.getResults())paths.add(file.getFullPathName());safe->filesDropped(paths,0,0);});}
    void showResult(juce::Result r){notice=r.failed()?r.getErrorMessage():juce::String();refresh(true);}
    void activate(bool audition){auto id=selectedId();if(id.isEmpty())return;if(id!=processor.customSounds.view().selected||!processor.customSounds.enabled())processor.customSounds.load(id);if(audition){if(id==processor.customSounds.view().selected&&processor.customSounds.enabled())processor.preview();else{pendingPreview=true;previewId=id;}}notice.clear();refresh(true);}
    void refresh(bool force=false){if(refreshing)return;juce::ScopedValueSetter<bool> updating(refreshing,true);const auto v=processor.customSounds.view();if(force||seen!=processor.customSounds.revision()){auto keep=selectedId();rows.clear();for(const auto& e:v.entries)if((e.name+" "+e.tags).containsIgnoreCase(search.getText().trim()))rows.push_back(e);list.updateContent();list.deselectAllRows();int select=-1;for(std::size_t i=0;i<rows.size();++i)if(rows[i].id==(keep.isEmpty()?v.selected:keep))select=int(i);if(select>=0)list.selectRow(select);seen=processor.customSounds.revision();list.repaint();}
        playerLabel.setText(v.player.isEmpty()?"No player configured":v.player,juce::dontSendNotification);playerLabel.setTooltip(playerLabel.getText());
        status.setText(notice.isNotEmpty()?notice:v.status,juce::dontSendNotification);status.setTooltip(status.getText());
        const bool selected=selectedId().isNotEmpty();load.setEnabled(selected&&!v.loading);preview.setEnabled(selected&&!v.loading);rename.setEnabled(selected&&!v.loading);remove.setEnabled(selected&&!v.loading);editor.setEnabled(v.enabled&&!v.loading);save.setEnabled(v.enabled&&!v.loading);
        const auto id=selectedId();if(shown!=id&&!name.hasKeyboardFocus(false)){shown=id;for(const auto& e:rows)if(e.id==id)name.setText(e.name,false);}
    }
    void timerCallback() override {if(isShowing())refresh();if(pendingPreview){const auto v=processor.customSounds.view();if(!v.loading){pendingPreview=false;if(v.enabled&&v.selected==previewId)processor.preview();}}}
    bool keyPressed(const juce::KeyPress& key) override {if(key==juce::KeyPress::escapeKey){back.triggerClick();return true;}if(key==juce::KeyPress::F5Key){processor.customSounds.refresh();return true;}return false;}
    int getNumRows() override {return int(rows.size());}
    void paintListBoxItem(int row,juce::Graphics& g,int width,int height,bool selected) override {if(row<0||row>=int(rows.size()))return;if(selected){g.setColour(juce::Colour(0xff6450a6));g.fillAll();}g.setColour(juce::Colours::white);g.setFont(juce::Font(juce::FontOptions(14)));g.drawText(rows[std::size_t(row)].name,10,0,width-20,height,juce::Justification::centredLeft);}
    void selectedRowsChanged(int) override {refresh();}
    void listBoxItemDoubleClicked(int,const juce::MouseEvent&) override {activate(false);}
    void returnKeyPressed(int) override {activate(true);}
};
