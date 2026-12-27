#pragma once
#include "EditableSequence.h"

namespace gba::loops {
// Bounded non-audio history. Generated regions retain their playback key/length.
class EditHistory {
public:
    static constexpr std::size_t limit=32;
    bool canUndo() const noexcept{return !past.empty();}
    bool canRedo() const noexcept{return !future.empty();}
    void clear(){past.clear();future.clear();}
    void remember(const EditableSequence& source,int root=0,int bars=8){push(past,source,root,bars);future.clear();}
    bool undo(const EditableSequence& current,EditableSequence& result){int root=0,bars=8;return undo(current,0,8,result,root,bars);}
    bool redo(const EditableSequence& current,EditableSequence& result){int root=0,bars=8;return redo(current,0,8,result,root,bars);}
    bool undo(const EditableSequence& current,int root,int bars,EditableSequence& result,int& restoredRoot,int& restoredBars){return transfer(past,future,current,root,bars,result,restoredRoot,restoredBars);}
    bool redo(const EditableSequence& current,int root,int bars,EditableSequence& result,int& restoredRoot,int& restoredBars){return transfer(future,past,current,root,bars,result,restoredRoot,restoredBars);}
private:
    struct Entry {EditableSequence source;int root,bars;};std::vector<Entry> past,future;
    static void push(std::vector<Entry>& stack,const EditableSequence& source,int root,int bars){auto value=source;std::vector<SourceEvent>().swap(value.events);value.serial=0;if(stack.size()==limit)stack.erase(stack.begin());stack.push_back({std::move(value),root,bars});}
    static bool transfer(std::vector<Entry>& from,std::vector<Entry>& to,const EditableSequence& current,int root,int bars,EditableSequence& result,int& restoredRoot,int& restoredBars){if(from.empty())return false;push(to,current,root,bars);auto entry=std::move(from.back());from.pop_back();result=std::move(entry.source);restoredRoot=entry.root;restoredBars=entry.bars;return result.finish();}
};
}
