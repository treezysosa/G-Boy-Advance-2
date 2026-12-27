#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "LoopMidi.h"
#include "dsp/SynthEngine.h"
#include "dsp/SoundFont.h"
#include <mutex>
#include <optional>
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

// Render an existing MIDI performance with the chosen instrument on a worker.
// Persistent files are intentional: DAW projects may reference dragged WAVs.
class LoopExport final : private juce::Thread {
public:
    struct Job {gba::loops::EditableSequence source;gba::loops::Player::Recipe recipe;gba::Settings settings;juce::var soundFont;double tempo=120,rate=48000;};
    struct View {juce::File wav,midi;juce::String status;bool busy=false,ready=false;std::uint64_t signature=0;};
    explicit LoopExport(juce::File root):Thread("GBA2 loop export"),folder(root.getChildFile("Loop Exports")){startThread(juce::Thread::Priority::low);}
    ~LoopExport() override {signalThreadShouldExit();++generation;notify();stopThread(-1);}
    View view() const {std::lock_guard lock(mutex);return summary;}
    juce::File exportFolder() const {return folder;}
    void request(Job job,std::uint64_t signature){std::lock_guard lock(mutex);if(summary.signature==signature&&(summary.busy||summary.ready))return;const auto id=++generation;pending=Pending{std::move(job),id};summary={{},{},"Preparing WAV and MIDI...",true,false,signature};notify();}
    bool waitUntilReady(int milliseconds){const auto end=juce::Time::getMillisecondCounterHiRes()+milliseconds;while(juce::Time::getMillisecondCounterHiRes()<end){auto s=view();if(!s.busy)return s.ready;juce::Thread::sleep(1);}return false;}
    static bool copyMidiFile(const juce::File& file,void* nativeWindow){
        if(!file.existsAsFile())return false;
#if JUCE_WINDOWS
        const auto pathText=file.getFullPathName();const auto path=pathText.toWideCharPointer();const auto characters=std::wcslen(path)+2;
        HGLOBAL memory=GlobalAlloc(GMEM_MOVEABLE|GMEM_ZEROINIT,sizeof(DROPFILES)+characters*sizeof(wchar_t));if(!memory)return false;
        auto* drop=static_cast<DROPFILES*>(GlobalLock(memory));if(!drop){GlobalFree(memory);return false;}drop->pFiles=sizeof(DROPFILES);drop->fWide=TRUE;std::memcpy(reinterpret_cast<char*>(drop)+sizeof(DROPFILES),path,(characters-1)*sizeof(wchar_t));GlobalUnlock(memory);
        HWND window=static_cast<HWND>(nativeWindow);if(!window)window=GetForegroundWindow();if(!OpenClipboard(window)){GlobalFree(memory);return false;}EmptyClipboard();const bool ok=SetClipboardData(CF_HDROP,memory)!=nullptr;if(ok){const auto format=RegisterClipboardFormatW(L"Preferred DropEffect");HGLOBAL effect=GlobalAlloc(GMEM_MOVEABLE,sizeof(DWORD));if(effect){auto* flag=static_cast<DWORD*>(GlobalLock(effect));if(flag){*flag=1;GlobalUnlock(effect);if(!SetClipboardData(format,effect))GlobalFree(effect);}else GlobalFree(effect);}}CloseClipboard();if(!ok)GlobalFree(memory);return ok;
#else
        juce::ignoreUnused(nativeWindow);juce::SystemClipboard::copyTextToClipboard(file.getFullPathName());return true;
#endif
    }
private:
    struct Pending {Job job;std::uint64_t generation;};
    juce::File folder;mutable std::mutex mutex;View summary;std::optional<Pending> pending;std::atomic<std::uint64_t> generation{0};
    bool cancelled(std::uint64_t id) const {return threadShouldExit()||generation.load()!=id;}
    void run() override {
        while(!threadShouldExit()){
            std::optional<Pending> task;{std::lock_guard lock(mutex);task=std::move(pending);pending.reset();}
            if(!task){wait(-1);continue;}auto outcome=render(task->job,task->generation);
            std::lock_guard lock(mutex);if(!cancelled(task->generation)){outcome.signature=summary.signature;summary=std::move(outcome);}
        }
    }
    View render(const Job& job,std::uint64_t id){
        const auto fail=[](juce::String error){return View{{},{},std::move(error),false,false,0};};
        if(!std::isfinite(job.tempo)||!std::isfinite(job.rate))return fail("Invalid export tempo or sample rate.");
        ExistingLoopNotes notes;if(!editedLoopNotes(job.source,job.recipe,notes))return fail("No notes to export, or repeat exceeds the export note budget.");
        juce::MemoryBlock midi;if(!writeEditedLoopMidi(job.source,job.recipe,job.tempo,midi))return fail("Could not create the MIDI file.");
        if(folder.createDirectory().failed())return fail("Could not create the Loop Exports folder.");
        const auto base="GBA2-"+juce::String(job.tempo,1)+"BPM-"+juce::Uuid().toString();const auto waveFile=folder.getChildFile(base+".wav"),midiFile=folder.getChildFile(base+".mid");
        std::unique_ptr<gba::SynthEngine> synth;std::unique_ptr<gba::SoundFont> sf;
        const double rate=std::clamp(job.rate,44100.0,96000.0),bpm=std::clamp(job.tempo,40.0,240.0);
        if(double(notes.endTick)*60/(gba::loops::ticksPerBeat*bpm)>180)return fail("WAV export is limited to 180 seconds; shorten the loop or raise BPM.");
        if(job.soundFont.isObject()){
            const juce::File bank(job.soundFont["path"].toString());if(!bank.existsAsFile()||bank.isSymbolicLink()||bank.getSize()>juce::int64(gba::SoundFont::maxBytes))return fail("SoundFont cache is missing or exceeds its size limit.");
            juce::MemoryBlock bytes;juce::FileInputStream input(bank);input.readIntoMemoryBlock(bytes,gba::SoundFont::maxBytes+1);std::string error;sf=std::make_unique<gba::SoundFont>();
            if(input.getStatus().failed()||!sf->load(bytes.getData(),bytes.getSize(),error))return fail("Could not prepare SoundFont export: "+juce::String(error));
            const int preset=int(job.soundFont["preset"]);if(preset<0||preset>=int(sf->instruments().size()))return fail("SoundFont instrument is unavailable.");sf->setSettings(job.settings);sf->prepare(rate);sf->select(preset);
        }else{synth=std::make_unique<gba::SynthEngine>();synth->setSettings(job.settings);synth->prepare(rate);}
        struct Event {juce::int64 frame;int key,velocity;bool on;};std::vector<Event> events;events.reserve(notes.notes.size()*2);
        const auto frame=[&](int tick){return juce::int64(std::llround(double(tick)*60*rate/(gba::loops::ticksPerBeat*bpm)));};
        for(const auto& n:notes.notes){events.push_back({frame(n.tick),n.key,n.velocity,true});events.push_back({frame(n.tick+n.duration),n.key,0,false});}
        std::stable_sort(events.begin(),events.end(),[](const auto& a,const auto& b){if(a.frame!=b.frame)return a.frame<b.frame;return !a.on&&b.on;});
        juce::TemporaryFile temp(waveFile);auto stream=temp.getFile().createOutputStream();if(!stream)return fail("Could not create WAV output.");
        juce::WavAudioFormat format;juce::StringPairArray metadata;
        // ACID's beat count is integral. Do not write misleading loop metadata
        // for a region containing a fractional number of quarter-note beats.
        if(notes.endTick%gba::loops::ticksPerBeat==0){metadata.set(juce::WavAudioFormat::acidTempo,juce::String(bpm));metadata.set(juce::WavAudioFormat::acidBeats,juce::String(notes.endTick/gba::loops::ticksPerBeat));metadata.set(juce::WavAudioFormat::acidNumerator,juce::String(notes.numerator));metadata.set(juce::WavAudioFormat::acidDenominator,juce::String(notes.denominator));}
        std::unique_ptr<juce::AudioFormatWriter> writer(format.createWriterFor(stream.get(),rate,2,24,metadata,0));if(!writer)return fail("Could not initialize the WAV encoder.");stream.release();
        juce::AudioBuffer<float> audio(2,512);const auto total=frame(notes.endTick);const int latency=gba::SynthEngine::latencySamples;std::size_t event=0;juce::int64 cursor=0,written=0;
        while(cursor<total+latency){
            if(cancelled(id))return fail("Export cancelled.");
            const int count=int(std::min<juce::int64>(512,total+latency-cursor));int at=0;
            const auto process=[&](int offset,int amount){if(sf)sf->render(audio.getWritePointer(0)+offset,audio.getWritePointer(1)+offset,amount);else synth->render(audio.getWritePointer(0)+offset,audio.getWritePointer(1)+offset,amount);};
            while(event<events.size()&&events[event].frame<cursor+count){const auto e=events[event++];const int where=int(std::clamp<juce::int64>(e.frame-cursor,at,count));process(at,where-at);at=where;if(e.on){if(sf)sf->noteOn(1,e.key,float(e.velocity)/127);else synth->noteOn(1,e.key,float(e.velocity)/127);}else{if(sf)sf->noteOff(1,e.key);else synth->noteOff(1,e.key);}}
            process(at,count-at);const int skip=int(std::clamp<juce::int64>(latency-cursor,0,count));const int amount=int(std::min<juce::int64>(count-skip,total-written));
            if(amount>0&&!writer->writeFromAudioSampleBuffer(audio,skip,amount))return fail("Could not finish the WAV data.");written+=amount;cursor+=count;
        }
        writer.reset();if(written!=total||!temp.overwriteTargetFileWithTemporary())return fail("Could not commit the rendered WAV.");
        if(!midiFile.replaceWithData(midi.getData(),midi.getSize())){waveFile.deleteFile();return fail("Could not save the companion MIDI file.");}
        if(cancelled(id)){waveFile.deleteFile();midiFile.deleteFile();return fail("Export cancelled.");}
        return {waveFile,midiFile,"Ready: drag WAV to the Playlist, or MIDI to another instrument.",false,true,0};
    }
};
