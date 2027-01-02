#pragma once
#include "EditableSequence.h"
#include "ComposerBasis.h"
#include <array>
#include <string_view>
#include <span>

namespace gba::loops {
// Original procedural MIDI composition. Control thread only: no models,
// recordings, source phrases, network calls or audio-thread entry points.
class Composer {
public:
    struct Options {
        int style=19,scale=0,root=0,bars=8,density=45,complexity=55,swing=0,parts=0;
        int feel=-1,lowOctave=5,highOctave=6,variation=100;
        bool lockChords=false;
        std::uint64_t seed=1;bool lockSeed=false;
        bool operator==(const Options&) const = default;
    };
    struct Style {std::string_view name;bool minor;int registerNote,densityBias,syncopation,gate,grid;bool richChords,powerChords;};
    inline static constexpr std::array<Style,21> styles {{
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
        {"Detroit / Flint Bounce",true,79,-15,90,38,240,false,false},
        {"Dark Trap",true,72,-12,45,88,320,false,false}
    }};
    inline static constexpr std::array<std::string_view,9> scaleNames {{"Genre default","Natural minor","Major","Dorian","Phrygian","Mixolydian","Minor pentatonic","Major pentatonic","Harmonic minor"}};
    inline static constexpr std::array<std::string_view,4> milwaukeeFeels {{"Triplet Bounce","Clipped Keys","Bell Replies","Chord Pocket"}};
    inline static constexpr std::array<std::string_view,8> flintFeels {{"Classic Bounce","Hammer Keys","Bell Cuts","Minor Stabs","Pedal Keys","Octave Bounce","Suspended Replies","Bell Runs"}};
    inline static constexpr std::array<std::string_view,4> floridaFeels {{"Classic","Suspended Keys","Rolled Ninths","Soul Voicings"}};
    inline static constexpr std::array<std::string_view,4> detroitFeels {{"Classic","Rolled Minor","Octave Replies","Pocket Stabs"}};
    inline static constexpr std::array<std::string_view,4> westCoastFeels {{"Classic","Minor Sevenths","Held Ninths","Answer Keys"}};
    inline static constexpr std::array<std::string_view,4> darkFeels {{"Classic","Pedal Shadows","High Bell Runs","Suspended Answers"}};
    static std::span<const std::string_view> feelNames(int style) noexcept {
        if(style==20)return darkFeels;if(style==5)return westCoastFeels;if(style==19)return flintFeels;if(style==1)return detroitFeels;if(style==6)return floridaFeels;return milwaukeeFeels;
    }
    static void setStyle(Options& o,int style) noexcept {o.style=style;if(o.feel>=int(feelNames(style).size()))o.feel=-1;}
    static int selectedDarkFeel(const Options& o) noexcept {Random r{o.seed^0x27a1b4ce9f605d83ULL};return o.feel<0?r.pick(int(darkFeels.size())):o.feel;}
    static int selectedWestCoastFeel(const Options& o) noexcept {Random r{o.seed^0x3d8c1476e59ab20fULL};return o.feel<0?r.pick(int(westCoastFeels.size())):o.feel;}
    static int selectedDetroitFeel(const Options& o) noexcept {Random r{o.seed^0x6b5ad980d172e34fULL};return o.feel<0?r.pick(int(detroitFeels.size())):o.feel;}
    static int selectedFloridaFeel(const Options& o) noexcept {Random r{o.seed^0x9a827ebf15c302d1ULL};return o.feel<0?r.pick(int(floridaFeels.size())):o.feel;}
    static int milwaukeeFeel(std::uint64_t seed) noexcept {Random r{seed^0xd1b54a32d192ed03ULL};return r.pick(int(milwaukeeFeels.size()));}
    static int selectedFeel(const Options& o) noexcept {return o.feel<0?milwaukeeFeel(o.seed):o.feel;}
    static int flintFeel(std::uint64_t seed) noexcept {Random r{seed^0x8ebc6af09c88c6e3ULL};return r.pick(int(flintFeels.size()));}
    static int selectedFlintFeel(const Options& o) noexcept {return o.feel<0?flintFeel(o.seed):o.feel;}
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
        return o.style>=-1&&o.style<int(styles.size())&&o.scale>=0&&o.scale<int(scaleNames.size())&&o.root>=0&&o.root<12&&(o.bars==4||o.bars==8||o.bars==16)&&o.density>=0&&o.density<=100&&o.complexity>=0&&o.complexity<=100&&o.swing>=0&&o.swing<=60&&o.parts>=0&&o.parts<=2&&o.feel>=-1&&o.feel<=(o.style==19?7:3)&&o.lowOctave>=2&&o.highOctave<=7&&o.lowOctave<=o.highOctave&&o.variation>=0&&o.variation<=100&&(!o.lockChords||o.parts==0);
    }
    static bool inScale(int key,int root,int scaleId) noexcept {
        const auto s=scale(scaleId);const int pc=((key-root)%12+12)%12;
        for(int i=0;i<s.size;++i)if(s.notes[std::size_t(i)]==pc)return true;
        return false;
    }
    static bool validBasis(const ComposerBasis& b){if(!b.valid())return false;for(const auto* part:{&b.chords,&b.melody})for(auto n:*part)if(!inScale(n.key,b.root,b.scaleId))return false;return true;}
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
        const int floridaFeel=p.style==6?selectedFloridaFeel(o):-1;
        const int detroitFeel=p.style==1?selectedDetroitFeel(o):-1;
        const int westFeel=p.style==5?selectedWestCoastFeel(o):-1;
        const int darkFeel=p.style==20?selectedDarkFeel(o):-1;
        if(floridaFeel==2&&o.scale==0)p.scale=3; // Supplied Cm9/Gm9 voicings use Dorian's natural sixth.
        const auto s=scale(p.scale);const auto& kit=styles[std::size_t(p.style)];
        const int dominant=s.size==7?4:3;
        // Four-bar harmonic sentences: tonic, departure, tension, resolution.
        // Longer forms share a harmonic theme and develop the second sentence.
        std::array<int,8> theme{};
        theme[0]=0;theme[1]=s.size==7?(kit.richChords?(random.chance(50)?1:5):(random.chance(50)?3:5)):1+random.pick(s.size-1);
        theme[2]=s.size==7?(random.chance(50)?3:1):2;theme[3]=dominant;
        theme[4]=0;theme[5]=s.size==7?(random.chance(50)?5:3):1;
        theme[6]=dominant;theme[7]=0;
        if(detroitFeel>0){const int fourth=s.size==7?3:2,sixth=s.size==7?5:3;
            if(detroitFeel==1)theme={0,0,fourth,dominant,0,sixth,dominant,0};
            if(detroitFeel==2)theme={0,0,sixth,fourth,0,sixth,dominant,0};
            if(detroitFeel==3)theme={0,0,sixth,dominant,0,0,sixth,0};}
        if(floridaFeel>0){
            const int fourth=s.size==7?3:2,sixth=s.size==7?5:3;
            if(floridaFeel==1)theme={0,0,0,0,0,0,0,0};
            if(floridaFeel==2)theme={0,0,dominant,dominant,0,0,dominant,0};
            if(floridaFeel==3)theme={0,fourth,dominant,0,0,sixth,fourth,0};
        }
        if(p.style==20){const int sixth=s.size==7?5:3,fourth=s.size==7?3:2;
            theme=random.chance(50)?std::array<int,8>{0,0,sixth,sixth,fourth,fourth,dominant,0}:std::array<int,8>{0,0,0,0,sixth,sixth,dominant,0};}
        if(p.style==2&&selectedFeel(o)!=0){
            const int sixth=s.size==7?5:3,fourth=s.size==7?3:2;
            // Original short harmonic sentences with tonic returns and a
            // contrasting reply. Only the Milwaukee family uses these rules.
            const std::array<std::array<int,8>,4> sentences {{{0,0,sixth,dominant,0,fourth,dominant,0},
                {0,sixth,0,dominant,0,0,fourth,0},{0,0,fourth,sixth,0,sixth,dominant,0},
                {0,sixth,fourth,0,0,fourth,dominant,0}}};
            theme=sentences[std::size_t(random.pick(int(sentences.size())))];
        }
        if(p.style==19&&selectedFlintFeel(o)>0&&selectedFlintFeel(o)<4){
            const int sixth=s.size==7?5:3,fourth=s.size==7?3:2;
            // Original pedal-centered sentences with short departures and
            // a four/eight-bar return. No source-channel phrases are used.
            const std::array<std::array<int,8>,4> sentences {{{0,0,fourth,dominant,0,0,sixth,0},
                {0,0,sixth,dominant,0,fourth,dominant,0},{0,fourth,0,dominant,0,sixth,dominant,0},
                {0,sixth,0,dominant,0,fourth,dominant,0}}};
            theme=sentences[std::size_t(random.pick(int(sentences.size())))];
        }
        const int flintFeel=p.style==19?selectedFlintFeel(o):-1;
        if(flintFeel>=4){
            // Pedal-centered minor/suspended colours and a two-bar answer.
            const int sixth=s.size==7?5:3;
            theme=flintFeel==5?std::array<int,8>{0,0,sixth,0,0,0,sixth,0}:std::array<int,8>{0,0,0,0,0,0,0,0};
        }
        if(westFeel>0){const int start=westFeel==1?(s.size==7?4:3):westFeel==2?(s.size==7?5:3):(s.size==7?3:2);theme={start,0,start,0,start,0,start,0};}
        if(darkFeel>0){const int sixth=s.size==7?5:3,fourth=s.size==7?3:2,seventh=s.size==7?6:4;
            if(darkFeel==1)theme={0,0,0,0,sixth,sixth,seventh,0};
            if(darkFeel==2)theme={0,0,sixth,sixth,0,0,sixth,0};
            if(darkFeel==3)theme={fourth,fourth,0,0,fourth,fourth,0,0};}
        if(o.bars==4){if(floridaFeel!=1&&detroitFeel<=0&&flintFeel<4&&westFeel<=0&&darkFeel<=0)theme[2]=dominant;theme[3]=0;}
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
    static bool compose(const Options& options,EditableSequence& output,int& selectedStyle,int& selectedScale,const ComposerBasis* previous=nullptr,ComposerBasis* produced=nullptr){
        if(!valid(options))return false;
        auto request=options;
        if((options.style==6||options.style==1||options.style==19||options.style==5||options.style==20)&&options.feel<0&&previous&&validBasis(*previous)&&previous->style==options.style&&previous->root==options.root&&previous->bars==options.bars&&(options.variation<100||options.lockChords))request.feel=std::max(0,previous->feel);
        auto harmonyPlan=plan(request);
        if(options.lockChords){
            if(!previous||!validBasis(*previous)||previous->chords.empty()||previous->root!=options.root||previous->bars!=options.bars||(options.scale!=0&&options.scale!=previous->scaleId))return false;
            harmonyPlan.scale=previous->scaleId;
        }
        const int family=harmonyPlan.style,scaleId=harmonyPlan.scale;
        auto kit=styles[std::size_t(family)];const auto notes=scale(scaleId);Random random{options.seed^0xa0761d6478bd642fULL};
        if(family==20&&random.chance(50))kit.grid=480;
        const bool flint=family==19;
        const int floridaFeel=family==6?selectedFloridaFeel(request):-1;const bool florida=floridaFeel>0;
        const int detroitFeel=family==1?selectedDetroitFeel(request):-1;const bool detroit=detroitFeel>0;
        const int feel=family==2?selectedFeel(options):flint?selectedFlintFeel(request):-1;
        const bool flintReference=flint&&feel>=4;
        const int darkFeel=family==20?selectedDarkFeel(request):-1;const bool dark=darkFeel>0;
        const int westFeel=family==5?selectedWestCoastFeel(request):-1;const bool west=westFeel>0;
        const int low=(options.lowOctave+1)*12,high=(options.highOctave+2)*12-1;
        ComposerBasis basis;basis.style=family;basis.scaleId=scaleId;basis.root=options.root;basis.bars=options.bars;basis.feel=family==6?floridaFeel:feel;
        if(family==1)basis.feel=detroitFeel;
        if(family==5)basis.feel=westFeel;
        if(family==20)basis.feel=darkFeel;
        if(dark){kit.grid=480;kit.gate=90;kit.richChords=false;kit.densityBias=-15;}
        if(west){kit.grid=480;kit.gate=92;kit.richChords=true;kit.densityBias=-18;}
        if(florida){kit.grid=480;kit.gate=92;kit.richChords=floridaFeel>=2;kit.densityBias=-22;}
        if(detroit){kit.grid=480;kit.gate=80;kit.richChords=detroitFeel<=2;kit.densityBias=-12;}
        if(flintReference){kit.grid=480;kit.gate=90;kit.densityBias=-15;kit.richChords=false;}
        if(flint){
            if(feel==1){kit.grid=240;kit.gate=30;kit.densityBias=-9;kit.syncopation=95;}
            if(feel==2){kit.grid=480;kit.gate=40;kit.densityBias=-14;kit.registerNote=84;}
            if(feel==3){kit.grid=240;kit.gate=45;kit.densityBias=-18;kit.syncopation=95;kit.registerNote=76;}
        }else{
            if(feel==1){kit.grid=240;kit.gate=32;kit.densityBias=-6;kit.syncopation=90;}
            if(feel==2){kit.grid=480;kit.gate=72;kit.densityBias=-16;kit.registerNote=84;}
            if(feel==3){kit.grid=240;kit.gate=44;kit.densityBias=-10;kit.syncopation=90;}
        }
        EditableSequence result;result.origin=2;result.scaleId=scaleId;result.root=options.root;result.minor=notes.minor;result.keyKnown=true;result.lengthTicks=options.bars*4*ticksPerBeat;
        result.name="Composed "+std::string(kit.name);
        if(feel>=0)result.name+=" / "+std::string(feelNames(family)[std::size_t(feel)]);
        if(family==6)result.name+=" / "+std::string(floridaFeels[std::size_t(floridaFeel)]);
        if(family==20)result.name+=" / "+std::string(darkFeels[std::size_t(darkFeel)]);
        if(family==5)result.name+=" / "+std::string(westCoastFeels[std::size_t(westFeel)]);
        if(family==1)result.name+=" / "+std::string(detroitFeels[std::size_t(detroitFeel)]);
        result.name+=" / "+std::string(scaleNames[std::size_t(scaleId)])+" / "+seedText(options.seed);
        result.notes.reserve(512);
        const int steps=4*ticksPerBeat/kit.grid;
        std::array<std::array<bool,16>,2> rhythm{};std::array<std::array<int,16>,2> contour{};
        const int probability=std::clamp(18+options.density*55/100+kit.densityBias,8,92);
        const int floridaContour=florida?random.pick(5)-2:0,floridaAnswer=florida?random.pick(3)-1:0;
        const int detroitContour=detroit?random.pick(5)-2:0,detroitAnswer=detroit?random.pick(3)-1:0;
        const int flintContour=flintReference?random.pick(5)-2:0;
        const int westContour=west?random.pick(5)-2:0;
        const int darkContour=dark?random.pick(5)-2:0;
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
                if(detroit){
                    const std::array<int,8> figure{0,2,4,1,6,4,2,1};
                    contour[std::size_t(motif)][std::size_t(i)]=figure[std::size_t((i+motif)%8)]+detroitContour+(motif?detroitAnswer:0);
                    const int activity=random.pick(100);const bool cell=detroitFeel==1?(i==2||i==6):detroitFeel==2?(i==2||i==4||i==6):(i==4||i==5||i==7);
                    rhythm[std::size_t(motif)][std::size_t(i)]=i==0||(cell&&activity<25+options.density)||(options.density>70&&(i==1||i==5));
                }
                if(west){
                    const std::array<int,8> shape{0,2,4,2,1,4,2,0};
                    contour[std::size_t(motif)][std::size_t(i)]=shape[std::size_t((i+motif)%8)]+westContour;
                    const bool cell=westFeel==1?(i==3||i==6):westFeel==2?(i==4||i==6):(i==2||i==4||i==6);
                    rhythm[std::size_t(motif)][std::size_t(i)]=i==0||(cell&&random.chance(35+options.density))||(options.density>70&&i==5);
                }
                if(florida){
                    const std::array<int,8> figure{0,2,4,2,1,4,2,0};
                    contour[std::size_t(motif)][std::size_t(i)]=figure[std::size_t((i+motif)%8)]+floridaContour+(motif?floridaAnswer:0);
                    rhythm[std::size_t(motif)][std::size_t(i)]=i==0||i==4||(floridaFeel==2?i==2:i==6);
                    if(options.density>70&&i==5)rhythm[std::size_t(motif)][std::size_t(i)]=true;
                }
                if(family==20){
                    // Develop a repeated minor figure over two-bar pedal beds.
                    // The supplied Dark MIDI examples use straight or triplet
                    // cells with neighboring replies and deliberate space.
                    const std::array<int,8> figure{0,1,2,0,4,2,1,0};
                    contour[std::size_t(motif)][std::size_t(i)]=figure[std::size_t((i+(motif?2:0))%8)]+(motif&&options.complexity>65?1:0);
                    rhythm[std::size_t(motif)][std::size_t(i)]=i<4||(i%4==0)||(i<steps-2&&random.chance(options.density/2));
                }
                if(dark){
                    const std::array<int,8> bells{0,1,2,4,0,1,2,4},answers{0,0,2,1,4,2,1,0};
                    contour[std::size_t(motif)][std::size_t(i)]=(darkFeel==2?bells[std::size_t(i)]:answers[std::size_t((i+motif)%8)])+darkContour;
                    const bool cell=darkFeel==1?(i==1||i==6):darkFeel==2?(i<4||motif==0):(i==4||i==5||i==6||i==7);
                    rhythm[std::size_t(motif)][std::size_t(i)]=i==0||(cell&&random.chance(40+options.density))||(options.density>75&&i==2);
                }
                if(family==2&&feel>0){
                    // Phrase pockets leave room for a vocal; repeated attacks
                    // and neighboring replies develop a two-bar figure.
                    const bool pocket=feel==2?(i==3||i==steps-1):(i==7||i>=steps-2);
                    if(pocket)rhythm[std::size_t(motif)][std::size_t(i)]=false;
                    else if(i>0&&i%4==1&&rhythm[std::size_t(motif)][std::size_t(i-1)]&&random.chance(35+options.density/2))rhythm[std::size_t(motif)][std::size_t(i)]=true;
                    if(i>0&&i%4!=0&&random.chance(65))contour[std::size_t(motif)][std::size_t(i)]=contour[std::size_t(motif)][std::size_t(i-1)]+(i%4==2?(random.chance(50)?1:-1):0);
                }
                if(flint&&feel>0&&!flintReference){
                    const bool pocket=feel==2?(i==3||i==steps-1):feel==3?(i%4==3):(i==6||i==7||i>=steps-2);
                    if(pocket)rhythm[std::size_t(motif)][std::size_t(i)]=false;
                    if(feel==1&&!pocket&&i%4==1&&rhythm[std::size_t(motif)][std::size_t(i-1)])rhythm[std::size_t(motif)][std::size_t(i)]=random.chance(45+options.density/2);
                    if(i%4==0)contour[std::size_t(motif)][std::size_t(i)]=random.pick(3)-1;
                    else if(i%4==1)contour[std::size_t(motif)][std::size_t(i)]=contour[std::size_t(motif)][std::size_t(i-1)];
                    else if(i%4==2)contour[std::size_t(motif)][std::size_t(i)]=contour[std::size_t(motif)][std::size_t(i-1)]+(random.chance(50)?1:-1);
                }
                if(flintReference){
                    const std::array<int,8> bells=motif==0?std::array<int,8>{0,1,2,4,4,2,1,0}:std::array<int,8>{4,2,1,0,1,2,1,0};
                    const std::array<int,8> replies{0,2,0,0,1,0,2,0};
                    contour[std::size_t(motif)][std::size_t(i)]=(feel==7?bells[std::size_t(i)]:feel==4?(i<4?0:5):replies[std::size_t(i)])+flintContour;
                    const bool core=feel==4?(i==0||i==2):feel==5?(i==0||i==1||i==2):feel==6?(i==0||i==5):(motif==0?i<4:i>=4);
                    const bool extra=feel==4?i==4:feel==5?i==6:feel==6?i==3:i==4;
                    rhythm[std::size_t(motif)][std::size_t(i)]=i==0||(core&&random.chance(55+options.density))||(extra&&random.chance(options.density));
                }
            }
            if(feel>0||detroit||west||dark){active=0;for(int i=0;i<steps;++i)active+=rhythm[std::size_t(motif)][std::size_t(i)];}
            if(active<2)rhythm[std::size_t(motif)][std::size_t(steps/2)]=true;
        }
        std::array<int,2> chordReplies {2*ticksPerBeat,2*ticksPerBeat};
        if(feel>0&&!flintReference){const std::array<int,6> offsets=flint?std::array<int,6>{720,1440,2160,2640,2880,3120}:std::array<int,6>{1200,1440,1680,2160,2400,2640};for(auto& reply:chordReplies)reply=offsets[std::size_t(random.pick(int(offsets.size())))];}
        int lastMelody=nearest(kit.registerNote+low-72,options.root,scaleId,low,high);std::vector<int> previousChord;
        for(int bar=0;bar<options.bars;++bar){
            const int base=bar*4*ticksPerBeat;
            auto harmony=chord(options.root,scaleId,harmonyPlan.degrees[std::size_t(bar)],kit,(florida||detroit)?std::max(60,options.complexity):options.complexity,previousChord);
            if(detroit&&detroitFeel==1&&notes.size==7){int ninth=scalePitch(48+options.root,harmonyPlan.degrees[std::size_t(bar)]+8,notes);while(ninth>68)ninth-=12;while(ninth<44)ninth+=12;if(std::find(harmony.begin(),harmony.end(),ninth)==harmony.end())harmony.push_back(ninth);}
            if(detroit&&detroitFeel==2){const int pc=(options.root+notes.notes[std::size_t(harmonyPlan.degrees[std::size_t(bar)])])%12;int lower=44;while(lower%12!=pc)++lower;for(int key:{lower,lower+12})if(std::find(harmony.begin(),harmony.end(),key)==harmony.end())harmony.push_back(key);}
            if(detroit)std::sort(harmony.begin(),harmony.end());
            if(florida&&notes.size==7){
                int ninth=scalePitch(48+options.root,harmonyPlan.degrees[std::size_t(bar)]+8,notes);while(ninth>68)ninth-=12;while(ninth<44)ninth+=12;
                if(std::find(harmony.begin(),harmony.end(),ninth)==harmony.end())harmony.push_back(ninth);
                if(options.complexity>75){const int upper=*std::min_element(harmony.begin(),harmony.end())+12;if(upper<=68&&std::find(harmony.begin(),harmony.end(),upper)==harmony.end())harmony.push_back(upper);}
                std::sort(harmony.begin(),harmony.end());
            }
            if(options.lockChords){
                harmony.clear();for(auto n:previous->chords)if(n.tick>=base&&n.tick<base+3840){basis.chords.push_back(n);result.notes.push_back(n);if(std::find(harmony.begin(),harmony.end(),n.key)==harmony.end())harmony.push_back(n.key);}
                if(harmony.empty())return false;
            }else if(options.parts!=1&&dark){
                // Long low pedal notes and upper chord responses are separate
                // from the short high-register melody, matching the supplied roles.
                if(darkFeel<3&&bar%2==0){int bass=24+options.root;add(result,base,7680,bass,72+random.pick(12));basis.chords.push_back(result.notes.back());}
                const int hits=darkFeel==1?1:darkFeel==2?2:(bar%2?1:2);
                for(int hit=0;hit<hits;++hit){
                    const int offset=darkFeel==1?0:darkFeel==2?hit*1920:bar%2?1920:hit*1440;
                    const int held=(darkFeel==1?3840:darkFeel==2?1920:bar%2?1920:hit?4320:1440)-random.pick(9)*10;
                    const int degree=harmonyPlan.degrees[std::size_t(bar)];
                    const int third=darkFeel==1?(bar%2?1:2):darkFeel==2?(hit==0?1:2):(bar%2||hit?2:1);
                    harmony.clear();for(int interval:{0,third,4}){int key=scalePitch(48+options.root,degree+interval,notes);while(key>68)key-=12;while(key<44)key+=12;if(std::find(harmony.begin(),harmony.end(),key)==harmony.end())harmony.push_back(key);}
                    if(options.complexity>75){int key=scalePitch(48+options.root,degree+6,notes);while(key>68)key-=12;while(key<44)key+=12;if(std::find(harmony.begin(),harmony.end(),key)==harmony.end())harmony.push_back(key);}
                    std::sort(harmony.begin(),harmony.end());for(int key:harmony){add(result,base+offset,held,key,74+random.pick(18));basis.chords.push_back(result.notes.back());}
                }
            }else if(options.parts!=1&&west){
                const int hits=westFeel==2?(bar%2?1:2):2;
                for(int hit=0;hit<hits;++hit){
                    const int offset=westFeel==2?(bar%2?1920:hit*1440):bar%2?(westFeel==3?hit*1920:0):hit*1440;
                    if(westFeel==1&&bar%2&&hit>0)break;
                    const int held=(westFeel==2?(bar%2?1920:hit?4320:1440):bar%2?(westFeel==3?1920:3840):hit?2400:1440)-random.pick(9)*10;
                    int chordDegree=harmonyPlan.degrees[std::size_t(bar)];
                    if(bar%2==0&&hit==1)chordDegree=westFeel==1?(notes.size==7?5:3):0;
                    if(westFeel==3&&bar%2&&hit==1)chordDegree=notes.size==7?5:3;
                    harmony=chord(options.root,scaleId,chordDegree,kit,std::max(60,options.complexity),previousChord);
                    if(westFeel>=2&&notes.size==7){int ninth=scalePitch(48+options.root,chordDegree+8,notes);while(ninth>68)ninth-=12;while(ninth<44)ninth+=12;if(std::find(harmony.begin(),harmony.end(),ninth)==harmony.end())harmony.push_back(ninth);}
                    std::sort(harmony.begin(),harmony.end());for(int key:harmony){add(result,base+offset,held,key,72+random.pick(20));basis.chords.push_back(result.notes.back());}
                }
            }else if(options.parts!=1&&flintReference){
                // The new Flint feels keep long pedal bass separate from the
                // upper chord attacks, rather than chopping the entire texture.
                if(bar%4==0)for(int key:{24+options.root,36+options.root}){add(result,base,4*3840,key,70+random.pick(12));basis.chords.push_back(result.notes.back());}
                const int hits=feel==6?(bar%2?2:1):feel==5?(bar%2?1:2):(bar%2?1:3);
                for(int hit=0;hit<hits;++hit){
                    const int offset=feel==6?(bar%2?(hit?2400:960):0):bar%2?1920:hit*(feel==5?2880:1440);
                    const int held=(feel==6?(bar%2?1440:4800):bar%2?1920:feel==5?2880:hit==2?2880:1440)-random.pick(9)*10;
                    const int degree=harmonyPlan.degrees[std::size_t(bar)];
                    const int third=feel==5?2:feel==6?(bar%2?1:2):(bar%2||hit==1?1:2);
                    const int fifth=(feel==4||feel==7)&&(bar%2||hit==2)?5:feel==6&&bar%2&&hit==1?5:4;
                    harmony.clear();for(int interval:{0,third,fifth}){int key=scalePitch(48+options.root,degree+interval,notes);while(key>71)key-=12;while(key<48)key+=12;if(std::find(harmony.begin(),harmony.end(),key)==harmony.end())harmony.push_back(key);}
                    if(options.complexity>75){int key=scalePitch(48+options.root,degree+6,notes);while(key>71)key-=12;if(std::find(harmony.begin(),harmony.end(),key)==harmony.end())harmony.push_back(key);}
                    std::sort(harmony.begin(),harmony.end());
                    for(int key:harmony){add(result,base+offset,held,key,76+random.pick(18));basis.chords.push_back(result.notes.back());}
                }
            }else if(options.parts!=1&&detroit){
                const int hits=detroitFeel==1?(bar%2?1:2):detroitFeel==3?(bar%2?3:1):1;
                for(int hit=0;hit<hits;++hit){
                    const int offset=detroitFeel==1?(bar%2?1920:hit*2880):detroitFeel==3?(bar%2?(hit==0?960:hit==1?2400:3360):0):0;
                    const int held=(detroitFeel==1?(bar%2?1920:2880):detroitFeel==3?(bar%2?480:4800):3840)-random.pick(7)*10;
                    const bool rolled=detroitFeel==1&&bar%2==0&&hit==0;
                    for(std::size_t voice=0;voice<harmony.size();++voice){const int roll=rolled?int(voice)*25:0;add(result,base+offset+roll,rolled?held-roll:held,harmony[voice],76+random.pick(20)-(rolled?int(voice)*3:0));basis.chords.push_back(result.notes.back());}
                }
            }else if(options.parts!=1&&florida){
                const int hits=floridaFeel==2&&bar%2==0?2:1;
                for(int hit=0;hit<hits;++hit){
                    const int offset=floridaFeel==1?(bar%2?960:0):floridaFeel==2?(bar%2?960:hit*2880):0;
                    const int held=(floridaFeel==1?(bar%2?2880:4800):floridaFeel==2?(bar%2||hit?1920:2880):3840)-random.pick(7)*10;
                    for(std::size_t voice=0;voice<harmony.size();++voice){const int roll=floridaFeel==2?int(voice)*30:floridaFeel==3?int(voice)*36:0;
                        add(result,base+offset+roll,floridaFeel==3?held-roll:held,harmony[voice],78+random.pick(15)-int(voice)*2);basis.chords.push_back(result.notes.back());}
                }
            }else if(options.parts!=1){
                const bool chopped=kit.gate<60||feel>0;const int hits=chopped&&options.density>35?2:1;
                for(int hit=0;hit<hits;++hit){const int at=base+(feel>0?(hit?chordReplies[std::size_t(bar%2)]:0):hit*2*ticksPerBeat);const int duration=flint&&feel>0?120+random.pick(181):feel>0?180+random.pick(181):chopped?ticksPerBeat*(40+random.pick(40))/100:4*ticksPerBeat-120;for(int key:harmony){add(result,at,duration,key,(flint&&feel>0?74:68)+random.pick(18));basis.chords.push_back(result.notes.back());}}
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
                const int wanted=scalePitch((feel==2||(dark&&darkFeel==2)?84:72)+low-72+options.root,contourDegree-(feel==2?3:0),notes);
                const bool strong=(slot*kit.grid)%ticksPerBeat==0;
                std::vector<int> activeHarmony;if(west||dark)for(auto n:basis.chords)if(n.tick<=at&&n.tick+n.duration>at)activeHarmony.push_back(n.key);
                const int key=melodyPitch(wanted,lastMelody,options.root,scaleId,activeHarmony.empty()?harmony:activeHarmony,strong,low,high);
                const int duration=dark?(darkFeel==1?360+random.pick(4)*120:darkFeel==2?300+random.pick(4)*60:960+random.pick(5)*240):west?(westFeel==1?720+random.pick(4)*120:960+random.pick(5)*120):flintReference?(feel==4?720+random.pick(4)*120:feel==5?480+random.pick(4)*120:feel==6?960+random.pick(5)*120:360+random.pick(3)*60):detroit?(detroitFeel==2?960+random.pick(4)*240:detroitFeel==3?240+random.pick(4)*120:480+random.pick(4)*240):florida?(960+random.pick(floridaFeel==1?4:floridaFeel==2?3:5)*240):std::max(90,kit.grid*(kit.gate+random.pick(25))/100);
                melody.push_back({at,duration,std::uint8_t(key),std::uint8_t((florida?72:80)+random.pick(florida?20:24)+(strong?4:0))});lastMelody=key;
            }
            if(melody.empty())melody.push_back({base,kit.grid,std::uint8_t(lastMelody),90});
            if(bar==options.bars-1){int tonic=low+options.root;if(feel==2&&tonic+12<=high&&std::abs(tonic+12-int(melody.back().key))<std::abs(tonic-int(melody.back().key)))tonic+=12;melody.back().key=std::uint8_t(tonic);melody.back().duration=feel>0?std::min(melody.back().duration,base+4*ticksPerBeat-melody.back().tick-60):base+4*ticksPerBeat-melody.back().tick-60;lastMelody=melody.back().key;}
            for(std::size_t i=0;i<melody.size();++i){auto n=melody[i];const int end=i+1<melody.size()?melody[i+1].tick:base+4*ticksPerBeat;n.duration=std::min(n.duration,end-n.tick);if(n.duration>0){result.notes.push_back(n);basis.melody.push_back(n);}}
        }
        const bool compatible=previous&&validBasis(*previous)&&previous->root==basis.root&&previous->bars==basis.bars&&previous->scaleId==basis.scaleId&&previous->style==basis.style&&(previous->feel==basis.feel||((family==5||family==20)&&previous->feel==-1&&basis.feel==0))&&previous->chords.empty()==basis.chords.empty()&&previous->melody.empty()==basis.melody.empty();
        if(compatible&&options.variation<100){
            Random variationRandom{options.seed^0xe7037ed1a0b428dbULL};std::array<int,16> order{};for(int i=0;i<options.bars;++i)order[std::size_t(i)]=i;
            for(int i=options.bars;i>1;--i)std::swap(order[std::size_t(i-1)],order[std::size_t(variationRandom.pick(i))]);
            std::array<bool,16> replace{};const int changed=options.variation==0?0:std::max(1,(options.bars*options.variation+99)/100);for(int i=0;i<changed;++i)replace[std::size_t(order[std::size_t(i)])]=true;
            auto blend=[&](const std::vector<Note>& fresh,const std::vector<Note>& old){std::vector<Note> mixed;for(int bar=0;bar<options.bars;++bar)for(auto n:replace[std::size_t(bar)]?fresh:old)if(n.tick/3840==bar)mixed.push_back(n);return mixed;};
            if(!options.lockChords)basis.chords=blend(basis.chords,previous->chords);
            basis.melody=blend(basis.melody,previous->melody);
            for(auto& n:basis.melody){while(n.key<low)n.key=std::uint8_t(n.key+12);while(n.key>high)n.key=std::uint8_t(n.key-12);}
            result.notes=basis.chords;result.notes.insert(result.notes.end(),basis.melody.begin(),basis.melody.end());
        }
        if(result.notes.empty()||!result.finish())return false;
        if(!basis.valid())return false;if(produced)*produced=std::move(basis);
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
    static int melodyPitch(int wanted,int previous,int root,int id,const std::vector<int>& harmony,bool strong,int low,int high){
        int best=72,cost=10000;
        for(int key=low;key<=high;++key){if(!inScale(key,root,id))continue;if(strong&&std::none_of(harmony.begin(),harmony.end(),[&](int chordKey){return key%12==chordKey%12;}))continue;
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
