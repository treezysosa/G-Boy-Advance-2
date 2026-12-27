#pragma once
#include "EditableSequence.h"

namespace gba::loops {
// Non-audio, bounded history for note edits. Factory data remains immutable.
class EditHistory {
public:
    static constexpr std::size_t limit=32;
    bool canUndo() const noexcept{return !past.empty();}
    bool canRedo() const noexcept{return !future.empty();}
    void clear(){past.clear();future.clear();}
    void remember(const EditableSequence& source){push(past,source);future.clear();}
    bool undo(const EditableSequence& current,EditableSequence& result){if(past.empty())return false;push(future,current);result=std::move(past.back());past.pop_back();return result.finish();}
    bool redo(const EditableSequence& current,EditableSequence& result){if(future.empty())return false;push(past,current);result=std::move(future.back());future.pop_back();return result.finish();}
private:
    std::vector<EditableSequence> past,future;
    static void push(std::vector<EditableSequence>& stack,const EditableSequence& source){auto value=source;std::vector<SourceEvent>().swap(value.events);value.serial=0;if(stack.size()==limit)stack.erase(stack.begin());stack.push_back(std::move(value));}
};
}
