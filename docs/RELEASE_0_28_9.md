# 0.28.9 — Dark Trap reference expansion and composer feels

Open **Loop Generator > Source library > Dark Trap**. The folder retains all five
previous references and adds five supplied 160 BPM MIDI files:

| File | Inferred key | Notes | Length |
| --- | --- | --- | --- |
| Dark 160 3 | F minor | 36 | 8 bars |
| Dark 160 34 | D minor | 40 | 4 bars |
| Dark 160 35 | Eb minor | 52 | 4 bars |
| Dark 160 36 | F# minor | 40 | 4 bars |
| Dark 160 37 | D minor | 44 | 8 bars |

All **212 original notes**, timings, durations and velocities are unchanged.
Raw MIDI, hashes and exact note data are in DARK_EXPANSION_MIDI_SOURCES.json.
Keys are inferred from the notes; no file contains a key-signature event.
No release trimming or padding is required for these five files.

Single-click a reference to use the current loop key; double-click for its
inferred original key. Selecting a new reference adopts 160 manual BPM. Disable
DAW TEMPO to hear it; host tempo keeps priority. Disable FRESH VARIATIONS for
original takes, or enable it to develop upper replies while retaining the held
bass and chord voicings. Choose 4, 8 or 16 bars: four bars trims an eight-bar source;
shorter sources repeat when needed. Full original eight-bar takes remain available.

Open **Offline composer > Dark Trap** and select a **DARK TRAP FEEL**:

- **Classic:** previous Dark Trap rules and explicit seeded note output.
- **Pedal Shadows:** sustained low pedal tones, minor/suspended beds and sparse high replies.
- **High Bell Runs:** repeated eighth-note figures over held bass and alternating voicings.
- **Suspended Answers:** suspended-to-minor chord responses and longer upper-note phrases.

Try **160 BPM** with a piano, bell, pad, SoundFont or Custom Sound. Melody octave
range places the upper figures higher/lower. New local MIDI requires no API.
Explicit key/scale, density, complexity, variation, chord/seed locks, editing,
undo, MIDI/WAV export, scenes and project recall remain available. Random selects
among all four feels using the seed; partial variation/chord lock retains a
compatible current feel. Legacy pre-update Dark roles keep exact notes at
Variation 0 and exact harmony with chord lock. Saved notes are not regenerated
on load. Other named genres retain their previous rules.

The bank has **185 selectable takes**, **5 compatibility records**, **190 retained
takes**, **21 genres** and **10 Dark Trap takes**. Factory sounds, parameter IDs,
skins, Custom Sounds recall and working MIDI handoff are retained. Composition
runs on the control thread; no synthesis/effects DSP is changed.

Windows validation passed **23/23 suites**, **32,843 JUCE integration checks**,
pluginval strictness **10**, Steinberg **47/47**, and the **0.28.8 → 0.28.9**
installer upgrade/reinstall/launch/uninstall checks. Source comparisons verified
unchanged DSP, factory presets, skins and Custom Sounds/SoundFont startup code,
and retained all 185 previous source records.

New coverage passed **314,525 Dark composer checks** over **2,592 control
combinations** and **782 supplied-MIDI integration checks**: all 212 original
notes, 185 MIDI exports, native feel controls, source selection, project/scene
recall and audible synthesis. Legacy Dark roles retain exact notes at Variation 0
and exact chords with chord lock. The numerical harmony audit accounts for pedal
notes sustained across bar lines. A local 1,008-request comparison retained old
seeded note/velocity output for Dark Classic and the other named genres. Two
separate hosts loaded the actual VST3 and passed 906/907 checks. Native
composer/source screenshots were inspected.
[Machine-readable results](DARK_EXPANSION_MIDI_TEST_RESULTS.json).

The FL64-named host is a test host, not FL Studio.
Actual FL Studio 20.8.3, audio-device behavior and human listening remain user-side
checks. No royalty-free claim is made for third-party source MIDI.

Close FL Studio and the standalone, extract the Windows x64 installer ZIP and run
G-Boy-Advance-2-Setup-x64.exe. The installer updates
C:\Program Files\Common Files\VST3\G Boy Advance 2.vst3\ and retains user libraries.
Prepared builds are unsigned; distribution licensing remains deferred by the owner.
