#include "CustomSounds.h"
#include <cmath>
namespace {
juce::CriticalSection customIo;
bool identifier(const juce::String& s,const juce::String& prefix){return s.startsWith(prefix)&&s.substring(prefix.length()).length()==36&&juce::Uuid(s.substring(prefix.length())).toDashedString()==s.substring(prefix.length()).toLowerCase();}
bool nameOk(const juce::String& s){if(s.trim().isEmpty()||s.trim().length()>100)return false;for(auto c:s)if(c<32||c==127)return false;return true;}
juce::Result jsonRead(const juce::File& file,juce::var& v,int limit=2*1024*1024){if(file.isSymbolicLink()||!file.existsAsFile()||file.getSize()>limit)return juce::Result::fail("Custom sound file is missing, linked or too large.");juce::FileInputStream input(file);juce::MemoryBlock b;if(!input.openedOk())return juce::Result::fail("Cannot read custom sound metadata.");input.readIntoMemoryBlock(b,limit+1);if(input.getStatus().failed()||b.getSize()>std::size_t(limit))return juce::Result::fail("Cannot read bounded custom sound metadata.");return juce::JSON::parse(juce::String::createStringFromData(b.getData(),int(b.getSize())),v);}
juce::Result jsonWrite(const juce::File& file,const juce::var& v){if(file.getParentDirectory().createDirectory().failed())return juce::Result::fail("Cannot create the Custom Sounds folder.");juce::TemporaryFile temp(file);if(!temp.getFile().replaceWithText(juce::JSON::toString(v))||!temp.overwriteTargetFileWithTemporary())return juce::Result::fail("Cannot save custom sound metadata.");return juce::Result::ok();}
juce::var object(){return juce::var(new juce::DynamicObject());}
void property(juce::var& v,const char* name,const juce::var& x){v.getDynamicObject()->setProperty(name,x);}
}
CustomSounds::CustomSounds(juce::File root):Thread("GBA2 Custom Sounds files"),base(root.getChildFile("Custom Sounds")),presetsFolder(base.getChildFile("Presets")),assetsFolder(base.getChildFile("Assets")),playersFolder(base.getChildFile("Players")),preferences(base.getChildFile("library.json")){retired.reserve(2);enqueue({0,{}});startTimerHz(10);}
CustomSounds::~CustomSounds(){shutdown();current.reset();retired.clear();offlinePlayers.clear();}
void CustomSounds::shutdown(){if(stopped)return;stopped=true;stopTimer();const auto last=settingsSnapshot?saveState(settingsSnapshot()):saveState();signalThreadShouldExit();notify();stopThread(-1);cancelPendingUpdate();if(last.isObject())persistLast(last);published=nullptr;switched=false;}
juce::String CustomSounds::displayName() const{std::lock_guard lock(guard);return !published.load()&&desired?desired->name:selected.name;}
gba::Settings CustomSounds::neutralSettings(){gba::Settings s;s.set(gba::Param::Volume,.76f);s.set(gba::Param::Attack,.001f);s.set(gba::Param::Cutoff,20000);s.set(gba::Param::Resonance,0);for(auto p:{gba::Param::Reverb,gba::Param::Delay,gba::Param::Chorus,gba::Param::Phaser,gba::Param::Flanger,gba::Param::Drive,gba::Param::Distortion,gba::Param::Wow})s.set(p,0);s.set(gba::Param::Mode,0);s.set(gba::Param::Voices,32);return s;}
void CustomSounds::enqueue(Task t){{std::lock_guard lock(guard);if(tasks.size()>=32){status="Too many library operations queued. Wait for the current batch to finish.";++changes;return;}tasks.push_back(std::move(t));}if(!isThreadRunning())startThread();notify();}
void CustomSounds::configurePlayer(const juce::File& file){enqueue({1,file});}
void CustomSounds::importBank(const juce::File& file){importBanks({file});}
void CustomSounds::importBanks(const std::vector<juce::File>& files){
    Task batch;batch.type=2;batch.token=generation.load();
    for(const auto& file:files){if(std::find(batch.files.begin(),batch.files.end(),file)==batch.files.end())batch.files.push_back(file);if(batch.files.size()>std::size_t(maxImportFiles)){report("Choose up to "+juce::String(maxImportFiles)+" MSE files per batch.");return;}}
    if(batch.files.empty()){report("Choose or drop one or more .mse instruments.");return;}if(batch.files.size()==1){batch.token=++generation;if(onStartupDecision)onStartupDecision(true);}enqueue(std::move(batch));
}
void CustomSounds::refresh(){enqueue({0,{}});}
void CustomSounds::report(juce::String s){std::lock_guard lock(guard);status=std::move(s);++changes;}
void CustomSounds::run(){
    while(!threadShouldExit()){
        std::optional<Task> task;
        {std::lock_guard lock(guard);if(!tasks.empty()){task=std::move(tasks.front());tasks.pop_front();workerBusy=true;}}
        if(!task){wait(-1);continue;}
        try{if(task->type==1)installPlayer(task->file);else if(task->type==2)copyBanks(*task);else if(task->type==3)recallStartup();else if(task->type==4){auto result=persistLast(task->reference);if(result.failed())report(result.getErrorMessage());}else scan();}
        catch(const std::exception& e){if(task->type==3&&onStartupDecision)onStartupDecision(false);report("Custom sound operation failed: "+juce::String(e.what()));}
        {std::lock_guard lock(guard);workerBusy=false;++changes;}
    }
}
void CustomSounds::scan(){std::vector<Entry> found;juce::File player;{const juce::ScopedLock lock(customIo);juce::var v;if(preferences.existsAsFile()&&jsonRead(preferences,v,int(MaizePlayer::maxStateBytes*2)+65536).wasOk()&&v["format"].toString()=="gba2.custom-library"&&v["player"].isString()){auto path=v["player"].toString();if(juce::File::isAbsolutePath(path))player=juce::File(path);}
    if(presetsFolder.isDirectory())for(auto file:presetsFolder.findChildFiles(juce::File::findFiles,false,"*.gba2custom")){Entry e;if(read(file,e).wasOk())found.push_back(std::move(e));}}
    std::sort(found.begin(),found.end(),[](const auto& a,const auto& b){return a.name.compareIgnoreCase(b.name)<0;});std::lock_guard lock(guard);entries=std::move(found);defaultPlayer=player;if(status.isEmpty())status="Custom Sounds refreshed.";++changes;
}
void CustomSounds::installPlayer(const juce::File& source){auto valid=MaizePlayer::validatePlayerFile(source);if(valid.failed()){report(valid.getErrorMessage());return;}const juce::ScopedLock io(customIo);auto directory=playersFolder.getChildFile("player."+juce::Uuid().toDashedString());auto target=directory.getChildFile(source.getFileName());if(directory.createDirectory().failed()||!source.copyFileTo(target)){directory.deleteRecursively();report("Cannot copy this player into your private Custom Sounds library.");return;}
    juce::var v;if(jsonRead(preferences,v,int(MaizePlayer::maxStateBytes*2)+65536).failed()||!v.isObject())v=object();property(v,"format","gba2.custom-library");property(v,"version",1);property(v,"player",target.getFullPathName());auto r=jsonWrite(preferences,v);if(r.failed()){report(r.getErrorMessage());return;}{std::lock_guard lock(guard);defaultPlayer=target;status="Player configured for new imports: "+source.getFileName()+". Drop .mse instruments here.";++changes;}}
