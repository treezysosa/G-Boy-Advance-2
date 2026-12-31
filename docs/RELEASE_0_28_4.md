# 0.28.4 — Dark Trap, musical shuffle and Custom Sounds recall

**Source library > Dark Trap** contains the five supplied MIDI files, retaining
all 259 notes, their original velocities, sustained bass/chords and source length.
They use F minor at 135/150/160 BPM, E-flat (D#) minor at 150 BPM and C minor at 160 BPM.
Keys were inferred from the note/bass content; no key-signature event is present.
The original sources are documented losslessly in USER_MIDI_SOURCES.json.

Choose a take to use the current loop key, or double-click it for the original
source key. The manual tempo adopts that take's 135, 150 or 160 BPM when selected.
DAW TEMPO still takes priority when enabled. Turn it off to hear source BPM.
FRESH VARIATIONS develops the supplied motif and preserves held harmony/bass;
turn it off for the exact source take. Four-bar sources repeat correctly at 8/16
bars. All five work in 12 keys and 4/8/16-bar output regions.

**Offline composer > Dark Trap** adds minor-key repeated figures, straight or
triplet cells and two-bar pedal harmony. Set the key/scale and manual BPM, choose
melody/chords and generate. Its existing density, complexity, seed, variation,
chord locks and octave controls remain available. Source library uses the actual
supplied notes; composer creates new local MIDI. There are 160 selectable takes,
5 retained compatibility takes and 21 genres; earlier takes/genre indexes remain.

**SHUFFLE NOTES** moves existing single melody pitches within each bar and octave.
It preserves simultaneous chords, long/low bass, opening/final notes, rhythm,
duration and velocity. It avoids adding same-key overlaps, and guarantees an
actual pitch change when movable material exists. A chord-only or single-pitch
clip reports that no melody can move; use SHUFFLE CHORDS for whole chord groups.
Shuffle remains undoable and persists in projects/scenes.

**Custom Sounds** now remembers the most recently active custom instrument,
opaque player state and output settings for fresh plugin/standalone instances.
It reuses the private cached player/bank and scans the saved preset list. After
updating, load a Custom Sound once to establish this startup selection (or reopen
a project already using one). Changes
are saved in the background; normal shutdown flushes the latest active state.
Saved project/scene sound settings and explicit instrument selections take
priority over late startup recall. A recalled Custom Sound takes precedence over
SoundFont startup recall. Missing cached player/bank files produce a visible
error; restore/reimport the matching assets. No third-party instrument is bundled.

Custom presets: %APPDATA%\Treezy Audio\G Boy Advance 2\Custom Sounds\Presets
Startup reference: the same Custom Sounds folder's library.json.
Back up the entire Custom Sounds folder when moving to another computer.

Windows validation passed **19/19 suites**, **28,857 JUCE integration checks**,
pluginval strictness **10**, Steinberg **47/47**, and the **0.28.3 → 0.28.4**
installer upgrade/reinstall/launch/uninstall checks. The source comparison verified
unchanged synth DSP, factory presets, parameter definitions and 50 skins.

The new coverage includes **776 supplied-MIDI checks** (all 259 original notes and
185 MIDI exports), **9,864 shuffle checks** (196 arrangements from 200 seeds), and
**28 Custom Sounds startup checks** including a separate OS process. Two separate
hosts loaded the actual VST3, passed 906/907 checks and verified concurrent audio,
editor lifetime and state at standard rates. The FL64-named host is a test host,
not FL Studio. [Machine-readable results](DARK_MIDI_TEST_RESULTS.json).

Startup tests use an original legacy-ABI player fixture. The existing Maize host
implementation is unchanged; every vendor DLL/bank has not been revalidated.
Actual FL Studio 20.8.3, audio-device behavior and human listening remain owner
checks. No CPU-percentage improvement or royalty-free status for third-party
source MIDI is claimed.

Close FL Studio and the standalone, extract the Windows x64 installer ZIP, run
G-Boy-Advance-2-Setup-x64.exe, then reopen FL64.exe with a fresh plugin instance.
The installer retains existing user libraries and replaces the standard x64 VST3.
Prepared builds are unsigned; distribution licensing remains deferred by the owner.
