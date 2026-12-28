#pragma once
#include <juce_core/juce_core.h>
#include "loops/Composer.h"

struct ComposerState {
    gba::loops::Composer::Options options;
    bool enabled=false;
    bool freshSources=true,keepOnTop=true;
    bool keyboardPlay=false;
    juce::String sourceId;
    int lastStyle=19,lastScale=1;
    std::uint64_t generations=0;
    gba::loops::ComposerBasis basis;
};
inline juce::var composerBasisJson(const gba::loops::ComposerBasis& b){
    if(!gba::loops::Composer::validBasis(b))return {};
    auto* d=new juce::DynamicObject();juce::var result(d);
    d->setProperty("style",b.style);d->setProperty("scale",b.scaleId);d->setProperty("root",b.root);d->setProperty("bars",b.bars);d->setProperty("feel",b.feel);
    for(auto item:std::initializer_list<std::pair<const char*,const std::vector<gba::loops::Note>*>>{{"chords",&b.chords},{"melody",&b.melody}}){juce::Array<juce::var> list;for(auto n:*item.second){juce::Array<juce::var> row;for(int value:{n.tick,n.duration,int(n.key),int(n.velocity)})row.add(value);list.add(juce::var(row));}d->setProperty(item.first,juce::var(list));}return result;
}
inline bool readComposerBasis(const juce::var& v,gba::loops::ComposerBasis& output){
    if(v.isVoid()){output={};return true;}if(!v.isObject())return false;
    for(auto key:{"style","scale","root","bars","feel"})if(!v[key].isInt())return false;
    gba::loops::ComposerBasis b;b.style=int(v["style"]);b.scaleId=int(v["scale"]);b.root=int(v["root"]);b.bars=int(v["bars"]);b.feel=int(v["feel"]);
    for(auto item:std::initializer_list<std::pair<const char*,std::vector<gba::loops::Note>*>>{{"chords",&b.chords},{"melody",&b.melody}}){const auto* list=v[item.first].getArray();if(!list||list->size()>512)return false;for(const auto& value:*list){const auto* row=value.getArray();if(!row||row->size()!=4)return false;for(auto n:*row)if(!n.isInt())return false;const int key=int((*row)[2]),velocity=int((*row)[3]);if(key<0||key>127||velocity<1||velocity>127)return false;item.second->push_back({int((*row)[0]),int((*row)[1]),std::uint8_t(key),std::uint8_t(velocity)});}}
    if(!gba::loops::Composer::validBasis(b))return false;output=std::move(b);return true;
}
inline juce::var composerStateJson(const ComposerState& s){
    auto* d=new juce::DynamicObject();juce::var v(d);const auto& o=s.options;
    d->setProperty("freshSources",s.freshSources);d->setProperty("keepOnTop",s.keepOnTop);d->setProperty("sourceId",s.sourceId);
    d->setProperty("keyboardPlay",s.keyboardPlay);
    d->setProperty("feel",o.feel);d->setProperty("lowOctave",o.lowOctave);d->setProperty("highOctave",o.highOctave);d->setProperty("variation",o.variation);d->setProperty("lockChords",o.lockChords);
    if(gba::loops::Composer::validBasis(s.basis))d->setProperty("basis",composerBasisJson(s.basis));
    d->setProperty("version",1);d->setProperty("enabled",s.enabled);d->setProperty("style",o.style);d->setProperty("scale",o.scale);d->setProperty("root",o.root);d->setProperty("bars",o.bars);d->setProperty("density",o.density);d->setProperty("complexity",o.complexity);d->setProperty("swing",o.swing);d->setProperty("parts",o.parts);d->setProperty("lockSeed",o.lockSeed);d->setProperty("seed",juce::String(gba::loops::Composer::seedText(o.seed)));d->setProperty("generations",juce::String(gba::loops::Composer::seedText(s.generations)));d->setProperty("lastStyle",s.lastStyle);d->setProperty("lastScale",s.lastScale);return v;
}
inline bool composerHex(const juce::var& v,std::uint64_t& number){
    if(!v.isString())return false;const auto text=v.toString();if(text.length()!=16||!text.containsOnly("0123456789abcdefABCDEF"))return false;number=0;
    for(auto c:text)number=(number<<4)|std::uint64_t(c<='9'?c-'0':juce::CharacterFunctions::toLowerCase(c)-'a'+10);
    return true;
}
inline bool readComposerState(const juce::var& v,ComposerState& output){
    if(v.isVoid()){output={};return true;}if(!v.isObject()||!v["enabled"].isBool()||!v["lockSeed"].isBool())return false;
    for(const auto* key:{"version","style","scale","root","bars","density","complexity","swing","parts","lastStyle","lastScale"})if(!v[key].isInt())return false;
    if(int(v["version"])!=1)return false;ComposerState s;auto& o=s.options;s.enabled=bool(v["enabled"]);o.style=int(v["style"]);o.scale=int(v["scale"]);o.root=int(v["root"]);o.bars=int(v["bars"]);o.density=int(v["density"]);o.complexity=int(v["complexity"]);o.swing=int(v["swing"]);o.parts=int(v["parts"]);o.lockSeed=bool(v["lockSeed"]);s.lastStyle=int(v["lastStyle"]);s.lastScale=int(v["lastScale"]);
    for(const auto* key:{"freshSources","keepOnTop","keyboardPlay"})if(!v[key].isVoid()&&!v[key].isBool())return false;
    if(!v["sourceId"].isVoid()&&(!v["sourceId"].isString()||v["sourceId"].toString().length()>96))return false;
    if(v["freshSources"].isBool())s.freshSources=bool(v["freshSources"]);
    if(v["keepOnTop"].isBool())s.keepOnTop=bool(v["keepOnTop"]);
    if(v["keyboardPlay"].isBool())s.keyboardPlay=bool(v["keyboardPlay"]);
    s.sourceId=v["sourceId"].toString();
    for(auto item:std::initializer_list<std::pair<const char*,int*>>{{"feel",&o.feel},{"lowOctave",&o.lowOctave},{"highOctave",&o.highOctave},{"variation",&o.variation}}){if(!v[item.first].isVoid()){if(!v[item.first].isInt())return false;*item.second=int(v[item.first]);}}
    if(!v["lockChords"].isVoid()){if(!v["lockChords"].isBool())return false;o.lockChords=bool(v["lockChords"]);}
    if(!readComposerBasis(v["basis"],s.basis))return false;
    if(!gba::loops::Composer::valid(o)||s.lastStyle<0||s.lastStyle>=int(gba::loops::Composer::styles.size())||s.lastScale<1||s.lastScale>=int(gba::loops::Composer::scaleNames.size())||!composerHex(v["seed"],o.seed)||!composerHex(v["generations"],s.generations))return false;
    output=s;return true;
}
