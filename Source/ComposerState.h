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
};
inline juce::var composerStateJson(const ComposerState& s){
    auto* d=new juce::DynamicObject();juce::var v(d);const auto& o=s.options;
    d->setProperty("freshSources",s.freshSources);d->setProperty("keepOnTop",s.keepOnTop);d->setProperty("sourceId",s.sourceId);
    d->setProperty("keyboardPlay",s.keyboardPlay);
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
    if(!gba::loops::Composer::valid(o)||s.lastStyle<0||s.lastStyle>=int(gba::loops::Composer::styles.size())||s.lastScale<1||s.lastScale>=int(gba::loops::Composer::scaleNames.size())||!composerHex(v["seed"],o.seed)||!composerHex(v["generations"],s.generations))return false;
    output=s;return true;
}
