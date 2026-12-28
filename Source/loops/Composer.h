#pragma once
#include "EditableSequence.h"
#include <array>
#include <string_view>

namespace gba::loops {
// Original procedural MIDI composition. Control thread only: no models,
// recordings, source phrases, network calls or audio-thread entry points.
class Composer {
public:
    struct Options {
        int style=19,scale=0,root=0,bars=8,density=45,complexity=55,swing=0,parts=0;
        std::uint64_t seed=1;bool lockSeed=false;
        bool operator==(const Options&) const = default;
    };
    struct Style {std::string_view name;bool minor;int registerNote,densityBias,syncopation,gate,grid;bool richChords,powerChords;};
    inline static constexpr std::array<Style,20> styles {{
        {"Hip Hop",true,72,-5,55,65,240,false,false},
        {"Detroit Hip Hop",true,76,-15,80,42,240,false,false},
        {"Milwaukee Hip Hop",true,74,12,85,42,320,false,false},
        {"Atlanta Trap",true,74,-10,70,70,240,false,false},
        {"Trap",true,76,-5,65,72,240,false,false},
        {"West Coast Hip Hop",true,72,0,70,82,240,true,false},
        {"Florida Hip Hop",true,76,5,80,52,240,false,false},
        {"Pop",false,72,5,35,83,240,true,false},
        {"Funk",false,72,10,90,35,240,true,false},
        {"Disco",false,74,5,65,60,480,true,false},
        {"Country",false,72,0,25,80,480,false,false},
        {"Rock",false,72,5,35,76,480,false,true},
        {"Indie Rock",false,74,0,45,88,240,true,false},
        {"City Pop",false,76,8,65,76,240,true,false},
        {"Soul",false,72,-5,65,90,240,true,false},
        {"70s Soul",false,72,-10,75,93,240,true,false},
        {"Boom Bap",true,72,-8,75,64,240,true,false},
        {"Ohio / Midwest Bounce",true,76,8,90,42,320,false,false},
        {"Complex Keys & Chords",false,74,15,55,92,240,true,false},
        {"Detroit / Flint Bounce",true,79,-15,90,38,240,false,false}
    }};
    inline static constexpr std::array<std::string_view,9> scaleNames {{"Genre default","Natural minor","Major","Dorian","Phrygian","Mixolydian","Minor pentatonic","Major pentatonic","Harmonic minor"}};
    struct Scale {std::array<int,7> notes;int size;bool minor;};
    static constexpr Scale scale(int id) noexcept {
        switch(id){
            case 2:return {{0,2,4,5,7,9,11},7,false};
            case 3:return {{0,2,3,5,7,9,10},7,true};
            case 4:return {{0,1,3,5,7,8,10},7,true};
            case 5:return {{0,2,4,5,7,9,10},7,false};
            case 6:return {{0,3,5,7,10,0,0},5,true};
            case 7:return {{0,2,4,7,9,0,0},5,false};
            case 8:return {{0,2,3,5,7,8,11},7,true};
            default:return {{0,2,3,5,7,8,10},7,true};
        }
    }
    static bool valid(const Options& o) noexcept {
        return o.style>=-1&&o.style<int(styles.size())&&o.scale>=0&&o.scale<int(scaleNames.size())&&o.root>=0&&o.root<12&&(o.bars==4||o.bars==8||o.bars==16)&&o.density>=0&&o.density<=100&&o.complexity>=0&&o.complexity<=100&&o.swing>=0&&o.swing<=60&&o.parts>=0&&o.parts<=2;
    }
    static bool inScale(int key,int root,int scaleId) noexcept {
        const auto s=scale(scaleId);const int pc=((key-root)%12+12)%12;
        for(int i=0;i<s.size;++i)if(s.notes[std::size_t(i)]==pc)return true;
        return false;
    }
    static std::uint64_t fingerprint(const EditableSequence& s) noexcept {
        std::uint64_t h=1469598103934665603ULL;
        for(const auto& n:s.notes)for(int v:{n.tick,n.duration,int(n.key)}){h^=std::uint64_t(v);h*=1099511628211ULL;}
        return h;
    }
    static std::string seedText(std::uint64_t seed){constexpr char hex[]="0123456789abcdef";std::string s(16,'0');for(int i=15;i>=0;--i){s[std::size_t(i)]=hex[seed&15];seed>>=4;}return s;}
    struct HarmonyPlan {std::array<int,16> degrees{};int style=0,scale=1;};
    static HarmonyPlan plan(const Options& o){
        if(!valid(o))return {};
        Random random{o.seed};HarmonyPlan p;p.style=o.style<0?random.pick(int(styles.size())):o.style;
        p.scale=o.scale==0?(styles[std::size_t(p.style)].minor?1:2):o.scale;
        const auto s=scale(p.scale);const auto& kit=styles[std::size_t(p.style)];
        const int dominant=s.size==7?4:3;
        // Four-bar harmonic sentences: tonic, departure, tension, resolution.
        // Longer forms share a harmonic theme and develop the second sentence.
        std::array<int,8> theme{};
        theme[0]=0;theme[1]=s.size==7?(kit.richChords?(random.chance(50)?1:5):(random.chance(50)?3:5)):1+random.pick(s.size-1);
        theme[2]=s.size==7?(random.chance(50)?3:1):2;theme[3]=dominant;
        theme[4]=0;theme[5]=s.size==7?(random.chance(50)?5:3):1;
        theme[6]=dominant;theme[7]=0;
        if(o.bars==4){theme[2]=dominant;theme[3]=0;}
        for(int bar=0;bar<o.bars;++bar){p.degrees[std::size_t(bar)]=theme[std::size_t(bar%8)];if(bar>=8&&bar%8==1)p.degrees[std::size_t(bar)]=s.size==7?1:2;}
        p.degrees[std::size_t(o.bars-1)]=0;return p;
    }
    static std::string progressionText(const Options& o){
        if(!valid(o))return {};
        const auto p=plan(o);const auto s=scale(p.scale);
        static constexpr const char* roman[]{"I","II","III","IV","V","VI","VII"};std::string text="Harmony: ";
        for(int bar=0;bar<o.bars;++bar){if(bar)text+=" - ";const int degree=p.degrees[std::size_t(bar)];std::string label=roman[degree];
            if(s.size==7){const int third=(s.notes[std::size_t((degree+2)%7)]+12*((degree+2)/7))-s.notes[std::size_t(degree)];if(third==3)for(auto& c:label)c=char(c-'A'+'a');}
            text+=label;
        }return text;
    }
    static bool compose(const Options& options,EditableSequence& output,int& selectedStyle,int& selectedScale){
        if(!valid(options))return false;
        const auto harmonyPlan=plan(options);const int family=harmonyPlan.style,scaleId=harmonyPlan.scale;
        const auto& kit=styles[std::size_t(family)];const auto notes=scale(scaleId);Random random{options.seed^0xa0761d6478bd642fULL};
        EditableSequence result;result.origin=2;result.scaleId=scaleId;result.root=options.root;result.minor=notes.minor;result.keyKnown=true;result.lengthTicks=options.bars*4*ticksPerBeat;
        result.name="Composed "+std::string(kit.name)+" / "+std::string(scaleNames[std::size_t(scaleId)])+" / "+seedText(options.seed);
        result.notes.reserve(512);
        const int steps=4*ticksPerBeat/kit.grid;
        std::array<std::array<bool,16>,2> rhythm{};std::array<std::array<int,16>,2> contour{};
        const int probability=std::clamp(18+options.density*55/100+kit.densityBias,8,92);
        int degree=0;
        // Compose one two-bar motif once, then reuse its rhythm and contour.
        for(int motif=0;motif<2;++motif){
            int active=0;
            for(int i=0;i<steps;++i){
                const bool off=(i*kit.grid)%ticksPerBeat!=0;
                rhythm[std::size_t(motif)][std::size_t(i)]=i==0||random.chance(probability+(off?kit.syncopation/5:-kit.syncopation/8));
                if(i==steps-1)rhythm[std::size_t(motif)][std::size_t(i)]=false;
                active+=rhythm[std::size_t(motif)][std::size_t(i)];
                const int movement=random.pick(100);degree=std::clamp(degree+(movement<24?-1:movement<48?1:movement<65?0:movement<83?-2:2),-3,5);
                contour[std::size_t(motif)][std::size_t(i)]=degree;
            }
            if(active<2)rhythm[std::size_t(motif)][std::size_t(steps/2)]=true;
        }
        int lastMelody=nearest(kit.registerNote,options.root,scaleId,72,95);std::vector<int> previousChord;
        for(int bar=0;bar<options.bars;++bar){
            const int base=bar*4*ticksPerBeat;
            auto harmony=chord(options.root,scaleId,harmonyPlan.degrees[std::size_t(bar)],kit,options.complexity,previousChord);
            if(options.parts!=1){
                const bool chopped=kit.gate<60;const int hits=chopped&&options.density>35?2:1;
                for(int hit=0;hit<hits;++hit){const int at=base+hit*2*ticksPerBeat;const int duration=chopped?ticksPerBeat*(40+random.pick(40))/100:4*ticksPerBeat-120;for(int key:harmony)add(result,at,duration,key,68+random.pick(18));}
            }
            previousChord=harmony;
            if(options.parts==2)continue;
            const int motif=bar%2;std::vector<Note> melody;melody.reserve(16);
            for(int slot=0;slot<steps;++slot){
                if(!rhythm[std::size_t(motif)][std::size_t(slot)])continue;
                const bool ending=bar==options.bars-1;
                if((ending||bar%4==3)&&slot>steps-3)continue;
                int at=base+slot*kit.grid;if((at/480)%2==1)at+=options.swing*240/100;
                int contourDegree=contour[std::size_t(motif)][std::size_t(slot)];
                if(bar>=8)contourDegree=2-contourDegree;
                if(bar%4>=2&&slot>=steps/2)contourDegree+=options.complexity>35?(bar%4==2?1:-1):0;
                const int wanted=scalePitch(72+options.root,contourDegree,notes);
                const bool strong=(slot*kit.grid)%ticksPerBeat==0;
                const int key=melodyPitch(wanted,lastMelody,options.root,scaleId,harmony,strong);
                const int duration=std::max(90,kit.grid*(kit.gate+random.pick(25))/100);
                melody.push_back({at,duration,std::uint8_t(key),std::uint8_t(80+random.pick(24)+(strong?4:0))});lastMelody=key;
            }
            if(melody.empty())melody.push_back({base,kit.grid,std::uint8_t(lastMelody),90});
            if(bar==options.bars-1){melody.back().key=std::uint8_t(72+options.root);melody.back().duration=base+4*ticksPerBeat-melody.back().tick-60;lastMelody=melody.back().key;}
            for(std::size_t i=0;i<melody.size();++i){auto n=melody[i];const int end=i+1<melody.size()?melody[i+1].tick:base+4*ticksPerBeat;n.duration=std::min(n.duration,end-n.tick);if(n.duration>0)result.notes.push_back(n);}
        }
        if(result.notes.empty()||!result.finish())return false;
        selectedStyle=family;selectedScale=scaleId;output=std::move(result);return true;
    }
private:
    struct Random {
        std::uint64_t state;
        std::uint64_t next() noexcept {auto z=(state+=0x9e3779b97f4a7c15ULL);z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;z=(z^(z>>27))*0x94d049bb133111ebULL;return z^(z>>31);}
        int pick(int bound) noexcept {return int(next()%std::uint64_t(bound));}
        bool chance(int percent) noexcept {return pick(100)<std::clamp(percent,0,100);}
    };
    static int nearest(int wanted,int root,int id,int low,int high){int best=low,distance=1000;for(int key=low;key<=high;++key)if(inScale(key,root,id)&&std::abs(key-wanted)<distance){best=key;distance=std::abs(key-wanted);}return best;}
    static int scalePitch(int tonic,int degree,const Scale& s){int octave=0;while(degree<0){degree+=s.size;--octave;}return tonic+s.notes[std::size_t(degree%s.size)]+12*(octave+degree/s.size);}
    static int melodyPitch(int wanted,int previous,int root,int id,const std::vector<int>& harmony,bool strong){
        int best=72,cost=10000;
        for(int key=72;key<=95;++key){if(!inScale(key,root,id))continue;if(strong&&std::none_of(harmony.begin(),harmony.end(),[&](int chordKey){return key%12==chordKey%12;}))continue;
            const int movement=std::abs(key-previous);const int candidate=std::abs(key-wanted)*3+movement*2+std::max(0,movement-7)*5;
            if(candidate<cost){best=key;cost=candidate;}
        }return best;
    }
    static void add(EditableSequence& s,int at,int duration,int key,int velocity){if(at>=0&&at<s.lengthTicks&&key>=0&&key<=127&&duration>0)s.notes.push_back({at,std::min(duration,s.lengthTicks-at),std::uint8_t(key),std::uint8_t(std::clamp(velocity,1,127))});}
    static std::vector<int> chord(int root,int id,int degree,const Style& kit,int complexity,const std::vector<int>& previous){
        const auto s=scale(id);const int tonic=48+root;std::vector<int> raw{scalePitch(tonic,degree,s)};
        if(s.size==7){if(!kit.powerChords)raw.push_back(scalePitch(tonic,degree+2,s));raw.push_back(scalePitch(tonic,degree+4,s));if(kit.richChords&&complexity>50)raw.push_back(scalePitch(tonic,degree+6,s));}
        else {const int first=raw.front();if(!kit.powerChords)for(int interval:{3,4,5})if(inScale(first+interval,root,id)){raw.push_back(first+interval);break;}for(int interval:{7,6,8,5})if(inScale(first+interval,root,id)&&std::find(raw.begin(),raw.end(),first+interval)==raw.end()){raw.push_back(first+interval);break;}}
        std::sort(raw.begin(),raw.end());std::vector<int> best;int bestCost=100000;
        // Compare whole inversions, preserving distinct chord voices.
        for(std::size_t inversion=0;inversion<raw.size();++inversion)for(int octave=-3;octave<=1;++octave){
            auto candidate=raw;for(std::size_t i=0;i<inversion;++i)candidate[i]+=12;for(auto& key:candidate)key+=octave*12;std::sort(candidate.begin(),candidate.end());if(candidate.front()<44||candidate.back()>68)continue;
            int cost=0;for(std::size_t i=0;i<candidate.size();++i)cost+=previous.empty()?std::abs(candidate[i]-(48+root+int(i)*4)):std::abs(candidate[i]-previous[std::min(i,previous.size()-1)]);
            if(cost<bestCost){bestCost=cost;best=std::move(candidate);}
        }
        if(best.empty()){for(int key:raw){while(key>68)key-=12;while(key<44)key+=12;best.push_back(key);}std::sort(best.begin(),best.end());}
        return best;
    }
};
}
