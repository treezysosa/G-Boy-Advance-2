#pragma once
#include "dsp/Parameters.h"
#include <cstdint>

// Optional, reversible instance settings. Original patch parameters stay intact.
struct PerformanceProfile {
    int mode=0;bool lightEffects=false,shortRelease=false;
    static bool valid(std::uint32_t bits) noexcept {return bits<16&&(bits&3)<3;}
    static PerformanceProfile decode(std::uint32_t bits) noexcept {if(!valid(bits))return {};return {int(bits&3),(bits&4)!=0,(bits&8)!=0};}
    std::uint32_t encode() const noexcept {return std::uint32_t(std::clamp(mode,0,2))|(lightEffects?4u:0u)|(shortRelease?8u:0u);}
    gba::Settings apply(gba::Settings s) const noexcept {
        if(mode==0)return s;
        using P=gba::Param;s.set(P::Voices,std::min(s[P::Voices],mode==1?12.f:8.f));
        if(lightEffects)for(auto p:{P::Reverb,P::Delay,P::Chorus,P::Phaser,P::Flanger,P::Wow,P::Drive,P::Distortion})s.set(p,0);
        if(shortRelease){s.set(P::Release,std::min(s[P::Release],.65f));s.set(P::FilterRelease,std::min(s[P::FilterRelease],.65f));s.soundFontReleaseLimit=.65f;}
        return s;
    }
};