juce::Result CustomSounds::copyManagedFile(const juce::File& source,const juce::File& target){
    juce::FileInputStream input(source);juce::FileOutputStream output(target);
    if(!input.openedOk()||!output.openedOk())return juce::Result::fail("Cannot open the source or managed destination.");
    std::array<char,65536> bytes{};juce::int64 copied=0;
    while(!input.isExhausted()){
        if(threadShouldExit())return juce::Result::fail("Import stopped.");
        const int count=input.read(bytes.data(),int(bytes.size()));if(count<=0)break;
        copied+=count;if(copied>1024LL*1024*1024||!output.write(bytes.data(),std::size_t(count)))return juce::Result::fail("Cannot finish copying the instrument (size limit or disk write error).");
    }
    output.flush();if(input.getStatus().failed()||output.getStatus().failed()||copied!=source.getSize())return juce::Result::fail("The file could not be copied completely.");return juce::Result::ok();
}
juce::Result CustomSounds::copyBank(const juce::File& source,const juce::File& player,Entry& e){
    if(!source.hasFileExtension("mse")||!source.existsAsFile()||source.isSymbolicLink()||source.getSize()<1||source.getSize()>1024LL*1024*1024)return juce::Result::fail("Choose a regular .mse instrument up to 1 GiB.");
    const juce::ScopedLock io(customIo);e={};e.id="custom."+juce::Uuid().toDashedString();e.asset="asset."+juce::Uuid().toDashedString();e.name=source.getFileNameWithoutExtension().substring(0,100);if(!nameOk(e.name))e.name="Custom Sound";e.tags="maize custom instrument";e.settings=neutralSettings();
    const auto directory=assetsFolder.getChildFile(e.asset),bankDirectory=directory.getChildFile(player.getFileNameWithoutExtension()+".instruments");
    auto result=bankDirectory.createDirectory();if(result.wasOk())result=copyManagedFile(player,directory.getChildFile(player.getFileName()));if(result.wasOk())result=copyManagedFile(source,bankDirectory.getChildFile(source.getFileName()));
    if(result.wasOk()){
        auto asset=object();property(asset,"format","gba2.custom-asset");property(asset,"version",1);property(asset,"player",player.getFileName());property(asset,"bank",source.getFileName());result=jsonWrite(directory.getChildFile("asset.json"),asset);if(result.wasOk())result=write(e);
    }
    if(result.failed()){directory.deleteRecursively();return result;}
    {std::lock_guard lock(guard);entries.push_back(e);++changes;}return juce::Result::ok();
}
void CustomSounds::copyBanks(const Task& task){
    juce::File player;
    {std::lock_guard lock(guard);player=defaultPlayer;importProgress={};importProgress.total=int(task.files.size());importProgress.active=true;importProgress.summary="Importing "+juce::String(importProgress.total)+" MSE files...";++changes;}
    if(!player.existsAsFile()){
        std::lock_guard lock(guard);importProgress.processed=importProgress.failed=importProgress.total;importProgress.active=false;status=importProgress.summary="Choose an exported x64 Maize PLAYER DLL first, then import your .mse files.";++changes;return;
    }
    std::optional<Entry> first;juce::StringArray errors;
    for(const auto& file:task.files){
        if(threadShouldExit())break;
        {std::lock_guard lock(guard);importProgress.summary="Importing "+juce::String(importProgress.processed+1)+" / "+juce::String(importProgress.total)+": "+file.getFileName();++changes;}
        Entry entry;auto result=juce::Result::ok();try{result=copyBank(file,player,entry);}catch(const std::exception& e){result=juce::Result::fail(juce::String(e.what()));}
        if(result.wasOk()&&!first)first=entry;
        if(result.failed()&&errors.size()<8)errors.add(file.getFileName()+": "+result.getErrorMessage());
        {std::lock_guard lock(guard);++importProgress.processed;if(result.wasOk())++importProgress.imported;else ++importProgress.failed;++changes;}
    }
    {
        std::lock_guard lock(guard);std::sort(entries.begin(),entries.end(),[](const auto& a,const auto& b){return a.name.compareIgnoreCase(b.name)<0;});importProgress.active=false;
        importProgress.summary="Imported "+juce::String(importProgress.imported)+" / "+juce::String(importProgress.total)+" MSE files"+(importProgress.failed>0?"; "+juce::String(importProgress.failed)+" failed.":".");
        if(importProgress.processed<importProgress.total)importProgress.summary+=" Import stopped; completed files were kept.";
        if(!errors.isEmpty())importProgress.summary+=" "+errors.joinIntoString(" | ");
        if(task.files.size()>1&&importProgress.imported>0)importProgress.summary+=" Select a sound and press LOAD.";
        status=importProgress.summary;++changes;
    }
    // A multi-file import only adds library entries. Keep the playing instrument
    // and create no player per bank. Single-file import retains its audition flow.
    if(task.files.size()==1&&first&&task.token==generation.load()&&!threadShouldExit())request(*first);
}
juce::var CustomSounds::encode(const Entry& e){auto v=object();property(v,"format","gba2.custom-sound");property(v,"version",1);property(v,"id",e.id);property(v,"asset",e.asset);property(v,"name",e.name);property(v,"tags",e.tags);property(v,"playerState",e.state);auto params=object();for(std::size_t i=0;i<gba::parameterCount;++i)property(params,gba::specs[i].id.data(),e.settings.values[i]);property(v,"parameters",params);return v;}
juce::Result CustomSounds::decode(const juce::var& v,Entry& e){
    if(!v.isObject()||v["format"].toString()!="gba2.custom-sound"||!v["version"].isInt()||int(v["version"])!=1||!v["id"].isString()||!identifier(v["id"].toString(),"custom.")||!v["asset"].isString()||!identifier(v["asset"].toString(),"asset.")||!v["name"].isString()||!nameOk(v["name"].toString())||!v["tags"].isString()||v["tags"].toString().length()>512||!v["playerState"].isString()||v["playerState"].toString().length()>int(MaizePlayer::maxStateBytes*2)||!v["parameters"].isObject())return juce::Result::fail("Invalid Custom Sounds preset/reference.");
    e={};e.id=v["id"].toString();e.asset=v["asset"].toString();e.name=v["name"].toString().trim();e.tags=v["tags"].toString();e.state=v["playerState"].toString();juce::MemoryBlock bytes;if(e.state.isNotEmpty()&&(!bytes.fromBase64Encoding(e.state)||bytes.getSize()>MaizePlayer::maxStateBytes))return juce::Result::fail("Invalid saved Maize state.");
    auto p=v["parameters"];for(std::size_t i=0;i<gba::parameterCount;++i){auto x=p[gba::specs[i].id.data()];if(!(x.isDouble()||x.isInt()||x.isInt64()))return juce::Result::fail("Custom sound parameters are missing.");const float value=float(x);if(!std::isfinite(value)||value<gba::specs[i].min||value>gba::specs[i].max)return juce::Result::fail("Invalid custom sound parameter.");e.settings.values[i]=value;}return juce::Result::ok();
}
bool CustomSounds::validReference(const juce::var& v){if(v.isVoid())return true;Entry e;return decode(v,e).wasOk();}
juce::Result CustomSounds::read(const juce::File& file,Entry& e) const{juce::var v;auto r=jsonRead(file,v);if(r.failed())return r;r=decode(v,e);if(r.failed())return r;if(file!=presetsFolder.getChildFile(e.id+".gba2custom"))return juce::Result::fail("Custom sound filename/identity mismatch.");return r;}
juce::Result CustomSounds::write(const Entry& e) const{return jsonWrite(presetsFolder.getChildFile(e.id+".gba2custom"),encode(e));}
juce::Result CustomSounds::assetFiles(const Entry& e,juce::File& player,juce::File& bank) const{if(!identifier(e.asset,"asset."))return juce::Result::fail("Invalid custom asset identity.");auto directory=assetsFolder.getChildFile(e.asset);if(directory.isSymbolicLink())return juce::Result::fail("Linked custom assets are unsupported.");juce::var v;auto r=jsonRead(directory.getChildFile("asset.json"),v,16384);if(r.failed())return r;
    const auto p=v["player"].toString(),b=v["bank"].toString();const auto legal=[](const juce::String& s){return s.isNotEmpty()&&s.length()<=240&&!s.containsAnyOf("/\\:")&&s!="."&&s!="..";};if(v["format"].toString()!="gba2.custom-asset"||!v["version"].isInt()||int(v["version"])!=1||!legal(p)||!legal(b))return juce::Result::fail("Invalid custom asset filenames.");
    player=directory.getChildFile(p);bank=directory.getChildFile(player.getFileNameWithoutExtension()+".instruments").getChildFile(b);if(!player.existsAsFile()||player.isSymbolicLink()||!bank.existsAsFile()||bank.isSymbolicLink())return juce::Result::fail("The custom sound's cached player or instrument is missing. Reimport the bank with its matching player.");return juce::Result::ok();}
