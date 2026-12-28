#include "MaizePlayer.h"
#include "maize/LegacyHostAbi.h"
#include <array>
#include <atomic>
#include <cstring>
#include <mutex>
#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX 1
#endif
#include <windows.h>
#endif
namespace {
using namespace legacy_host;
#if JUCE_WINDOWS
std::mutex factoryMutex;
struct Registration {std::atomic<void*> owner{nullptr};std::atomic<Effect*> effect{nullptr};};
std::array<Registration,128> registry;
std::atomic<void*> pendingOwner{nullptr};
#endif
}
struct MaizePlayer::Impl {
    gba::Effects fx;std::array<gba::SVF,2> filter;gba::Settings config;
    gba::Smooth volume,cutoff,resonance;double rate=48000;int capacity=512,heldCount=0,previewLeft=0,controls=0;
    std::array<std::array<bool,128>,16> held{};
    struct Key{int channel=0,note=0;};std::array<Key,32> order{};int orderCount=0;
    float onset=1;bool offline=false;
    std::atomic<double> publishedRate{48000},position{0};
    juce::File moduleFile;juce::String name;
#if JUCE_WINDOWS
    HMODULE module=nullptr;Effect* effect=nullptr;int registration=-1;bool opened=false,active=false,processing=false,editing=false;
    HWND window=nullptr;HINSTANCE windowInstance=nullptr;std::wstring windowClass;std::string directory;
    std::vector<std::vector<float>> inputs,outputs;std::vector<float*> inputPointers,outputPointers;
    IntPtr dispatch(int op,int index=0,IntPtr value=0,void* data=nullptr,float option=0) const {return effect->dispatcher(effect,op,index,value,data,option);}
    static IntPtr callback(Effect* e,std::int32_t op,std::int32_t index,IntPtr value,void* data,float){
        Impl* p=nullptr;for(auto& r:registry)if(e&&r.effect.load(std::memory_order_acquire)==e){p=static_cast<Impl*>(r.owner.load());break;}
        if(!p)p=static_cast<Impl*>(pendingOwner.load());
        switch(op){case 1:return 2400;case 6:return 1;case 7:{static thread_local Time info;info.rate=p?p->publishedRate.load():48000;info.samplePosition=p?p->position.load():0;info.ppq=info.samplePosition/info.rate*2;info.flags=(1<<10)|(1<<13);return reinterpret_cast<IntPtr>(&info);}
        case 16:return IntPtr(p?p->publishedRate.load():48000);case 17:return p?p->capacity:512;
        case 23:return p&&p->offline?4:2;
        case 32:if(data)std::strcpy(static_cast<char*>(data),"Treezy Audio");return 1;
        case 33:if(data)std::strcpy(static_cast<char*>(data),"G Boy Advance 2");return 1;
        case 34:return 2800;case 38:return 1;case 41:return p?reinterpret_cast<IntPtr>(p->directory.c_str()):0;
        case 15:if(p&&p->window)SetWindowPos(p->window,nullptr,0,0,std::clamp(index,100,4096)+20,std::clamp(int(value),100,4096)+50,SWP_NOMOVE|SWP_NOZORDER);return 1;
        case 37:if(data){auto* s=static_cast<const char*>(data);return std::strcmp(s,"sendVstEvents")==0||std::strcmp(s,"sendVstMidiEvent")==0||std::strcmp(s,"sendVstTimeInfo")==0?1:0;}return 0;
        default:return 0;}
    }
    static LRESULT CALLBACK windowProc(HWND h,UINT m,WPARAM w,LPARAM l){
        auto* p=reinterpret_cast<Impl*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(m==WM_NCCREATE){p=static_cast<Impl*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(p));}
        if(m==WM_CLOSE&&p){p->closeEditor();return 0;}return DefWindowProcW(h,m,w,l);
    }
    void closeEditor(){if(editing&&effect){dispatch(15);editing=false;}if(window){auto h=window;window=nullptr;DestroyWindow(h);}if(!windowClass.empty()){UnregisterClassW(windowClass.c_str(),windowInstance);windowClass.clear();}}
    ~Impl(){closeEditor();if(effect&&opened){if(processing)dispatch(72);if(active)dispatch(12,0,0);dispatch(1);}if(registration>=0){registry[std::size_t(registration)].effect.store(nullptr);registry[std::size_t(registration)].owner.store(nullptr);}if(module)FreeLibrary(module);}
