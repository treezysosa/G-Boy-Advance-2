#pragma once
#include "PluginProcessor.h"

// UI-only MIDI editing. Gestures preview locally and publish one immutable
// region/history entry on mouse-up. Scroll/zoom never changes note data.
class MidiNoteEditor final : public juce::Component,public juce::FileDragAndDropTarget,private juce::ScrollBar::Listener {
public:
    enum class Tool {select,draw,erase};
    explicit MidiNoteEditor(GbaProcessor& p):processor(p){
        setName("Loop melody preview");setWantsKeyboardFocus(true);
        addAndMakeVisible(horizontal);addAndMakeVisible(vertical);horizontal.addListener(this);vertical.addListener(this);
        horizontal.setName("Piano roll time scroll");vertical.setName("Piano roll pitch scroll");horizontal.setAutoHide(false);vertical.setAutoHide(false);
    }
    ~MidiNoteEditor() override {stopAudition();horizontal.removeListener(this);vertical.removeListener(this);}
    std::function<void()> changed,viewChanged;
    std::function<void(juce::String)> message;
    std::function<void(std::optional<gba::loops::Note>)> selectionChanged;
    std::function<void(const juce::File&)> midiDropped;
    int snapTicks=240,drawLengthTicks=960;
    void setTool(Tool value){cancelGesture();tool=value;repaint();}
    Tool getTool() const noexcept{return tool;}
    std::optional<gba::loops::Note> selectedNote() const {return selected>=0&&std::size_t(selected)<data.notes.size()?std::optional<gba::loops::Note>(data.notes[std::size_t(selected)]):std::nullopt;}
    int regionLengthTicks() const noexcept{return data.lengthTicks;}
    double timeZoom() const noexcept{return zoom;}
    int visiblePitchCount() const noexcept{return rows;}
    double visibleTimeStart() const noexcept{return startTick;}
    double visibleTimeTicks() const noexcept{return std::min(double(data.lengthTicks),std::max(120.0,double(data.lengthTicks)/zoom));}
    int lowestVisiblePitch() const noexcept{return lowPitch;}
    juce::Rectangle<float> gridBounds() const {return {40,20,float(std::max(1,getWidth()-54)),float(std::max(1,getHeight()-34))};}
    juce::Point<float> pointForNote(int tick,int key) const {const auto g=gridBounds();return {g.getX()+float((tick-startTick)/visibleTimeTicks())*g.getWidth(),g.getBottom()-(float(key-lowPitch)+.5f)*g.getHeight()/float(rows)};}
    juce::Rectangle<float> noteBounds(int index) const {return index>=0&&std::size_t(index)<data.notes.size()?rectangle(data.notes[std::size_t(index)]).getIntersection(gridBounds()):juce::Rectangle<float>();}
    void synchronize(){
        const auto current=processor.loopPlayer.changeRevision();if(current==observed&&initialized)return;
        gba::loops::EditableSequence next;std::uint64_t revision=current;const auto result=processor.editableLoopSnapshot(next,revision);
        cancelGesture();error=result.failed()?result.getErrorMessage():juce::String();editable=result.wasOk();
        if(editable)data=std::move(next);else data.notes.clear();
        selected=-1;if(editable&&hasSelection)for(std::size_t i=0;i<data.notes.size();++i)if(equal(data.notes[i],selectedValue)){selected=int(i);break;}
        hasSelection=selected>=0;observed=revision;
        if(!initialized){initialized=true;fitParameters();}else clampView();
        cache={};updateScrollBars();if(selectionChanged)selectionChanged(selectedNote());repaint();
    }
    void fitToNotes(){synchronize();fitParameters();refreshView();}
    void zoomTime(bool in,double anchor=.5){synchronize();anchor=std::clamp(anchor,0.0,1.0);const double at=startTick+anchor*visibleTimeTicks();zoom=std::clamp(zoom*(in?2.0:.5),1.0,64.0);startTick=at-anchor*visibleTimeTicks();clampView();refreshView();}
    void zoomPitch(bool in){synchronize();const int centre=lowPitch+rows/2;rows=std::clamp(in?rows/2:rows*2,12,128);lowPitch=centre-rows/2;clampView();refreshView();}
    void updateSelected(gba::loops::Note note){synchronize();if(selected<0||!editable)return;auto notes=data.notes;notes[std::size_t(selected)]=note;selectedValue=note;hasSelection=true;commit(std::move(notes),observed);}
    void deleteSelected(){synchronize();if(selected<0||!editable)return;auto notes=data.notes;notes.erase(notes.begin()+selected);selected=-1;hasSelection=false;commit(std::move(notes),observed);}
    void resized() override {const auto g=gridBounds();horizontal.setBounds(int(g.getX()),getHeight()-13,int(g.getWidth()),13);vertical.setBounds(getWidth()-13,int(g.getY()),13,int(g.getHeight()));cache={};updateScrollBars();}
    void lookAndFeelChanged() override {cache={};repaint();}
    void paint(juce::Graphics& g) override {
        synchronize();if(getWidth()<=0||getHeight()<=0)return;if(!cache.isValid())buildCache();g.drawImageAt(cache,0,0);
        const auto grid=gridBounds();
        {juce::Graphics::ScopedSaveState state(g);g.reduceClipRegion(grid.toNearestInt());
            if(selected>=0&&std::size_t(selected)<data.notes.size()&&gesture!=Gesture::erase)drawNote(g,(gesture==Gesture::move||gesture==Gesture::resize)?preview:data.notes[std::size_t(selected)],true);
            if(gesture==Gesture::draw)drawNote(g,preview,true);
            if(processor.loopPlayer.playing()){const auto tick=processor.loopPlayer.position()*gba::loops::ticksPerBeat;const float x=grid.getX()+float((tick-startTick)/visibleTimeTicks())*grid.getWidth();g.setColour(juce::Colours::white.withAlpha(.85f));g.drawVerticalLine(int(x),grid.getY(),grid.getBottom());}
        }
        if(!editable||data.notes.empty()){g.setColour(juce::Colours::white.withAlpha(.65f));g.setFont(juce::Font(juce::FontOptions(12)));g.drawFittedText(editable?"Draw notes here, or drop a .mid / .midi file":error,grid.toNearestInt().reduced(12),juce::Justification::centred,3);}
        if(midiDragging){g.setColour(juce::Colours::black.withAlpha(.75f));g.fillRect(grid);g.setColour(juce::Colours::white);g.drawRoundedRectangle(grid.reduced(2),4,2);g.setFont(juce::Font(juce::FontOptions(20,juce::Font::bold)));g.drawFittedText("DROP MIDI INTO PIANO ROLL",grid.toNearestInt().reduced(12),juce::Justification::centred,2);}
    }
    void mouseDown(const juce::MouseEvent& event) override {
        grabKeyboardFocus();synchronize();cancelGesture();if(!editable){if(message)message(error);return;}const auto grid=gridBounds();
        if(event.position.x<grid.getX()&&event.position.y>=grid.getY()&&event.position.y<grid.getBottom()){audition=keyAt(event.position.y);processor.keyboard.noteOn(1,audition,.75f);return;}
        if(!grid.contains(event.position))return;
        expected=observed;start=lastErase=event.position;dragged=false;const int hit=hitNote(event.position);
        if(event.mods.isRightButtonDown()||tool==Tool::erase){selected=-1;hasSelection=false;erased.assign(data.notes.size(),false);gesture=Gesture::erase;eraseAlong(event.position,event.position);}
        else if(hit>=0){selected=hit;hasSelection=true;original=preview=selectedValue=data.notes[std::size_t(hit)];const auto r=rectangle(original);gesture=r.getWidth()>=12&&event.position.x>=r.getRight()-6?Gesture::resize:Gesture::move;}
        else {selected=-1;hasSelection=false;if(tool==Tool::draw){preview={snappedTick(tickAt(event.position.x)),1,std::uint8_t(keyAt(event.position.y)),100};preview.duration=std::clamp(drawLengthTicks,1,data.lengthTicks-preview.tick);original=preview;gesture=Gesture::draw;}}
        cache={};if(selectionChanged)selectionChanged(selectedNote());repaint();
    }
    void mouseDrag(const juce::MouseEvent& event) override {
        if(gesture==Gesture::none)return;if(processor.loopPlayer.changeRevision()!=expected){synchronize();return;}const auto g=gridBounds();
        dragged=event.getDistanceFromDragStart()>2;
        if(gesture==Gesture::erase){eraseAlong(lastErase,event.position);lastErase=event.position;return;}
        if(!dragged)return;
        if(gesture==Gesture::draw){if(std::abs(event.position.x-start.x)>2){const int at=snappedTick(tickAt(event.position.x));preview.tick=std::min(original.tick,at);preview.duration=std::clamp(std::max(snapTicks>0?snapTicks:1,std::abs(at-original.tick)),1,data.lengthTicks-preview.tick);}}
        else {int delta=int(std::llround(double(event.position.x-start.x)*visibleTimeTicks()/g.getWidth()));if(snapTicks>0)delta=int(std::llround(double(delta)/snapTicks))*snapTicks;preview=original;
            if(gesture==Gesture::resize)preview.duration=std::clamp(original.duration+delta,1,data.lengthTicks-original.tick);
            else {preview.tick=std::clamp(original.tick+delta,0,data.lengthTicks-original.duration);const int pitch=int(std::llround(double(start.y-event.position.y)*rows/g.getHeight()));preview.key=std::uint8_t(std::clamp(int(original.key)+pitch,0,127));}
        }repaint();
    }
    void mouseUp(const juce::MouseEvent&) override {
        stopAudition();if(gesture==Gesture::none)return;const auto action=gesture;gesture=Gesture::none;
        if(action==Gesture::erase){auto notes=data.notes;std::size_t index=0;std::erase_if(notes,[&](const auto&){return erased[index++];});if(notes.size()!=data.notes.size())commit(std::move(notes),expected);erased.clear();cache={};repaint();return;}
        if(action==Gesture::draw){auto notes=data.notes;notes.push_back(preview);selectedValue=preview;hasSelection=true;commit(std::move(notes),expected);}
        else if(dragged&&selected>=0){auto notes=data.notes;notes[std::size_t(selected)]=preview;selectedValue=preview;hasSelection=true;commit(std::move(notes),expected);}
        else {cache={};repaint();}
    }
    void mouseDoubleClick(const juce::MouseEvent& event) override {
        if(tool!=Tool::select||event.mods.isRightButtonDown()||!gridBounds().contains(event.position))return;synchronize();if(!editable||hitNote(event.position)>=0)return;
        gba::loops::Note note{snappedTick(tickAt(event.position.x)),1,std::uint8_t(keyAt(event.position.y)),100};note.duration=std::clamp(drawLengthTicks,1,data.lengthTicks-note.tick);auto notes=data.notes;notes.push_back(note);selectedValue=note;hasSelection=true;commit(std::move(notes),observed);
    }
    void mouseWheelMove(const juce::MouseEvent& event,const juce::MouseWheelDetails& wheel) override {
        synchronize();const auto grid=gridBounds();
        if(event.mods.isCommandDown()||event.mods.isCtrlDown()){zoomTime(wheel.deltaY>0,std::clamp(double(event.position.x-grid.getX())/grid.getWidth(),0.0,1.0));return;}
        if(event.mods.isShiftDown()||std::abs(wheel.deltaX)>std::abs(wheel.deltaY)){startTick-=double(event.mods.isShiftDown()?wheel.deltaY:wheel.deltaX)*visibleTimeTicks()*.4;}
        else lowPitch+=int(std::llround(wheel.deltaY*12));
        clampView();refreshView();
    }
    bool keyPressed(const juce::KeyPress& key) override {
        const auto mods=key.getModifiers();if(mods.isCommandDown()&&(key.getKeyCode()=='Z'||key.getKeyCode()=='z'||key.getKeyCode()=='Y'||key.getKeyCode()=='y')){auto result=processor.undoLoopMidi((key.getKeyCode()=='Y'||key.getKeyCode()=='y')||mods.isShiftDown());synchronize();if(changed)changed();if(result.failed()&&message)message(result.getErrorMessage());return true;}
        if(key==juce::KeyPress::deleteKey||key==juce::KeyPress::backspaceKey){deleteSelected();return true;}
        auto note=selectedNote();if(note&&(key==juce::KeyPress::upKey||key==juce::KeyPress::downKey)){note->key=std::uint8_t(std::clamp(int(note->key)+(key==juce::KeyPress::upKey?1:-1),0,127));updateSelected(*note);return true;}return false;
    }
    bool isInterestedInFileDrag(const juce::StringArray& files) override {return files.size()==1&&juce::File::isAbsolutePath(files[0])&&juce::File(files[0]).hasFileExtension("mid;midi");}
    void fileDragEnter(const juce::StringArray& files,int,int) override {midiDragging=isInterestedInFileDrag(files);repaint();}
    void fileDragExit(const juce::StringArray&) override {midiDragging=false;repaint();}
    void filesDropped(const juce::StringArray& files,int,int) override {
        midiDragging=false;cancelGesture();if(isInterestedInFileDrag(files)){const juce::File file(files[0]);if(midiDropped)midiDropped(file);else {const auto result=processor.importLoopMidi(file);if(result.wasOk())fitToNotes();else if(message)message(result.getErrorMessage());}synchronize();}repaint();
    }
private:
    enum class Gesture {none,move,resize,draw,erase};
    GbaProcessor& processor;gba::loops::EditableSequence data;juce::Image cache;juce::ScrollBar horizontal{false},vertical{true};
    Tool tool=Tool::draw;Gesture gesture=Gesture::none;int selected=-1,audition=-1,lowPitch=48,rows=36;double zoom=1,startTick=0;
    gba::loops::Note selectedValue{},original{},preview{};juce::Point<float> start,lastErase;std::vector<bool> erased;
    bool initialized=false,editable=true,hasSelection=false,dragged=false,midiDragging=false;std::uint64_t expected=0,observed=~std::uint64_t(0);juce::String error;
    static bool equal(const gba::loops::Note& a,const gba::loops::Note& b){return a.tick==b.tick&&a.duration==b.duration&&a.key==b.key&&a.velocity==b.velocity;}
    void stopAudition(){if(audition>=0){processor.keyboard.noteOff(1,audition,0);audition=-1;}}
    void cancelGesture(){stopAudition();gesture=Gesture::none;dragged=false;erased.clear();cache={};}
    void clampView(){rows=std::clamp(rows,12,128);lowPitch=std::clamp(lowPitch,0,128-rows);startTick=std::clamp(startTick,0.0,std::max(0.0,double(data.lengthTicks)-visibleTimeTicks()));}
    void fitParameters(){zoom=1;startTick=0;int low=48,high=84;if(!data.notes.empty()){low=127;high=0;for(const auto& n:data.notes){low=std::min(low,int(n.key));high=std::max(high,int(n.key));}}rows=std::clamp(high-low+7,24,128);lowPitch=(low+high)/2-rows/2;clampView();}
    void refreshView(){cache={};updateScrollBars();repaint();if(viewChanged)viewChanged();}
    void updateScrollBars(){horizontal.setRangeLimits(0,std::max(1,data.lengthTicks),juce::dontSendNotification);horizontal.setCurrentRange(startTick,visibleTimeTicks(),juce::dontSendNotification);horizontal.setSingleStepSize(std::max(1,snapTicks));vertical.setRangeLimits(0,128,juce::dontSendNotification);vertical.setCurrentRange(128-lowPitch-rows,rows,juce::dontSendNotification);vertical.setSingleStepSize(1);}
    void scrollBarMoved(juce::ScrollBar* bar,double value) override {if(bar==&horizontal)startTick=value;else lowPitch=128-rows-int(std::llround(value));clampView();cache={};repaint();}
    int tickAt(float x) const {const auto g=gridBounds();return std::clamp(int(std::llround(startTick+double(x-g.getX())*visibleTimeTicks()/g.getWidth())),0,std::max(0,data.lengthTicks-1));}
    int snappedTick(int tick) const {if(snapTicks>0)tick=(tick/snapTicks)*snapTicks;return std::clamp(tick,0,std::max(0,data.lengthTicks-1));}
    int keyAt(float y) const {const auto g=gridBounds();return std::clamp(lowPitch+int(std::floor((g.getBottom()-y)*rows/g.getHeight())),0,127);}
    juce::Rectangle<float> rectangle(const gba::loops::Note& note) const {const auto g=gridBounds();return {g.getX()+float((note.tick-startTick)/visibleTimeTicks())*g.getWidth(),g.getBottom()-float(int(note.key)-lowPitch+1)*g.getHeight()/float(rows)+1,std::max(3.f,float(note.duration/visibleTimeTicks())*g.getWidth()),std::max(2.f,g.getHeight()/float(rows)-2)};}
    int hitNote(juce::Point<float> point) const {for(int i=int(data.notes.size())-1;i>=0;--i)if(rectangle(data.notes[std::size_t(i)]).expanded(1,1).contains(point))return i;return -1;}
    void eraseAlong(juce::Point<float> a,juce::Point<float> b){bool any=false;const juce::Line<float> line(a,b);for(std::size_t i=0;i<data.notes.size();++i)if(!erased[i]){const auto r=rectangle(data.notes[i]).getIntersection(gridBounds());if(!r.isEmpty()&&(r.contains(b)||r.intersects(line))){erased[i]=true;any=true;}}if(any){cache={};repaint();}}
    void commit(std::vector<gba::loops::Note> notes,std::uint64_t revision){const auto result=processor.replaceLoopNotes(std::move(notes),revision);synchronize();if(result.wasOk()){if(changed)changed();}else if(message)message(result.getErrorMessage());cache={};repaint();}
    void drawNote(juce::Graphics& g,const gba::loops::Note& n,bool selection){const auto r=rectangle(n);if(!r.intersects(gridBounds()))return;g.setColour(selection?juce::Colours::white:getLookAndFeel().findColour(juce::Slider::thumbColourId).brighter(.7f));g.fillRoundedRectangle(r,2);if(r.getWidth()>32&&r.getHeight()>9){g.setColour(juce::Colours::black.withAlpha(.8f));g.setFont(juce::Font(juce::FontOptions(9)));g.drawText(juce::MidiMessage::getMidiNoteName(n.key,true,true,4),r.reduced(2,0),juce::Justification::centredLeft);}}
    void buildCache(){
        cache=juce::Image(juce::Image::ARGB,getWidth(),getHeight(),true);juce::Graphics g(cache);g.fillAll(juce::Colour(0xff080c25));const auto grid=gridBounds();const float row=grid.getHeight()/float(rows);
        for(int pitch=lowPitch;pitch<lowPitch+rows;++pitch){const int pc=pitch%12;const bool black=pc==1||pc==3||pc==6||pc==8||pc==10;const float y=grid.getBottom()-float(pitch-lowPitch+1)*row;g.setColour(juce::Colours::white.withAlpha(black?.02f:.055f));g.fillRect(grid.getX(),y,grid.getWidth(),row);g.setColour(juce::Colours::white.withAlpha(pc==0?.22f:.055f));g.drawHorizontalLine(int(y),grid.getX(),grid.getRight());g.setColour(black?juce::Colour(0xff16192a):juce::Colour(0xff353849));g.fillRect(0.f,y,38.f,row);if(row>=9||pc==0){g.setColour(juce::Colours::white.withAlpha(.8f));g.setFont(juce::Font(juce::FontOptions(std::max(6.f,std::min(10.f,row-1)))));g.drawText(juce::MidiMessage::getMidiNoteName(pitch,true,true,4),juce::Rectangle<float>(1,y,35,row),juce::Justification::centred);}}
        const int bar=data.barTicks();int step=snapTicks>0?snapTicks:gba::loops::ticksPerBeat;if(step/visibleTimeTicks()*grid.getWidth()<7)step=gba::loops::ticksPerBeat;if(step/visibleTimeTicks()*grid.getWidth()<7)step=bar;
        for(int tick=int(startTick/step)*step;tick<=std::min(double(data.lengthTicks),startTick+visibleTimeTicks())+step;tick+=step){const float x=grid.getX()+float((tick-startTick)/visibleTimeTicks())*grid.getWidth();if(x<grid.getX()||x>grid.getRight())continue;g.setColour(juce::Colours::white.withAlpha(tick%bar==0?.25f:.08f));g.drawVerticalLine(int(x),grid.getY(),grid.getBottom());}
        for(int tick=int(startTick/bar)*bar;tick<=std::min(double(data.lengthTicks),startTick+visibleTimeTicks());tick+=bar){const float x=grid.getX()+float((tick-startTick)/visibleTimeTicks())*grid.getWidth();if(x<grid.getX())continue;g.setColour(juce::Colours::white.withAlpha(.8f));g.setFont(juce::Font(juce::FontOptions(10)));g.drawText(juce::String(tick/bar+1),int(x)+3,1,40,17,juce::Justification::centredLeft);}
        {juce::Graphics::ScopedSaveState state(g);g.reduceClipRegion(grid.toNearestInt());for(std::size_t i=0;i<data.notes.size();++i)if(int(i)!=selected&&!(gesture==Gesture::erase&&i<erased.size()&&erased[i]))drawNote(g,data.notes[i],false);}
        g.setColour(juce::Colours::white.withAlpha(.25f));g.drawRect(grid);
    }
};
