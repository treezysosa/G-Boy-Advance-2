// Original test double for the supported legacy player ABI. It reads no MSE
// data and is built for automated recall tests only, never distributed.
#include "maize/LegacyHostAbi.h"
#include <array>
#include <cmath>
#include <cstring>
using namespace legacy_host;
namespace {
struct Tone {Effect effect{};double rate=48000,phase=0;std::array<bool,128> held{};std::array<unsigned char,8> chunk{0x47,0x42,0x41,0x32,1,2,3,4};};
Tone& tone(Effect* e){return *static_cast<Tone*>(e->object);}
IntPtr dispatch(Effect* e,std::int32_t op,std::int32_t,IntPtr length,void* data,float option){auto& p=tone(e);switch(op){
case 1:delete &p;return 1;
case 10:p.rate=option;return 1;
case 23:if(data)*static_cast<void**>(data)=p.chunk.data();return IntPtr(p.chunk.size());
case 24:if(data&&length==IntPtr(p.chunk.size()))std::memcpy(p.chunk.data(),data,p.chunk.size());return 1;
case 25:if(data){auto* events=static_cast<Events*>(data);for(int i=0;i<events->count;++i){const auto& m=*events->events[i];const int kind=m.data[0]&0xf0,key=m.data[1]&127;if(kind==0x90)p.held[key]=m.data[2]!=0;else if(kind==0x80)p.held[key]=false;else if(kind==0xb0&&(key==120||key==123))p.held.fill(false);}}return 1;
case 45:if(data)std::strcpy(static_cast<char*>(data),"GBA2 original recall test fixture");return 1;
default:return 0;}}
void render(Effect* e,float**,float** out,std::int32_t samples){auto& p=tone(e);int note=-1;for(int k=0;k<128;++k)if(p.held[k])note=k;const double step=note>=0?440*std::pow(2.0,(note-69)/12.0)/p.rate:0;
 for(int i=0;i<samples;++i){const float value=note>=0?float(.2*std::sin(6.283185307179586*p.phase)):0;p.phase+=step;p.phase-=std::floor(p.phase);out[0][i]=out[1][i]=value;}}
}
extern "C" __declspec(dllexport) Effect* VSTPluginMain(Callback){auto* p=new Tone;p->effect.magic=magic;p->effect.dispatcher=dispatch;p->effect.object=p;p->effect.outputs=2;p->effect.programs=1;p->effect.flags=(1<<4)|(1<<8);p->effect.replacing=render;p->effect.uniqueId=0x47625263;p->effect.version=1;return &p->effect;}
