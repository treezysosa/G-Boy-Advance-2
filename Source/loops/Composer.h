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
    static bool compose(const Options& options,EditableSequence& output,int& selectedStyle,int& selectedScale){
        if(!valid(options))return false;
        Random random{options.seed};const int family=options.style<0?random.pick(int(styles.size())):options.style;
        const auto& kit=styles[std::size_t(family)];const int scaleId=options.scale==0?(kit.minor?1:2):options.scale;const auto notes=scale(scaleId);
        EditableSequence result;result.origin=2;result.scaleId=scaleId;result.root=options.root;result.minor=notes.minor;result.keyKnown=true;result.lengthTicks=options.bars*4*ticksPerBeat;
        result.name="Composed "+std::string(kit.name)+" / "+std::string(scaleNames[std::size_t(scaleId)])+" / "+seedText(options.seed);
        result.notes.reserve(512);
        const int steps=4*ticksPerBeat/kit.grid;
        std::array<std::array<bool,16>,2> rhythm{};std::array<std::array<int,16>,2> contour{};
        const int probability=std::clamp(18+options.density*55/100+kit.densityBias,8,92);
        for(int motif=0;motif<2;++motif){
            int active=0,degree=random.pick(notes.size);
            for(int i=0;i<steps;++i){const bool off=(i*kit.grid)%ticksPerBeat!=0;const int weight=probability+(off?kit.syncopation/5:-kit.syncopation/8);rhythm[std::size_t(motif)][std::size_t(i)]=random.chance(weight);active+=rhythm[std::size_t(motif)][std::size_t(i)];degree+=random.pick(options.complexity>65?7:5)-(options.complexity>65?3:2);contour[std::size_t(motif)][std::size_t(i)]=degree;}
            if(active<2){rhythm[std::size_t(motif)][0]=true;rhythm[std::size_t(motif)][std::size_t(std::min(steps-1,steps/2+1))]=true;}
        }
        int chordDegree=0,lastMelody=nearest(kit.registerNote,options.root,scaleId,72,95);std::vector<int> previousChord;
        for(int bar=0;bar<options.bars;++bar){
            if(bar>0){
                // Generic functional degree motion and cadences, not stored songs.
                const int move=random.pick(100);
                if(bar==options.bars-1)chordDegree=random.chance(55)?0:notes.size-1;
                else if(move<22)chordDegree=0;
                else if(move<52)chordDegree=(chordDegree+3)%notes.size;
                else if(move<78)chordDegree=(chordDegree+4)%notes.size;
                else chordDegree=random.pick(notes.size);
            }
            const int base=bar*4*ticksPerBeat;
            auto harmony=chord(options.root,scaleId,chordDegree,kit,options.complexity,previousChord);
            if(options.parts!=1){
                const bool chopped=kit.gate<60;const int hits=chopped&&options.density>35?2:1;
                for(int hit=0;hit<hits;++hit){const int at=base+hit*2*ticksPerBeat;const int duration=chopped?ticksPerBeat*(35+random.pick(45))/100:(hits==1?4*ticksPerBeat-120:2*ticksPerBeat-120);for(int key:harmony)add(result,at,duration,key,66+random.pick(22));}
            }
            previousChord=harmony;
            if(options.parts==2)continue;
            const int motif=(bar%4==3||bar%4==1)?1:0;std::vector<Note> melody;melody.reserve(20);
            for(int slot=0;slot<steps;++slot){
                bool play=rhythm[std::size_t(motif)][std::size_t(slot)];
                if(bar>=2&&random.chance(options.complexity/3))play=!play;
                if(!play)continue;
                int at=base+slot*kit.grid;
                if((at/480)%2==1)at+=options.swing*240/100;
                if(options.complexity>35&&slot>0)at+=random.pick(25)-12;
                at=std::clamp(at,base,base+4*ticksPerBeat-90);
                int key;
                if(slot==0||random.chance(70-options.complexity/3)){
                    key=harmony[std::size_t(random.pick(int(harmony.size())))];while(key<kit.registerNote-3)key+=12;
                    key=nearest(key,options.root,scaleId,72,95);
                }else{
                    int degree=contour[std::size_t(motif)][std::size_t(slot)]+chordDegree;while(degree<0)degree+=notes.size;
                    key=72+options.root+notes.notes[std::size_t(degree%notes.size)]+12*((degree/notes.size)%2);
                    key=nearest(key,options.root,scaleId,72,95);
                }
                if(bar%4==3&&slot>=steps-3)key=nearest(72+options.root,options.root,scaleId,72,95);
                if(std::abs(key-lastMelody)>12&&random.chance(70))key=nearest((key+lastMelody)/2,options.root,scaleId,72,95);
                const int duration=std::max(90,kit.grid*(kit.gate+random.pick(30))/100);
                melody.push_back({at,duration,std::uint8_t(key),std::uint8_t(76+random.pick(29)+(slot==0?4:0))});lastMelody=key;
            }
            if(melody.empty())melody.push_back({base,kit.grid,std::uint8_t(lastMelody),90});
            std::sort(melody.begin(),melody.end(),[](auto a,auto b){return a.tick<b.tick;});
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
    static void add(EditableSequence& s,int at,int duration,int key,int velocity){if(at>=0&&at<s.lengthTicks&&key>=0&&key<=127&&duration>0)s.notes.push_back({at,std::min(duration,s.lengthTicks-at),std::uint8_t(key),std::uint8_t(std::clamp(velocity,1,127))});}
    static std::vector<int> chord(int root,int id,int degree,const Style& kit,int complexity,const std::vector<int>& previous){
        const auto s=scale(id);const int tonic=48+root+s.notes[std::size_t(degree%s.size)];std::vector<int> pcs{tonic};
        if(!kit.powerChords){for(int interval:{3,4,5})if(inScale(tonic+interval,root,id)){pcs.push_back(tonic+interval);break;}}
        for(int interval:{7,6,8,5})if(inScale(tonic+interval,root,id)&&std::find(pcs.begin(),pcs.end(),tonic+interval)==pcs.end()){pcs.push_back(tonic+interval);break;}
        if(kit.richChords&&complexity>50)for(int interval:{10,11})if(inScale(tonic+interval,root,id)){pcs.push_back(tonic+interval);break;}
        for(auto& key:pcs){while(key>68)key-=12;while(key<44)key+=12;}
        std::sort(pcs.begin(),pcs.end());pcs.erase(std::unique(pcs.begin(),pcs.end()),pcs.end());
        if(!previous.empty())for(auto& key:pcs){int best=key,cost=1000;for(int shift:{-12,0,12}){const int candidate=key+shift;if(candidate<44||candidate>68)continue;int distance=1000;for(int old:previous)distance=std::min(distance,std::abs(old-candidate));if(distance<cost){best=candidate;cost=distance;}}key=best;}
        std::sort(pcs.begin(),pcs.end());pcs.erase(std::unique(pcs.begin(),pcs.end()),pcs.end());return pcs;
    }
};
}
