#include "CustomSounds.h"
#include <iostream>
#include <stdexcept>

// These small opaque files test batch copying/metadata only. They are not
// playable instruments, and no player is instantiated for a multi-file import.
int runCustomSoundsBatchTests(){
    int checks=0;auto check=[&](bool okay,const char* message){++checks;if(!okay)throw std::runtime_error(message);};
    const auto root=juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("gba2-batch-"+juce::Uuid().toString());root.createDirectory();
    struct Cleanup{juce::File root;~Cleanup(){root.deleteRecursively();}} cleanup{root};
    auto wait=[&](const std::function<bool()>& ready){const auto end=juce::Time::getMillisecondCounterHiRes()+20000;while(juce::Time::getMillisecondCounterHiRes()<end){juce::MessageManager::getInstance()->runDispatchLoopUntil(10);if(ready())return true;}return false;};
    juce::MemoryBlock header(512,true);auto* bytes=static_cast<unsigned char*>(header.getData());bytes[0]='M';bytes[1]='Z';bytes[60]=128;bytes[128]='P';bytes[129]='E';bytes[132]=0x64;bytes[133]=0x86;bytes[151]=0x20;
    const auto player=root.getChildFile("Copy-only fixture.dll");check(player.replaceWithData(header.getData(),header.getSize()),"Batch copy-only player fixture write failed");
    std::vector<juce::File> files;for(int i=0;i<40;++i){const auto file=root.getChildFile("Opaque import "+juce::String(i)+".mse");check(file.replaceWithText("opaque copy-only fixture "+juce::String(i)),"Batch opaque instrument fixture write failed");files.push_back(file);}
    files.push_back(files[0]);files.push_back(root.getChildFile("Missing.mse"));
    const auto app=root.getChildFile("Application");
    {
        CustomSounds library(app);int activated=0;library.onActivate=[&](const CustomSounds::Entry&){++activated;};library.configurePlayer(player);library.importBanks(files);
        check(wait([&]{const auto v=library.view();return !v.loading&&v.batch.total==41;}),"Multi-file batch did not complete");
        const auto view=library.view();check(view.entries.size()==40,"A batch larger than the old queue lost files or repeated the same source path");
        check(view.batch.processed==41&&view.batch.imported==40&&view.batch.failed==1&&!view.batch.active,"Batch progress/failure counters are incorrect");
        check(view.status.contains("40 / 41")&&view.status.contains("Missing.mse"),"Batch summary did not report imported files and its individual failure");
        check(!view.enabled&&activated==0,"Bulk import activated an instrument instead of adding library entries");
        auto* audio=library.beginBlock(CustomSounds::neutralSettings());library.endBlock();check(audio==nullptr,"Bulk copy created a playback engine");
        for(const auto& entry:view.entries){
            check(CustomSounds::validReference(juce::JSON::parse(library.folder().getChildFile("Presets").getChildFile(entry.id+".gba2custom"))),"Imported batch preset is not persistent valid metadata");
            const auto asset=library.folder().getChildFile("Assets").getChildFile(entry.asset);const auto meta=juce::JSON::parse(asset.getChildFile("asset.json"));
            const auto copied=asset.getChildFile(juce::File::createLegalFileName(player.getFileNameWithoutExtension())+".instruments").getChildFile(meta["bank"].toString());
            auto original=root.getChildFile(meta["bank"].toString());check(copied.existsAsFile()&&copied.loadFileAsString()==original.loadFileAsString(),"Batch did not copy the complete original instrument");
            check(asset.getChildFile(player.getFileName()).getSize()==512,"Batch did not retain the original player filename");
        }
        std::vector<juce::File> tooMany;for(int i=0;i<=CustomSounds::maxImportFiles;++i)tooMany.push_back(root.getChildFile("Beyond limit "+juce::String(i)+".mse"));library.importBanks(tooMany);
        check(!library.view().loading&&library.view().entries.size()==40&&library.view().status.contains(juce::String(CustomSounds::maxImportFiles)),"Oversized batch was partially enqueued instead of rejected");
        library.refresh();check(wait([&]{return !library.view().loading;})&&library.view().entries.size()==40,"Batch presets did not survive library refresh");
    }
    {CustomSounds reopened(app);check(wait([&]{return !reopened.view().loading;})&&reopened.view().entries.size()==40,"Batch presets did not survive library reopening");}
    std::cout<<"PASS "<<checks<<" MSE batch copy checks: 40 imports in one task, exact-path deduplication, partial failure, complete cached files, no playback creation, limit, refresh and reopen\n";return checks;
}
