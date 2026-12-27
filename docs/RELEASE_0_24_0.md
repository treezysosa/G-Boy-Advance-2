# 0.24.0 — Local MIDI composition

Loop Generator gains **Offline composer** beside Source library. GENERATE NEW
creates original note data using local C++ rhythm, scale, motif-development,
functional harmony and voice-leading rules. It uses no API, network, subscription,
model, GPU, recording or source-loop lookup.

## Controls

1. Open Loop Generator and choose **Offline composer**.
2. Choose a genre (or All Styles), 4/8/16 bars and a scale. Genre default resolves
   to major/minor for the selected genre. The eight explicit scales are natural
   minor, major, Dorian, Phrygian, Mixolydian, minor/major pentatonic and harmonic
   minor.
3. Choose Melody + chords, Melody only or Chords only. Set density, complexity
   and swing, then GENERATE NEW. Clicking a piano key composes in that tonic.
   Changing bar length in composer mode creates the full requested length in 4/4.
4. Pick any existing factory preset or currently loaded SoundFont. All notes
   stay editable; undo/redo restores the notes, playback key and region length.
5. Use SCENES / FAVORITES to save notes, sound, key, tempo and composer controls.
   Projects retain exact generated notes and restore with playback stopped.
6. MIDI drag/copy works immediately. PREPARE WAV renders only when requested;
   drag FL PLAYLIST when ready. Changing the sound does not compose again.

Unlocked generation uses a fresh 64-bit seed and checks recent pitch/timing
fingerprints while avoiding an immediate repeat. Lock the displayed 16-character
seed to reproduce the same key, genre, scale, length, controls and engine version. Very constrained
chord-only settings have fewer variations, so the recent window can relax.
A finite computer cannot guarantee that every result is unique forever, musically
useful or perceptually distinct. There is no fixed 155-loop ceiling in this mode.
Sixteen bars develops a full 16-bar sequence rather than repeating eight bars.
Generated notes are bounded to 512 per request.

Generation runs only from control/UI calls; no composition code, file I/O,
blocking lock or model inference is added to the audio callback. Playing dense
chords and layered SoundFonts still consumes synthesis CPU. Melody only, lower
density and the existing Older PC profile can reduce the playback workload.

## Compatibility

The 155 selectable source takes / 160 retained records, 654 factory sounds,
50 skins, 64 stable parameter IDs and 754 host program slots stay unchanged.
Windows outputs remain x64 only. Composer controls are non-parameter project
state; existing sound automation retains its IDs. MIDI source state and scene
JSON gain optional origin/scale metadata and a versioned composer descriptor.
Legacy files default to source/import mode. Scene files contain notes and
settings with optional SoundFont references; no embedded samples or credentials.
History retains up to 32 edits/generations, with key and playback length.

The composer uses generic musical rules and new note choices. It does not
reproduce a referenced artist's songs or voice. Human listening and real FL Studio
20.8.3/device handoff remain owner acceptance work. Native macOS remains
unverified. Binaries are unsigned; licensing remains deferred.

## Validation

The earlier local core sweep passed 709,253 checks across 6,480 settings
combinations and 1,000 distinct seeds. The GitHub build also checks velocities,
native UI controls, full project/scene persistence, undo/redo, finite/audible synth
and SoundFont playback, MIDI/WAV handoff and unchanged stable identities.
Native results and payload hashes are recorded after those jobs finish.