void CustomSounds::request(Entry e){{std::lock_guard lock(guard);desired=e;pending=std::move(e);status="Loading Maize instrument...";busy=true;pendingGeneration=++generation;++changes;}if(onStartupDecision)onStartupDecision(true);triggerAsyncUpdate();}
void CustomSounds::load(const juce::String& id){Entry e;{std::lock_guard lock(guard);auto it=std::find_if(entries.begin(),entries.end(),[&](const auto& x){return x.id==id;});if(it==entries.end()){status="Custom sound was not found. Refresh the library.";++changes;return;}e=*it;}request(std::move(e));}
void CustomSounds::handleAsyncUpdate(){std::optional<Entry> next;std::uint64_t expected;{std::lock_guard lock(guard);next=std::move(pending);pending.reset();expected=pendingGeneration;}if(!next||expected!=generation.load())return;
    juce::File player,bank;auto check=assetFiles(*next,player,bank);juce::String error=check.getErrorMessage();juce::MemoryBlock bytes;if(next->state.isNotEmpty())bytes.fromBase64Encoding(next->state);
    auto ready=check.wasOk()?MaizePlayer::create(player,sampleRate.load(),blockSize.load(),bytes,false,error):nullptr;
    if(!ready){std::lock_guard lock(guard);if(expected==generation.load()){busy=false;status=error;++changes;}return;}
    ready->settings(next->settings);if(expected!=generation.load())return;
    if(onActivate)onActivate(*next);
    {std::lock_guard lock(guard);if(expected!=generation.load())return;if(current){current->closeEditor();retired.push_back(std::move(current));}current=std::move(ready);selected=*next;desired.reset();editorState=selected.state;published.store(current.get());switched=true;busy=false;status="Custom sound ready. MIDI, keyboard and Loop Generator use this instrument. EDIT PLAYER opens its native controls.";++changes;reclaim();}rememberCurrent();
}
void CustomSounds::use(bool enabled) noexcept{if(!enabled){switched=false;++generation;++changes;}else if(published.load()){switched=true;++changes;}}
CustomSounds::View CustomSounds::view() const{std::lock_guard lock(guard);return {entries,selected.id,selected.name,importProgress.active?importProgress.summary:status,defaultPlayer.getFileName(),workerBusy||!tasks.empty()||pending.has_value()||(busy&&pendingGeneration==generation.load()),switched.load(),importProgress};}
void CustomSounds::prepare(double rate,int block){sampleRate=rate;blockSize=std::clamp(block,32,8192);std::lock_guard lock(guard);if(current)current->prepare(rate,blockSize.load());}
MaizePlayer* CustomSounds::beginBlock(const gba::Settings& s) noexcept{MaizePlayer* p=nullptr;do{p=published.load();hazard.store(p);}while(p!=published.load());if(p)p->settings(s);return p;}
void CustomSounds::endBlock() noexcept{hazard.store(nullptr);}
void CustomSounds::reclaim(){auto* h=hazard.load();retired.erase(std::remove_if(retired.begin(),retired.end(),[&](const auto& p){return p.get()!=h;}),retired.end());}
void CustomSounds::timerCallback(){{std::lock_guard lock(guard);
    // The worker drops its reference after rendering. Keep one UI-owned
    // reference so effClose/FreeLibrary never run on that export worker.
    std::erase_if(offlinePlayers,[](const auto& player){return player.use_count()==1;});if(!switched.load()&&current&&!pending){published=nullptr;current->closeEditor();retired.push_back(std::move(current));}reclaim();if(current&&current->editorOpen()){auto state=current->saveState().toBase64Encoding();if(state!=editorState){editorState=state;++changes;}}}if(++rememberTicks>=10){rememberTicks=0;rememberCurrent();}}
