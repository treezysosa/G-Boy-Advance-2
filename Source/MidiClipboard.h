#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cstring>
#include <cwchar>
#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX 1
#endif
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#endif

namespace gba_ui {
// Windows' registered MIDI clipboard contains an entire Standard MIDI File,
// not a path or a length-prefixed stream. FL Studio exposes it separately from
// its internal Channel Rack note clipboard: Piano Roll, Ctrl+Shift+V.
// Also publish CF_HDROP so Explorer can still paste the persistent .mid file.
// All allocation/file work is on the message thread, never the audio callback.
class MidiClipboard final {
public:
    static bool copy(const juce::File& file,void* nativeWindow){
        constexpr juce::int64 maxBytes=16*1024*1024;
        if(!file.existsAsFile()||file.getSize()<=0||file.getSize()>maxBytes)return false;
        juce::MemoryBlock bytes;
        if(!file.loadFileAsData(bytes)||bytes.getSize()>std::size_t(maxBytes))return false;
        juce::MemoryInputStream input(bytes,false);juce::MidiFile midi;
        if(!midi.readFrom(input)||midi.getNumTracks()==0)return false;
#if JUCE_WINDOWS
        const auto standardFormat=RegisterClipboardFormatW(L"Standard MIDI File");
        if(!standardFormat)return false;
        GlobalBlock standard(bytes.getSize());
        const auto pathText=file.getFullPathName();const auto* path=pathText.toWideCharPointer();
        const auto characters=std::wcslen(path)+2; // Path terminator + list terminator.
        GlobalBlock files(sizeof(DROPFILES)+characters*sizeof(wchar_t));
        if(!standard.put(bytes.getData(),bytes.getSize()))return false;
        auto* drop=static_cast<DROPFILES*>(files.lock());if(!drop)return false;
        drop->pFiles=sizeof(DROPFILES);drop->fWide=TRUE;
        std::memcpy(reinterpret_cast<char*>(drop)+sizeof(DROPFILES),path,(characters-1)*sizeof(wchar_t));files.unlock();
        // Allocate and validate both payloads before replacing the clipboard.
        auto window=static_cast<HWND>(nativeWindow);if(!window)window=GetForegroundWindow();
        if(!OpenClipboard(window))return false;
        const bool ok=EmptyClipboard()!=FALSE&&standard.publish(standardFormat)&&files.publish(CF_HDROP);
        if(ok){
            const auto effectFormat=RegisterClipboardFormatW(L"Preferred DropEffect");
            const DWORD copyEffect=1;GlobalBlock effect(sizeof(copyEffect));
            if(effectFormat&&effect.put(&copyEffect,sizeof(copyEffect)))effect.publish(effectFormat);
        }else EmptyClipboard(); // Never report a partial transfer as a successful copy.
        CloseClipboard();return ok;
#else
        juce::ignoreUnused(nativeWindow);
        juce::SystemClipboard::copyTextToClipboard(file.getFullPathName());return true;
#endif
    }
private:
#if JUCE_WINDOWS
    class GlobalBlock final {
    public:
        explicit GlobalBlock(std::size_t size):handle(GlobalAlloc(GMEM_MOVEABLE|GMEM_ZEROINIT,size)){}
        ~GlobalBlock(){if(handle)GlobalFree(handle);}
        void* lock(){return handle?GlobalLock(handle):nullptr;}
        void unlock(){GlobalUnlock(handle);}
        bool put(const void* data,std::size_t size){auto* target=lock();if(!target)return false;std::memcpy(target,data,size);unlock();return true;}
        bool publish(UINT format){if(!SetClipboardData(format,handle))return false;handle=nullptr;return true;}
    private:HGLOBAL handle=nullptr;
        JUCE_DECLARE_NON_COPYABLE(GlobalBlock)
    };
#endif
};
}