#else
    ~Impl()=default;
#endif
};
MaizePlayer::MaizePlayer():impl(std::make_unique<Impl>()){}
MaizePlayer::~MaizePlayer()=default;
juce::Result MaizePlayer::validatePlayerFile(const juce::File& file){
    if(!file.existsAsFile()||file.isSymbolicLink()||!file.hasFileExtension("dll")||file.getSize()<512||file.getSize()>128*1024*1024)return juce::Result::fail("Choose an exported Windows x64 Maize player DLL, not an editor installer.");
    juce::FileInputStream stream(file);if(!stream.openedOk())return juce::Result::fail("Cannot read the player DLL.");
    if(stream.readByte()!='M'||stream.readByte()!='Z'||!stream.setPosition(60))return juce::Result::fail("Not a Windows player DLL.");
    const auto pe=stream.readInt();if(pe<64||pe>file.getSize()-24||!stream.setPosition(pe)||stream.readInt()!=0x4550)return juce::Result::fail("Invalid Windows DLL header.");
    const auto machine=stream.readShort();stream.setPosition(pe+22);const auto flags=stream.readShort();
    if(machine!=short(0x8664)||!(flags&0x2000))return juce::Result::fail("The player must be a 64-bit AMD64 DLL. A 32-bit player cannot run in this plugin.");return juce::Result::ok();
}
std::unique_ptr<MaizePlayer> MaizePlayer::create(const juce::File& file,double rate,int block,const juce::MemoryBlock& state,bool offline,juce::String& error){
    auto valid=validatePlayerFile(file);if(valid.failed()){error=valid.getErrorMessage();return {};}
#if JUCE_WINDOWS
    auto result=std::unique_ptr<MaizePlayer>(new MaizePlayer);auto& p=*result->impl;p.moduleFile=file;p.directory=file.getParentDirectory().getFullPathName().toStdString();p.offline=offline;
    std::lock_guard lock(factoryMutex);pendingOwner.store(&p);
    struct Clear{~Clear(){pendingOwner.store(nullptr);}} clear;
    p.module=LoadLibraryExW(file.getFullPathName().toWideCharPointer(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    if(!p.module){error="Windows could not load this player or one of its dependencies.";return {};}
    auto entry=reinterpret_cast<Effect*(*)(Callback)>(GetProcAddress(p.module,"VSTPluginMain"));if(!entry){error="The DLL does not expose the supported Maize player interface.";return {};}
    p.effect=entry(Impl::callback);if(!p.effect||p.effect->magic!=magic||!p.effect->dispatcher||!p.effect->replacing||p.effect->inputs<0||p.effect->inputs>32||p.effect->outputs<1||p.effect->outputs>32){p.effect=nullptr;error="Unsupported player audio interface.";return {};}
    for(std::size_t i=0;i<registry.size();++i)if(!registry[i].effect.load()){registry[i].owner.store(&p);registry[i].effect.store(p.effect,std::memory_order_release);p.registration=int(i);break;}
    if(p.registration<0){error="Too many loaded external players.";return {};}
    p.dispatch(0);p.opened=true;std::array<char,128> label{};p.dispatch(45,0,0,label.data());label.back()=0;p.name=juce::String::fromUTF8(label.data());
    if(p.name.containsIgnoreCase("program cannot")||p.name.trim().isEmpty()){error="This appears to be an unconfigured Maize template. Choose the exported player supplied with your instrument bank.";return {};}
    if(state.getSize()>maxStateBytes){error="Saved player state exceeds 1 MiB.";return {};}
    if(!state.isEmpty())p.dispatch(24,1,IntPtr(state.getSize()),const_cast<void*>(state.getData()));
    result->prepare(rate,block);error.clear();return result;
#else
    juce::ignoreUnused(rate,block,state,offline);error="Maize DLL hosting is available in the Windows x64 build.";return {};
#endif
}
void MaizePlayer::prepare(double sampleRate,int block){auto& p=*impl;p.rate=std::clamp(sampleRate,22050.0,192000.0);p.publishedRate=p.rate;p.capacity=std::clamp(block,32,8192);
#if JUCE_WINDOWS
    if(p.processing)p.dispatch(72);if(p.active)p.dispatch(12,0,0);
    p.inputs.assign(std::size_t(std::max(1,p.effect->inputs)),std::vector<float>(std::size_t(p.capacity)));
    p.outputs.assign(std::size_t(p.effect->outputs),std::vector<float>(std::size_t(p.capacity)));p.inputPointers.clear();p.outputPointers.clear();
    for(auto& a:p.inputs)p.inputPointers.push_back(a.data());for(auto& a:p.outputs)p.outputPointers.push_back(a.data());
    p.dispatch(10,0,0,nullptr,float(p.rate));p.dispatch(11,0,p.capacity);p.dispatch(12,0,1);p.active=true;p.dispatch(71);p.processing=true;
#endif
    p.fx.prepare(float(p.rate));p.volume.prepare(.005f,float(p.rate));p.cutoff.prepare(.01f,float(p.rate));p.resonance.prepare(.01f,float(p.rate));p.volume.value=p.volume.target=.76f;p.cutoff.value=p.cutoff.target=20000;p.resonance.value=p.resonance.target=0;p.held={};p.heldCount=p.orderCount=0;p.onset=1;
}
void MaizePlayer::settings(const gba::Settings& s) noexcept {impl->config=s;impl->volume.target=s[gba::Param::Volume];impl->cutoff.target=s[gba::Param::Cutoff];impl->resonance.target=s[gba::Param::Resonance];}
void MaizePlayer::midi(int status,int d1,int d2) noexcept {auto& p=*impl;const int channel=status&15,type=status&0xf0;d1=std::clamp(d1,0,127);d2=std::clamp(d2,0,127);
#if JUCE_WINDOWS
    const auto send=[&](int a,int b,int c){Midi message;message.data[0]=static_cast<unsigned char>(a);message.data[1]=static_cast<unsigned char>(b);message.data[2]=static_cast<unsigned char>(c);Events events;events.events[0]=&message;p.dispatch(25,0,0,&events);};
    if(type==0x90&&d2>0){
        if(p.heldCount==0)p.onset=0;
        const int limit=p.config[gba::Param::Mode]>0?1:std::clamp(int(p.config[gba::Param::Voices]),1,32);
        while(p.orderCount>=limit){const auto old=p.order[0];send(0x80|old.channel,old.note,0);if(p.held[std::size_t(old.channel)][std::size_t(old.note)]){p.held[std::size_t(old.channel)][std::size_t(old.note)]=false;--p.heldCount;}std::move(p.order.begin()+1,p.order.begin()+p.orderCount,p.order.begin());--p.orderCount;}
        if(!p.held[std::size_t(channel)][std::size_t(d1)]){p.held[std::size_t(channel)][std::size_t(d1)]=true;++p.heldCount;p.order[std::size_t(p.orderCount++)]={channel,d1};}
    }else if(type==0x80||(type==0x90&&d2==0)){
        if(p.held[std::size_t(channel)][std::size_t(d1)]){p.held[std::size_t(channel)][std::size_t(d1)]=false;--p.heldCount;}
        for(int i=0;i<p.orderCount;)if(p.order[std::size_t(i)].channel==channel&&p.order[std::size_t(i)].note==d1){std::move(p.order.begin()+i+1,p.order.begin()+p.orderCount,p.order.begin()+i);--p.orderCount;}else ++i;
    }else if(type==0xb0&&(d1==120||d1==123)){for(int n=0;n<128;++n)if(p.held[std::size_t(channel)][std::size_t(n)]){p.held[std::size_t(channel)][std::size_t(n)]=false;--p.heldCount;}for(int i=0;i<p.orderCount;)if(p.order[std::size_t(i)].channel==channel){std::move(p.order.begin()+i+1,p.order.begin()+p.orderCount,p.order.begin()+i);--p.orderCount;}else ++i;}
    send(status,d1,d2);
#else
    juce::ignoreUnused(p,channel,type,status);
#endif
}
void MaizePlayer::preview() noexcept {midi(0x9e,60,108);impl->previewLeft=int(impl->rate*.55);}
void MaizePlayer::stopPreview() noexcept {midi(0x8e,60,0);impl->previewLeft=0;}
void MaizePlayer::reset() noexcept {for(int c=0;c<16;++c){midi(0xb0|c,64,0);midi(0xb0|c,120,0);}impl->fx.reset();for(auto& f:impl->filter)f.clear();impl->previewLeft=0;}
void MaizePlayer::render(float* left,float* right,int frames) noexcept {auto& p=*impl;
#if JUCE_WINDOWS
    int at=0;while(at<frames){int n=std::min(p.capacity,frames-at);if(p.previewLeft>0)n=std::min(n,p.previewLeft);for(auto& a:p.outputs)std::fill_n(a.data(),n,0);p.effect->replacing(p.effect,p.inputPointers.data(),p.outputPointers.data(),n);p.position.fetch_add(n);
        for(int i=0;i<n;++i){float l=0,r=0;for(int c=0;c<p.effect->outputs;++c){const float x=p.outputs[std::size_t(c)][std::size_t(i)];if(std::isfinite(x)){if(c%2==0)l+=x;else r+=x;}}if(p.effect->outputs==1)r=l;
            const float cutoff=p.cutoff.next(),res=p.resonance.next();if((p.controls++&15)==0){p.filter[0].coefficients(cutoff,res,float(p.rate));p.filter[1].copyTuningFrom(p.filter[0]);}
            l=p.filter[0].next(l,0);r=p.filter[1].next(r,0);p.onset=std::min(1.0f,p.onset+1.0f/std::max(1.0f,float(p.rate)*p.config[gba::Param::Attack]));p.fx.process(l,r,p.config);const float gain=p.volume.next()*p.onset;
            left[at+i]=std::isfinite(l)?std::clamp(l*gain,-.95f,.95f):0;right[at+i]=std::isfinite(r)?std::clamp(r*gain,-.95f,.95f):0;
        }
        if(p.previewLeft>0){p.previewLeft-=n;if(p.previewLeft==0)midi(0x8e,60,0);}at+=n;
    }
#else
    juce::ignoreUnused(p);std::fill_n(left,frames,0);std::fill_n(right,frames,0);
#endif
}
int MaizePlayer::activeKeys() const noexcept{return impl->heldCount;}
juce::MemoryBlock MaizePlayer::saveState() const {juce::MemoryBlock result;
#if JUCE_WINDOWS
    void* data=nullptr;const auto count=impl->dispatch(23,1,0,&data);if(data&&count>0&&std::size_t(count)<=maxStateBytes)result.append(data,std::size_t(count));
#endif
    return result;
}
juce::String MaizePlayer::playerName() const{return impl->name;}
bool MaizePlayer::editorOpen() const noexcept {
#if JUCE_WINDOWS
    return impl->editing;
#else
    return false;
#endif
}
void MaizePlayer::closeEditor(){
#if JUCE_WINDOWS
    impl->closeEditor();
#endif
}
void MaizePlayer::showEditor(){
#if JUCE_WINDOWS
    auto& p=*impl;if(p.window){ShowWindow(p.window,SW_SHOWNORMAL);SetForegroundWindow(p.window);return;}if(!(p.effect->flags&1))return;
    struct Rect{short top,left,bottom,right;};Rect* rect=nullptr;p.dispatch(13,0,0,&rect);int w=800,h=500;if(rect){w=std::clamp(int(rect->right-rect->left),100,4096);h=std::clamp(int(rect->bottom-rect->top),100,4096);}
    p.windowClass=L"GbaMaizePlayerWindow"+std::to_wstring(reinterpret_cast<std::uintptr_t>(&p));
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&Impl::windowProc),&p.windowInstance);
    WNDCLASSW cls{};cls.lpfnWndProc=Impl::windowProc;cls.hInstance=p.windowInstance;cls.lpszClassName=p.windowClass.c_str();RegisterClassW(&cls);
    p.window=CreateWindowW(cls.lpszClassName,L"G Boy Advance 2 - Custom Sounds",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,w+20,h+50,nullptr,nullptr,cls.hInstance,&p);
    if(p.window){ShowWindow(p.window,SW_SHOWNORMAL);UpdateWindow(p.window);p.dispatch(14,0,0,p.window);p.editing=true;}
#endif
}