juce::var CustomSounds::saveState() const{std::lock_guard lock(guard);if(!switched.load())return {};if(!published.load()&&desired)return encode(*desired);if(!current)return {};auto e=selected;e.state=current->saveState().toBase64Encoding();return encode(e);}
juce::var CustomSounds::saveState(const gba::Settings& settings) const{
    std::lock_guard lock(guard);if(!switched.load())return {};if(!published.load()&&desired)return encode(*desired);if(!current)return {};
    auto e=selected;e.state=current->saveState().toBase64Encoding();e.settings=settings;return encode(e);
}
juce::Result CustomSounds::canRestore(const juce::var& v) const{if(v.isVoid())return juce::Result::ok();Entry e;auto r=decode(v,e);if(r.failed())return r;juce::File a,b;return assetFiles(e,a,b);}
juce::Result CustomSounds::restore(const juce::var& v){if(v.isVoid()){use(false);return juce::Result::ok();}Entry e;auto r=decode(v,e);if(r.failed())return r;switched=true;published=nullptr;request(std::move(e));if(auto* m=juce::MessageManager::getInstanceWithoutCreating();m&&m->isThisTheMessageThread()){cancelPendingUpdate();handleAsyncUpdate();}return juce::Result::ok();}
juce::Result CustomSounds::saveAs(juce::String name,const gba::Settings& settings){if(!nameOk(name))return juce::Result::fail("Enter a name of 1 to 100 characters.");Entry e;{std::lock_guard lock(guard);if(!current||!switched.load()||busy||workerBusy||!tasks.empty())return juce::Result::fail("Wait for a custom sound to load first.");for(const auto& p:entries)if(p.name.equalsIgnoreCase(name.trim()))return juce::Result::fail("A custom preset with that name already exists.");e=selected;e.id="custom."+juce::Uuid().toDashedString();e.name=name.trim();e.settings=settings;e.state=current->saveState().toBase64Encoding();}
    const juce::ScopedLock io(customIo);auto r=write(e);if(r.wasOk()){std::lock_guard lock(guard);entries.push_back(e);selected=e;status="Custom preset saved. Instrument audio remains in its managed bank file.";++changes;}return r;
}
juce::Result CustomSounds::rename(juce::String id,juce::String name){if(!nameOk(name))return juce::Result::fail("Enter a name of 1 to 100 characters.");Entry e;{std::lock_guard lock(guard);auto it=std::find_if(entries.begin(),entries.end(),[&](const auto& x){return x.id==id;});if(it==entries.end())return juce::Result::fail("Custom preset not found.");for(const auto& p:entries)if(p.id!=id&&p.name.equalsIgnoreCase(name.trim()))return juce::Result::fail("A custom preset already has that name.");e=*it;e.name=name.trim();}const juce::ScopedLock io(customIo);auto r=write(e);if(r.wasOk()){std::lock_guard lock(guard);for(auto& x:entries)if(x.id==id)x=e;if(selected.id==id)selected.name=e.name;++changes;}return r;}
juce::Result CustomSounds::remove(juce::String id){if(!identifier(id,"custom."))return juce::Result::fail("Invalid custom preset identity.");const juce::ScopedLock io(customIo);auto file=presetsFolder.getChildFile(id+".gba2custom");if(!file.existsAsFile()||file.isSymbolicLink()||!file.deleteFile())return juce::Result::fail("Could not delete this custom preset.");std::lock_guard lock(guard);std::erase_if(entries,[&](const auto& e){return e.id==id;});status="Preset removed from browsing. Cached assets are retained for saved projects.";++changes;return juce::Result::ok();}
std::shared_ptr<MaizePlayer> CustomSounds::playbackCopy(double rate,int block,const gba::Settings& settings,juce::String& error) const{auto v=saveState();if(v.isVoid()){error="No active custom sound.";return {};}Entry e;auto r=decode(v,e);if(r.failed()){error=r.getErrorMessage();return {};}juce::File p,b;r=assetFiles(e,p,b);if(r.failed()){error=r.getErrorMessage();return {};}juce::MemoryBlock bytes;if(e.state.isNotEmpty())bytes.fromBase64Encoding(e.state);auto copy=MaizePlayer::create(p,rate,block,bytes,true,error);if(!copy)return {};copy->settings(settings);std::shared_ptr<MaizePlayer> shared(std::move(copy));{std::lock_guard lock(guard);offlinePlayers.push_back(shared);}return shared;}
void CustomSounds::showEditor(){std::lock_guard lock(guard);if(current&&switched.load())current->showEditor();}
void CustomSounds::closeEditor(){std::lock_guard lock(guard);if(current)current->closeEditor();}

