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

The [completed Windows/core run](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/52182152624)
built runtime commit `6c0c43535fb7ddb049e345d2e7fc2642d9933594` with Visual Studio
2022 x64 and JUCE 8.0.6. Both jobs passed:

- **11/11 independent core suites and 14/14 Windows suites.** The composer sweep
  passed 1,159,011 checks across 6,480 settings combinations, 449,758 notes and
  1,000 distinct seeds. Its worst measured core request was 130.2 microseconds
  on that runner; this is not a timing guarantee for other computers.
- **405 native composer integration checks:** generation, exact locked-seed
  notes/velocities, fresh requests, key/length undo/redo, project and scene
  persistence, legacy scenes, synth/SoundFont audio, MIDI/WAV exports and actual
  UI mode/scale/parts/sliders/seed/key/length controls. Both 940x790 and minimum
  860x810 Windows captures were inspected without overlapping controls.
- Fixed a scene-load precision error: a valid minimum envelope parameter could
  round just below its double-precision bound in JSON. Bounds now use the
  engine's canonical float precision. Every parameter's minimum and maximum
  passes JSON roundtrip checks; the previously failing minimum also passed
  200 local file roundtrips.
- **pluginval strictness 10 and Steinberg 47/47** passed against the actual VST3.
  Separate native test hosts passed editor/audio lifecycle checks; those test
  hosts do not establish FL Studio compatibility.
- The Original performance profile retained **bit-identical output in 846
  reference scenes / 14,327,808 float samples**. Matched callback costs varied
  about +1.0% for synth and +0.2% for SF2 on this runner. No general CPU speedup
  is claimed by this composition update.
- Installer tests passed a 0.19.3-to-0.24.0 upgrade, default VST3 placement,
  same-version reinstall, installed diagnostic hashes, standalone launch and
  uninstall while retaining user presets, SoundFonts, loop exports/scenes and
  appearance preferences. The launch check did not test an audio device.

The same 1,159,011 composer checks also passed local AddressSanitizer and
UndefinedBehaviorSanitizer execution. LeakSanitizer was disabled because the
container does not support it. The factory comparison screened 213,531 pairs
among all 654 sounds and reported no objective duplicate/review pairs; human
listening remains pending.

## Download integrity and installation

The tested payload SHA-256 values are:

```text
62356d69024741845e4e8ba27b9ec0c8a632460cf45858a56fdf32655fe7664c  G-Boy-Advance-2-Setup-x64.exe
3a1728ce123946e03436995efaab75eb0c90297219bedbff76c8233be0bfcf6c  VST3 DLL
408c4a3886aa34cddf0b17e62432e952c18976e8eebc9bf96505aee86046c7a1  G Boy Advance 2.exe
```

The packaged `release-verification.json` records the runtime commit and payload
hashes. Its `sourceZipSha256` identifies the original CI build source ZIP. The
final source download adds these validation notes only; its archive hash is in
the versioned SHA256SUMS file alongside the Windows downloads.

Close FL Studio and the standalone, extract the installer ZIP completely, then
run **G-Boy-Advance-2-Setup-x64.exe**. Open FL64.exe, rescan and use a new plugin
instance. The installer updates the entire bundle at
`C:\Program Files\Common Files\VST3\G Boy Advance 2.vst3\`.

Source is on branch `feature/offline-composer-0240`. On Windows, run:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/build-windows.ps1
```

This requires Visual Studio 2022 C++, a Windows SDK, Git and CMake 3.24+; the first
build fetches pinned JUCE unless a local checkout is supplied. Full offline
configuration and packaging commands are in README.md. Build outputs are
`build/GBoyAdvance2_artefacts/Release/VST3/G Boy Advance 2.vst3/` and
`build/GBoyAdvance2_artefacts/Release/Standalone/G Boy Advance 2.exe`.

User data remains under `%APPDATA%\Treezy Audio\G Boy Advance 2\`: synthesis
patches in `Presets`, imported bank copies in `SoundFonts`, and saved compositions
in `Loop Scenes`. Back up this folder and external bank libraries with projects.
Actual FL Studio 20.8.3/device handoff, musical listening, native macOS testing,
signing and the owner's distribution licensing decision remain outstanding.
