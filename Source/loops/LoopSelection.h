#pragma once
#include "LoopBank.h"
#include <array>
#include <algorithm>
#include <cstdint>

namespace gba::loops {
// Chooses complete existing performances. It never generates or changes notes.
// Message/state threads serialize access in the owning processor, never audio.
class Selection {
public:
    static constexpr std::size_t scopeCount=styles.size()+1;
    using Used=std::array<bool,clips.size()>;
    std::array<Used,scopeCount> used{};
    static int scope(int style) noexcept {return std::clamp(style,-1,int(styles.size())-1)+1;}
    static bool belongs(int clip,int style) noexcept {return clip>=0&&clip<int(clips.size())&&clips[std::size_t(clip)].randomEligible&&(style<0||clips[std::size_t(clip)].style==style);}
    int remaining(int style) const noexcept {
        int n=0;const auto& heard=used[std::size_t(scope(style))];
        for(std::size_t i=0;i<clips.size();++i)if(belongs(int(i),style)&&!heard[i])++n;
        return n;
    }
    int choose(int style,int current,std::uint64_t entropy) noexcept {
        style=scope(style)-1;auto& heard=used[std::size_t(scope(style))];
        if(remaining(style)==0)heard.fill(false);
        std::array<int,clips.size()> choices{};int count=0;
        for(std::size_t i=0;i<clips.size();++i)if(belongs(int(i),style)&&!heard[i])choices[std::size_t(count++)]=int(i);
        if(count>1)for(int i=0;i<count;++i)if(choices[std::size_t(i)]==current){choices[std::size_t(i)]=choices[std::size_t(--count)];break;}
        if(count==0)return current;
        const int picked=choices[std::size_t(entropy%std::uint64_t(count))];heard[std::size_t(picked)]=true;return picked;
    }
    void remember(int clip) noexcept {
        if(!belongs(clip,-1))return;
        used[0][std::size_t(clip)]=true;used[std::size_t(clips[std::size_t(clip)].style+1)][std::size_t(clip)]=true;
    }
};
}
