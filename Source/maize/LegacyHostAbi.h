#pragma once
// Original minimal declarations for standard legacy VST2 host interoperability.
// No Maize format parsing, engine code or activation changes.
#include <cstdint>
#include <cstddef>
namespace legacy_host {
struct Effect;
using IntPtr=std::intptr_t;
using Callback=IntPtr (*)(Effect*,std::int32_t,std::int32_t,IntPtr,void*,float);
using Process=void (*)(Effect*,float**,float**,std::int32_t);
struct Effect {
    std::int32_t magic;Callback dispatcher;Process process;
    void (*setParameter)(Effect*,std::int32_t,float);
    float (*getParameter)(Effect*,std::int32_t);
    std::int32_t programs,parameters,inputs,outputs,flags;void* reserved1;void* reserved2;
    std::int32_t delay,quality,offlineQuality;float ioRatio;void* object;void* user;
    std::int32_t uniqueId,version;Process replacing;
    void (*doubleReplacing)(Effect*,double**,double**,std::int32_t);char future[56];
};
struct Midi {std::int32_t type=1,bytes=32,delta=0,flags=0,length=0,offset=0;unsigned char data[4]{};signed char detune=0;unsigned char offVelocity=0,reserved1=0,reserved2=0;};
struct Events {std::int32_t count=1;IntPtr reserved=0;Midi* events[2]{};};
struct Time {double samplePosition=0,rate=48000,nanoseconds=0,ppq=0,tempo=120,bar=0,cycleStart=0,cycleEnd=0;std::int32_t numerator=4,denominator=4,smpteOffset=0,smpteRate=0,clock=0,flags=0;};
inline constexpr std::int32_t magic=0x56737450;
#if INTPTR_MAX==INT64_MAX
static_assert(sizeof(Effect)==192&&offsetof(Effect,replacing)==120);
static_assert(sizeof(Midi)==32&&offsetof(Events,events)==16);
#endif
}
