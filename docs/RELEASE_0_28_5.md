# 0.28.5 — Florida reference melodies and composer feels

Open **Loop Generator > Source library > Florida Hip Hop**. The folder retains
its eight existing takes and adds the five supplied MIDI files at **145 BPM**:
Rolled Ninths, Minor Chord Replies, Soul Ninths, Soul Voicings and Suspended Keys.
All **126 original notes**, timings, durations and velocities are retained.
Inferred source keys are C Dorian, C minor, A minor and F minor. No source file
contains a key-signature event; you can transpose freely with the keyboard/root.

Single-click a reference to use the current loop key; double-click for its
original key. Manual BPM adopts 145 when selecting a supplied reference.
Disable DAW TEMPO to hear that manual BPM; DAW synchronization keeps priority.
Disable FRESH VARIATIONS for the original notes. Enable it to develop the source
while retaining its chord voicings and strummed attacks. Choose 4, 8 or 16 bars.
One source ends at tick 14560; its notes are unchanged and 800 ticks of trailing
silence align the playback period to four bars (15360 ticks). The original files,
hashes and padding policy are documented in FLORIDA_MIDI_SOURCES.json.

Open **Offline composer > Florida Hip Hop** and select a **FLORIDA FEEL**:

- **Classic:** the previous Florida composer rules and seeded note output.
- **Suspended Keys:** sustained minor/add-nine harmony and sparse replies.
- **Rolled Ninths:** extended chords, staggered attacks and dotted chord rhythms.
  Genre default uses Dorian to reflect the supplied Cm9/Gm9 vocabulary.
- **Soul Voicings:** seventh/ninth colors, gentle rolls and longer melodic notes.

Random feel chooses from those four using the seed. Try **145 BPM** and your
preferred piano, pad, bell, SoundFont or Custom Sound. The composer creates new
local MIDI with recurring motifs and harmonic movement; it requires no API.
Explicit scales override the genre default. Density, complexity, octave range,
variation, seed locking, chord lock, note editing, undo, MIDI/WAV export, scenes
and project recall remain available. Partial variation/chord lock retains a
compatible current Florida feel when Random is selected.

Existing saved notes are not regenerated on load. Choose Classic to use the
previous Florida composition rules; future Random-feel generation includes the
new feels. Other named genres retain their previous rules. The library has
**165 selectable takes**, **5 compatibility records**, **21 genres** and
**13 Florida takes**. No factory sound, parameter ID, skin, Custom Sounds recall
or MIDI handoff code is removed.

Windows validation passed **20/20 suites**, **29,648 JUCE integration checks**,
pluginval strictness **10**, Steinberg **47/47**, and the **0.28.4 → 0.28.5**
installer upgrade/reinstall/launch/uninstall checks. Source comparisons verified
unchanged DSP, factory presets, skins and Custom Sounds/SoundFont startup code,
and retained all 165 previous source records.

New coverage passed **336,797 Florida composer checks** over **2,592 control
combinations** and **782 supplied-MIDI integration checks** including 185 exports,
all 126 original notes, native UI controls, source selection, scenes/projects
and audible synthesis. A local 1,008-request comparison retained previous seeded
note/velocity output for Florida Classic and the other named genres. Two separate
hosts loaded the actual VST3 and passed 906/907 checks. Native composer/source
screenshots were inspected. [Machine-readable results](FLORIDA_MIDI_TEST_RESULTS.json).

The FL64-named test host is not FL Studio. Actual FL Studio 20.8.3, audio-device
behavior and human listening remain user-side checks. No royalty-free claim is
made for third-party source MIDI.

Close FL Studio and the standalone, extract the Windows x64 installer ZIP and
run G-Boy-Advance-2-Setup-x64.exe. The installer retains user libraries and updates
C:\Program Files\Common Files\VST3\G Boy Advance 2.vst3\.
Prepared builds are unsigned; distribution licensing remains deferred by the owner.
