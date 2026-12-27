#pragma once
#include "PluginProcessor.h"

// Existing-note editor. The cached grid is independent of the playhead; dragging
// previews one note and commits one history entry on mouse-up.
class MidiNoteEditor final : public juce::Component {
public:
    explicit MidiNoteEditor(GbaProcessor& p):processor(p){setName("Loop melody preview");setWantsKeyboardFocus(true);}
    std::function<void()> changed;std::function<void(juce::String)> message;
    std::function<void(std::optional<gba::loops::Note>)> selectionChanged;
    int snapTicks=240;
    std::optional<gba::loops::Note> selectedNote() const {auto s=material();return selected>=0&&std::size_t(selected)<s.notes.size()?std::optional<gba::loops::Note>(s.notes[std::size_t(selected)]):std::nullopt;}
    void synchronize(){auto s=material();const auto next=token(s);if(next!=observed){if(selected>=0){selected=-1;for(std::size_t i=0;i<s.notes.size();++i)if(equal(s.notes[i],selectedValue)){selected=int(i);break;}}dragging=false;observed=next;cache={};if(selectionChanged)selectionChanged(selectedNote());}repaint();}
    void updateSelected(gba::loops::Note note){if(selected<0)return;const auto revision=processor.loopPlayer.changeRevision();if(token(material())!=observed){synchronize();return;}const auto result=processor.editLoopNote(std::size_t(selected),note,revision);if(result.wasOk()){selectedValue=note;synchronize();if(changed)changed();}else if(message)message(result.getErrorMessage());}
    void deleteSelected(){if(selected<0)return;const auto revision=processor.loopPlayer.changeRevision();if(token(material())!=observed){synchronize();return;}auto result=processor.deleteLoopNote(std::size_t(selected),revision);if(result.wasOk()){selected=-1;cache={};synchronize();if(selectionChanged)selectionChanged({});if(changed)changed();}else if(message)message(result.getErrorMessage());}
    void paint(juce::Graphics& g) override {
        auto s=material();const auto currentToken=token(s);if(currentToken!=observed)synchronize();
        if(!cache.isValid()||cache.getWidth()!=getWidth()||cache.getHeight()!=getHeight())buildCache(s);
        g.drawImageAt(cache,0,0);if(selected>=0&&std::size_t(selected)<s.notes.size()){const auto n=dragging?preview:s.notes[std::size_t(selected)];for(int at=0;at<s.end;at+=s.period){const auto rect=rectangle(n,at,s);if(!rect.isEmpty()){g.setColour(juce::Colours::white);g.fillRoundedRectangle(rect,1);}}}
        if(processor.loopPlayer.playing()){g.setColour(juce::Colours::white.withAlpha(.8f));const float x=getWidth()*processor.loopPlayer.position()*gba::loops::ticksPerBeat/float(s.end);g.drawVerticalLine(int(x),0,float(getHeight()));}
    }
    void resized() override {cache={};}
    void lookAndFeelChanged() override {cache={};repaint();}
    void mouseDown(const juce::MouseEvent& event) override {
        grabKeyboardFocus();auto s=material();selected=-1;selectedRepeat=0;
        for(int at=((s.end-1)/s.period)*s.period;at>=0&&selected<0;at-=s.period)for(int i=int(s.notes.size())-1;i>=0;--i){const auto r=rectangle(s.notes[std::size_t(i)],at,s).expanded(1,2);if(r.contains(event.position)){selected=i;selectedRepeat=at;break;}}
        dragging=false;cache={};if(selected>=0){original=preview=selectedValue=s.notes[std::size_t(selected)];start=event.position;expected=processor.loopPlayer.changeRevision();const auto r=rectangle(original,selectedRepeat,s);resizing=r.getWidth()>=12&&event.position.x>=r.getRight()-6;}
        if(selectionChanged)selectionChanged(selectedNote());repaint();
    }
    void mouseDrag(const juce::MouseEvent& event) override {
        if(selected<0||processor.loopPlayer.changeRevision()!=expected)return;auto s=material();preview=original;
        int delta=int(std::llround(double(event.position.x-start.x)*s.end/std::max(1,getWidth())));if(snapTicks>0)delta=int(std::llround(double(delta)/snapTicks))*snapTicks;
        if(resizing)preview.duration=std::clamp(original.duration+delta,1,s.length-original.tick);
        else {preview.tick=std::clamp(original.tick+delta,0,s.length-original.duration);const int keyDelta=int(std::llround(double(start.y-event.position.y)*s.pitchSpan/std::max(1,getHeight())));preview.key=std::uint8_t(std::clamp(int(original.key)+keyDelta,0,127));}
        dragging=event.getDistanceFromDragStart()>2;repaint();
    }
    void mouseUp(const juce::MouseEvent&) override {if(!dragging)return;dragging=false;auto result=processor.editLoopNote(std::size_t(selected),preview,expected);if(result.wasOk()){selectedValue=preview;synchronize();if(changed)changed();}else {synchronize();if(message)message(result.getErrorMessage());}repaint();}
    bool keyPressed(const juce::KeyPress& key) override {
        const auto mods=key.getModifiers();if(mods.isCommandDown()&&(key.getKeyCode()=='Z'||key.getKeyCode()=='z'||key.getKeyCode()=='Y'||key.getKeyCode()=='y')){auto result=processor.undoLoopMidi((key.getKeyCode()=='Y'||key.getKeyCode()=='y')||mods.isShiftDown());synchronize();if(changed)changed();if(result.failed()&&message)message(result.getErrorMessage());return true;}
        if(key==juce::KeyPress::deleteKey||key==juce::KeyPress::backspaceKey){deleteSelected();return true;}
        auto note=selectedNote();if(note&&(key==juce::KeyPress::upKey||key==juce::KeyPress::downKey)){note->key=std::uint8_t(std::clamp(int(note->key)+(key==juce::KeyPress::upKey?1:-1),0,127));updateSelected(*note);return true;}
        return false;
    }
    juce::Rectangle<float> noteBounds(int index) const {auto s=material();return index>=0&&std::size_t(index)<s.notes.size()?rectangle(s.notes[std::size_t(index)],0,s):juce::Rectangle<float>();}
private:
    struct Material {std::shared_ptr<const gba::loops::EditableSequence> owner;std::span<const gba::loops::Note> notes;int root=0,end=0,period=0,length=0,bar=3840,bottom=44,pitchSpan=44,transpose=0;std::uint64_t serial=0;int clip=0;};
    GbaProcessor& processor;juce::Image cache;int selected=-1,selectedRepeat=0;gba::loops::Note selectedValue{},original{},preview{};juce::Point<float> start;bool dragging=false,resizing=false;std::uint64_t expected=0,observed=~std::uint64_t(0);
    static bool equal(const gba::loops::Note& a,const gba::loops::Note& b){return a.tick==b.tick&&a.duration==b.duration&&a.key==b.key&&a.velocity==b.velocity;}
    Material material() const {
        const auto r=processor.loopPlayer.recipe();const auto& c=gba::loops::clips[std::size_t(r.clip)];Material s;s.clip=r.clip;s.root=r.root;s.owner=r.imported?processor.loopPlayer.customSnapshot():nullptr;s.notes=s.owner?std::span<const gba::loops::Note>(s.owner->notes):c.notes;s.serial=s.owner?s.owner->serial:0;s.bar=s.owner?s.owner->barTicks():3840;s.length=s.owner?s.owner->lengthTicks:30720;s.end=r.bars*s.bar;s.period=std::max(1,std::min(s.end,s.length));s.transpose=(r.root-(s.owner?s.owner->root:c.root)+12)%12;if(s.transpose>6)s.transpose-=12;
        if(!s.notes.empty()){int low=127,high=0;for(const auto& n:s.notes){low=std::min(low,int(n.key)+s.transpose);high=std::max(high,int(n.key)+s.transpose);}s.bottom=low-4;s.pitchSpan=std::max(24,high-low+8);}return s;
    }
    static std::uint64_t token(const Material& s){return s.serial*1099511628211ULL+std::uint64_t(s.clip+1)*16381+std::uint64_t(s.root)*137+std::uint64_t(s.end)*17;}
    juce::Rectangle<float> rectangle(const gba::loops::Note& n,int repeat,const Material& s) const {
        if(n.tick>=s.period||repeat+n.tick>=s.end)return {};const int duration=std::min({n.duration,s.period-n.tick,s.end-repeat-n.tick});if(duration<=0)return {};
        const float w=float(getWidth()),h=float(getHeight());return {w*float(repeat+n.tick)/float(s.end),h-h*float(int(n.key)+s.transpose-s.bottom)/float(s.pitchSpan),std::max(3.f,w*float(duration)/float(s.end)),std::max(3.f,h/float(s.pitchSpan)*.7f)};
    }
    void buildCache(const Material& s){
        if(getWidth()<=0||getHeight()<=0)return;cache=juce::Image(juce::Image::ARGB,getWidth(),getHeight(),true);juce::Graphics g(cache);g.fillAll(juce::Colour(0xff080c25));
        for(int at=0;at<=s.end;at+=s.bar){g.setColour(juce::Colours::white.withAlpha(at%(s.bar*4)==0?.22f:.09f));g.drawVerticalLine(int(float(at)*getWidth()/s.end),0,float(getHeight()));}
        const auto accent=getLookAndFeel().findColour(juce::Slider::thumbColourId).brighter(.7f);g.setColour(accent);
        for(int at=0;at<s.end;at+=s.period)for(std::size_t i=0;i<s.notes.size();++i)if(int(i)!=selected){const auto r=rectangle(s.notes[i],at,s);if(!r.isEmpty())g.fillRoundedRectangle(r,1);}
        if(s.notes.empty()){g.setColour(juce::Colours::white.withAlpha(.65f));g.drawText("Empty loop - Undo restores deleted notes",getLocalBounds(),juce::Justification::centred);}
        g.setColour(accent);g.drawRect(getLocalBounds());
    }
};
