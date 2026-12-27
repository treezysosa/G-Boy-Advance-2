#include "PerformanceProfile.h"
#include "dsp/SynthEngine.h"
#include "dsp/SoundFont.h"
#include "FactoryData.h"
#include "SoundFontFixture.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
#include <vector>

// Same requested MIDI chord and callback schedule; the explicit profile is
// allowed to steal voices/bypass effects, so this is not an audio-equivalence test.
template<class Engine> bool measure(Engine& engine,gba::Settings raw,const char* name,const char* kind,std::ostream& out){
    for(int pass=0;pass<3;++pass)for(int variant=0;variant<3;++variant){
        const PerformanceProfile profile{variant,variant!=0,variant!=0};auto s=profile.apply(raw);
        engine.setSettings(s);engine.prepare(48000);std::array<float,256> l{},r{};
        for(int n=0;n<24;++n)engine.noteOn(1,43+n,.8f);
        for(int n=0;n<120;++n)engine.render(l.data(),r.data(),256);
        double elapsed=0,peak=0;const int count=375;
        for(int i=0;i<count;++i){const auto begin=std::chrono::steady_clock::now();engine.setSettings(s);engine.render(l.data(),r.data(),256);elapsed+=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count();for(float v:l){if(!std::isfinite(v))return false;peak=std::max(peak,double(std::abs(v)));}}
        if(peak<1.e-7)return false;
        out<<kind<<','<<name<<','<<pass<<','<<variant<<','<<int(s[gba::Param::Voices])<<','<<engine.activeVoices()<<','<<elapsed/count<<','<<peak<<'\n';
    }return bool(out);
}
int main(int argc,char** argv){if(argc!=2)return 1;std::ofstream out(argv[1]);out<<"engine,fixture,pass,profile,limit,active,mean_us,peak\n";auto synth=std::make_unique<gba::SynthEngine>();
    for(const char* name:{"Analog Soul Pad","Warm Tape Pad","Cinematic Strings","Dream Strings"}){auto p=std::find_if(gba::factoryPatches.begin(),gba::factoryPatches.end(),[&](auto& a){return std::string_view(a.name)==name;});if(p==gba::factoryPatches.end())return 1;gba::Settings s;s.values=p->values;s.set(gba::Param::Voices,32);s.set(gba::Param::Mode,0);if(!measure(*synth,s,name,"synth",out))return 1;}
    const auto bytes=sf2fixture::bank();gba::SoundFont sf;std::string error;if(!sf.load(bytes.data(),bytes.size(),error))return 1;gba::Settings s;s.set(gba::Param::Voices,32);s.set(gba::Param::Attack,.01f);s.set(gba::Param::Release,3);s.set(gba::Param::Reverb,.4f);s.set(gba::Param::Chorus,.3f);if(!measure(sf,s,"Original mathematical SF2","sf2",out))return 1;
    std::cout<<"PASS 45 optional-profile callback measurements (24 requested notes, 48 kHz/256); sound-changing caps are explicit.\n";return out?0:1;
}
