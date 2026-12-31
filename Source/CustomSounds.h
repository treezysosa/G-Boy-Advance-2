#pragma once
#include "MaizePlayer.h"
#include <deque>
#include <mutex>
#include <optional>
class CustomSounds final : private juce::Thread,private juce::AsyncUpdater,private juce::Timer {
public:
    struct Entry {juce::String id,name,tags,asset,state;gba::Settings settings;};
    static constexpr int maxImportFiles=512;
    struct ImportProgress {int total=0,processed=0,imported=0,failed=0;bool active=false;juce::String summary;};
    struct View {std::vector<Entry> entries;juce::String selected,name,status,player;bool loading=false,enabled=false;ImportProgress batch;};
    explicit CustomSounds(juce::File root);
    ~CustomSounds() override;
    void shutdown();
    juce::String displayName() const;
    std::function<void(const Entry&)> onActivate;
    std::function<gba::Settings()> settingsSnapshot;
    // Worker-thread decision only; lets SoundFont startup wait for priority.
    std::function<void(bool)> onStartupDecision;
    void armStartupRecall();
    void startLibrary();
    void configurePlayer(const juce::File&);
    void importBank(const juce::File&);
    void importBanks(const std::vector<juce::File>&);
    void refresh();
    void load(const juce::String&);
    void use(bool enabled) noexcept;
    bool enabled() const noexcept{return switched.load();}
    View view() const;
    std::uint64_t revision() const noexcept{return changes.load();}
    void prepare(double,int);
    MaizePlayer* beginBlock(const gba::Settings&) noexcept;
    void endBlock() noexcept;
    juce::var saveState() const;
    juce::var saveState(const gba::Settings&) const;
    juce::Result restore(const juce::var&);
    juce::Result canRestore(const juce::var&) const;
    juce::Result saveAs(juce::String,const gba::Settings&);
    juce::Result rename(juce::String,juce::String);
    juce::Result remove(juce::String);
    std::shared_ptr<MaizePlayer> playbackCopy(double,int,const gba::Settings&,juce::String& error) const;
    void showEditor();void closeEditor();
    juce::File folder() const{return base;}
    static gba::Settings neutralSettings();
    static bool validReference(const juce::var&);
private:
    struct Task{int type=0;juce::File file;std::uint64_t token=0;std::vector<juce::File> files;juce::var reference;};
    juce::File base,presetsFolder,assetsFolder,playersFolder,preferences;
    mutable std::mutex guard;std::deque<Task> tasks;std::vector<Entry> entries;std::optional<Entry> pending,desired;
    Entry selected;juce::String status="Choose your exported x64 Maize player, then import or drop .mse instruments.";juce::File defaultPlayer;
    std::uint64_t pendingGeneration=0;
    ImportProgress importProgress;
    bool workerBusy=false,busy=false;std::atomic<bool> switched{false};std::atomic<std::uint64_t> changes{0},generation{0};
    mutable std::vector<std::shared_ptr<MaizePlayer>> offlinePlayers;
    std::unique_ptr<MaizePlayer> current;std::vector<std::unique_ptr<MaizePlayer>> retired;
    std::atomic<MaizePlayer*> published{nullptr},hazard{nullptr};std::atomic<double> sampleRate{48000};std::atomic<int> blockSize{512};
    juce::String editorState;
    juce::String rememberedText,rememberedId,rememberedEditorState;gba::Settings rememberedSettings;bool haveRemembered=false;std::uint64_t startupGeneration=0;
    bool startupArmed=false,startupStarted=false,stopped=false;int rememberTicks=0;
    void enqueue(Task);void run() override;void handleAsyncUpdate() override;void timerCallback() override;
    void scan();void installPlayer(const juce::File&);void copyBanks(const Task&);
    juce::Result copyBank(const juce::File&,const juce::File& player,Entry&);
    juce::Result copyManagedFile(const juce::File&,const juce::File&);void request(Entry);
    void report(juce::String);void reclaim();
    void recallStartup();void rememberCurrent();juce::Result persistLast(const juce::var&);
    juce::Result read(const juce::File&,Entry&) const;juce::Result write(const Entry&) const;
    juce::Result assetFiles(const Entry&,juce::File&,juce::File&) const;
    static juce::var encode(const Entry&);static juce::Result decode(const juce::var&,Entry&);
};
