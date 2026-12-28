#include "LegacyHostAbi.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objbase.h>
#endif
using namespace legacy_host;
namespace fs=std::filesystem;
namespace {
struct Report {
    fs::path file;std::string phase="starting",error;int programs=0,parameters=0,inputs=0,outputs=0;std::size_t chunk=0;
    double peak=0,restoredPeak=0;bool loaded=false,finite=true,restored=false,clearedBank=false;
    static std::string quote(const std::string& s){std::string r="\"";for(unsigned char c:s){if(c=='"'||c=='\\')r+='\\';if(c>=32)r+=char(c);}return r+'"';}
    void write() const {std::ofstream o(file);o<<"{\n\"phase\":"<<quote(phase)<<",\n\"error\":"<<quote(error)<<",\n\"loaded\":"<<(loaded?"true":"false")<<",\n\"programs\":"<<programs<<",\n\"parameters\":"<<parameters<<",\n\"inputs\":"<<inputs<<",\n\"outputs\":"<<outputs<<",\n\"peak\":"<<peak<<",\n\"restoredPeak\":"<<restoredPeak<<",\n\"stateBytes\":"<<chunk<<",\n\"finite\":"<<(finite?"true":"false")<<",\n\"stateRestored\":"<<(restored?"true":"false")<<",\n\"bankFilesClearedAfterTest\":"<<(clearedBank?"true":"false")<<"\n}\n";}
    void stage(const char* s){phase=s;write();}
};
void require(bool ok,const char* s){if(!ok)throw std::runtime_error(s);}
#ifdef _WIN32
struct Host {
    std::string directory;Time time;HMODULE module=nullptr;Effect* effect=nullptr;bool opened=false,active=false,started=false;HWND window=nullptr;bool editor=false;
    static inline Host* constructing=nullptr;
    static IntPtr callback(Effect* e,std::int32_t op,std::int32_t index,IntPtr value,void* p,float){
        auto* h=constructing;
        switch(op){case 1:return 2400;case 6:return 1;case 7:return h?reinterpret_cast<IntPtr>(&h->time):0;
        case 16:return 48000;case 17:return 256;case 32:if(p)std::strcpy(static_cast<char*>(p),"Treezy Audio");return 1;case 33:if(p)std::strcpy(static_cast<char*>(p),"G Boy Maize Probe");return 1;case 34:return 1;case 23:return 2;case 15:if(h&&h->window)SetWindowPos(h->window,nullptr,0,0,index+20,int(value)+50,SWP_NOMOVE|SWP_NOZORDER);return 1;case 38:return 1;case 41:return h?reinterpret_cast<IntPtr>(h->directory.c_str()):0;
        case 37:if(p){auto* s=static_cast<const char*>(p);return std::strcmp(s,"sendVstEvents")==0||std::strcmp(s,"sendVstMidiEvent")==0||std::strcmp(s,"sendVstTimeInfo")==0?1:0;}return 0;
        default:return 0;}
    }
    explicit Host(const fs::path& dll){
        directory=dll.parent_path().string();constructing=this;
        module=LoadLibraryExW(dll.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        require(module!=nullptr,"Maize DLL could not be loaded by Windows");
        auto entry=reinterpret_cast<Effect*(*)(Callback)>(GetProcAddress(module,"VSTPluginMain"));require(entry!=nullptr,"Missing VSTPluginMain export");
        effect=entry(callback);require(effect&&effect->magic==magic&&effect->dispatcher,"Invalid standard VST2 effect");
        require(effect->inputs>=0&&effect->inputs<=32&&effect->outputs>=1&&effect->outputs<=32,"Unsupported audio channel layout");require(effect->replacing!=nullptr,"Player does not provide float replacing audio");
        dispatch(0);opened=true;
    }
    IntPtr dispatch(int op,int index=0,IntPtr value=0,void* pointer=nullptr,float opt=0){return effect->dispatcher(effect,op,index,value,pointer,opt);}
    void prepare(){dispatch(10,0,0,nullptr,48000);dispatch(11,0,256);dispatch(12,0,1);active=true;dispatch(71);started=true;}
    void midi(unsigned char a,unsigned char b,unsigned char c){Midi m;m.data[0]=a;m.data[1]=b;m.data[2]=c;Events v;v.events[0]=&m;dispatch(25,0,0,&v);}
    void pump(){MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}}
    void settle(){for(int i=0;i<200;++i){pump();if(editor)dispatch(19);Sleep(10);}}
    void openEditor(){
        if(!(effect->flags&1))return;
        struct Rect{short top,left,bottom,right;};Rect* rect=nullptr;dispatch(13,0,0,&rect);
        int width=800,height=500;if(rect){width=std::clamp(int(rect->right-rect->left),100,2048);height=std::clamp(int(rect->bottom-rect->top),100,2048);}
        WNDCLASSW cls{};cls.lpfnWndProc=DefWindowProcW;cls.hInstance=GetModuleHandleW(nullptr);cls.lpszClassName=L"GbaMaizeProbeWindow";RegisterClassW(&cls);
        window=CreateWindowW(cls.lpszClassName,L"Maize compatibility test",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,width+20,height+50,nullptr,nullptr,cls.hInstance,nullptr);
        if(window){ShowWindow(window,SW_SHOWNORMAL);UpdateWindow(window);dispatch(14,0,0,window);editor=true;}
    }
    void screenshot(const fs::path& path){
        if(!window)return;RECT rect{};GetClientRect(window,&rect);const int width=rect.right,height=rect.bottom;if(width<1||height<1||width>4096||height>4096)return;
        auto dc=GetDC(window),memory=CreateCompatibleDC(dc);auto bitmap=CreateCompatibleBitmap(dc,width,height);auto previous=SelectObject(memory,bitmap);
        PrintWindow(window,memory,1);SelectObject(memory,previous);
        BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=width;info.bmiHeader.biHeight=height;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
        std::vector<unsigned char> pixels(std::size_t(width)*std::size_t(height)*4);GetDIBits(memory,bitmap,0,UINT(height),pixels.data(),&info,DIB_RGB_COLORS);
        BITMAPFILEHEADER header{};header.bfType=0x4d42;header.bfOffBits=sizeof(header)+sizeof(info.bmiHeader);header.bfSize=header.bfOffBits+DWORD(pixels.size());std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<char*>(&header),sizeof(header));f.write(reinterpret_cast<char*>(&info.bmiHeader),sizeof(info.bmiHeader));f.write(reinterpret_cast<char*>(pixels.data()),std::streamsize(pixels.size()));
        DeleteObject(bitmap);DeleteDC(memory);ReleaseDC(window,dc);
    }
    double play(bool& finite){
        double peak=0;const int channels=std::max({2,effect->inputs,effect->outputs});std::vector<std::array<float,256>> in(static_cast<std::size_t>(channels)),out(static_cast<std::size_t>(channels));std::vector<float*> ip,op;
        for(int n=0;n<channels;++n){ip.push_back(in[std::size_t(n)].data());op.push_back(out[std::size_t(n)].data());}
        for(int note:{36,48,60}){
            midi(0xb0,64,0);midi(0xb0,123,0);midi(0x90,static_cast<unsigned char>(note),100);
            for(int block=0;block<375;++block){for(auto& a:out)a.fill(0);if(block==281)midi(0x80,static_cast<unsigned char>(note),0);
                effect->replacing(effect,ip.data(),op.data(),256);time.samplePosition+=256;if(block%4==0){pump();Sleep(1);}
                for(int c=0;c<effect->outputs;++c)for(float x:out[std::size_t(c)]){finite&=std::isfinite(x);if(std::isfinite(x))peak=std::max(peak,std::abs(double(x)));}
            }
        }
        midi(0xb0,120,0);return peak;
    }
    ~Host(){if(effect){if(editor)dispatch(15);if(window)DestroyWindow(window);if(started)dispatch(72);if(active)dispatch(12,0,0);if(opened)dispatch(1);}if(module)FreeLibrary(module);constructing=nullptr;}
};
#endif
}
int main(int argc,char** argv){
    if(argc!=4){std::cerr<<"Usage: MaizeCompatibilityProbe player.dll instrument.mse report.json\n";return 2;}
    Report report;report.file=fs::absolute(argv[3]);fs::create_directories(report.file.parent_path());report.write();
    try{
#ifdef _WIN32
        SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX|SEM_NOOPENFILEERRORBOX);CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
        const auto source=fs::absolute(argv[1]),bank=fs::absolute(argv[2]);require(fs::is_regular_file(source)&&fs::is_regular_file(bank),"Missing supplied player or instrument");
        const auto runtime=report.file.parent_path()/"private-player";fs::create_directories(runtime);
        std::string playerName="MSP.dll",bankName="instrument.mse";
        const auto readName=[&](const char* sidecar,std::string& name){std::ifstream f(source.parent_path()/sidecar);if(f){std::getline(f,name);require(!name.empty()&&name.size()<200&&fs::path(name).filename().string()==name&&name.find_first_of("/\\") == std::string::npos,"Invalid fixture filename");}};
        readName("player-name.txt",playerName);readName("bank-name.txt",bankName);
        const auto originalDirectory=fs::current_path();const auto dll=runtime/playerName;fs::copy_file(source,dll,fs::copy_options::overwrite_existing);
        const auto namedFolder=runtime/(fs::path(playerName).stem().string()+".instruments");fs::create_directories(namedFolder);fs::copy_file(bank,namedFolder/bankName,fs::copy_options::overwrite_existing);
        for(const char* name:{"MSP64.instruments","MSP.instruments","MSP64.dll.instruments",".instruments"}){const auto folder=runtime/name;fs::create_directories(folder);fs::copy_file(bank,folder/"instrument.mse",fs::copy_options::overwrite_existing);}
        fs::current_path(runtime);
        std::vector<unsigned char> saved;std::vector<float> parameters;int savedProgram=0;
        report.stage("opening-player");{
            Host player(dll);report.loaded=true;std::array<char,128> label{};player.dispatch(45,0,0,label.data());std::cout<<"Player effect: "<<label.data()<<"\n";label.fill(0);player.dispatch(48,0,0,label.data());std::cout<<"Player product: "<<label.data()<<"\n";report.programs=player.effect->programs;report.parameters=player.effect->parameters;report.inputs=player.effect->inputs;report.outputs=player.effect->outputs;report.stage("preparing-audio");player.openEditor();player.prepare();player.settle();player.screenshot(report.file.parent_path()/"private-ui.bmp");report.stage("rendering-notes");report.peak=player.play(report.finite);
            report.stage("capturing-player-state");savedProgram=int(player.dispatch(3));require(player.effect->parameters>=0&&player.effect->parameters<=65536,"Invalid parameter count");if(player.effect->getParameter)for(int i=0;i<player.effect->parameters;++i)parameters.push_back(player.effect->getParameter(player.effect,i));void* bytes=nullptr;const auto count=player.dispatch(23,1,0,&bytes);
            if(count>0&&count<=32*1024*1024&&bytes){saved.assign(static_cast<unsigned char*>(bytes),static_cast<unsigned char*>(bytes)+count);report.chunk=saved.size();}
        }
        if(!saved.empty()||!parameters.empty()){
            report.stage("restoring-player-state");Host player(dll);if(!saved.empty())player.dispatch(24,1,static_cast<IntPtr>(saved.size()),saved.data());else {if(savedProgram>=0&&savedProgram<player.effect->programs)player.dispatch(2,0,savedProgram);if(player.effect->setParameter)for(std::size_t i=0;i<parameters.size()&&int(i)<player.effect->parameters;++i)player.effect->setParameter(player.effect,int(i),parameters[i]);}player.prepare();player.settle();report.restoredPeak=player.play(report.finite);report.restored=report.restoredPeak>.000001;
        }
        report.stage("closing-player");fs::current_path(originalDirectory);fs::remove_all(runtime);report.clearedBank=true;
        require(report.finite,"Player produced non-finite audio");require(report.peak>.000001,"Player opened but supplied instrument produced no audible audio");require(report.restored,"Player state did not restore audible audio");report.stage("passed");std::cout<<"PASS supplied-player loading, MIDI audio and opaque state restore\n";return 0;
#else
        throw std::runtime_error("This compatibility probe requires Windows x64");
#endif
    }catch(const std::exception& e){report.error=e.what();report.stage("failed");std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