void CustomSounds::armStartupRecall(){std::lock_guard lock(guard);startupGeneration=generation.load();startupArmed=true;}
void CustomSounds::startLibrary(){bool start=false;{std::lock_guard lock(guard);if(!startupStarted){startupStarted=true;start=true;}}if(start)enqueue({3,{}});}
void CustomSounds::recallStartup(){
    juce::var config;{const juce::ScopedLock io(customIo);if(preferences.existsAsFile()){const auto result=jsonRead(preferences,config,int(MaizePlayer::maxStateBytes*2)+65536);if(result.failed())report("Cannot read startup Custom Sound: "+result.getErrorMessage());}}
    bool attempted=false;Entry entry;
    const auto reference=config["lastSound"];
    if(config["format"].toString()=="gba2.custom-library"&&!reference.isVoid()){
        auto valid=decode(reference,entry);
        std::lock_guard lock(guard);
        if(startupArmed&&startupGeneration==generation.load()){
            attempted=true;
            if(valid.wasOk()){desired=entry;pending=entry;pendingGeneration=++generation;busy=true;switched=true;status="Restoring your last Custom Sound...";++changes;}
            else {status="Cannot restore last Custom Sound: "+valid.getErrorMessage();++changes;}
        }
    }
    // SoundFont has its own worker. Resolve priority before publishing this
    // request to the UI so a delayed startup SoundFont cannot replace it.
    bool customPriority=attempted;{std::lock_guard lock(guard);customPriority=customPriority||switched.load()||(pending&&pendingGeneration==generation.load());}
    if(onStartupDecision)onStartupDecision(customPriority);
    if(attempted)triggerAsyncUpdate();
}
juce::Result CustomSounds::persistLast(const juce::var& reference){
    if(!reference.isObject()||!validReference(reference))return juce::Result::fail("Cannot remember an invalid Custom Sound.");
    juce::File player;{std::lock_guard lock(guard);player=defaultPlayer;}
    const juce::ScopedLock io(customIo);juce::var config;
    if(jsonRead(preferences,config,int(MaizePlayer::maxStateBytes*2)+65536).failed()||!config.isObject())config=object();
    property(config,"format","gba2.custom-library");property(config,"version",1);
    if(!config["player"].isString()&&player!=juce::File())property(config,"player",player.getFullPathName());
    property(config,"lastSound",reference);return jsonWrite(preferences,config);
}
void CustomSounds::rememberCurrent(){
    const auto settings=settingsSnapshot?settingsSnapshot():neutralSettings();
    {std::lock_guard lock(guard);if(!switched.load()||!current||busy||pending||desired)return;
        if(haveRemembered&&rememberedId==selected.id&&rememberedEditorState==editorState&&(!settingsSnapshot||rememberedSettings.values==settings.values))return;
        rememberedId=selected.id;rememberedEditorState=editorState;rememberedSettings=settings;haveRemembered=true;}
    const auto reference=settingsSnapshot?saveState(settings):saveState();if(!reference.isObject())return;
    const auto text=juce::JSON::toString(reference,true);
    {std::lock_guard lock(guard);if(text==rememberedText)return;rememberedText=text;
        std::erase_if(tasks,[](const auto& task){return task.type==4;});}
    Task task;task.type=4;task.reference=reference;enqueue(std::move(task));
}
