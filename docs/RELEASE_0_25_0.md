# 0.25.0 — MIDI drops, source variations and musical phrases

## MIDI drag and drop with retained windows

Drop **one `.mid` or `.midi` file** from Explorer, or a DAW drag that supplies an
actual MIDI file, onto the Loop Generator or the main plugin window. The main
plugin opens the Loop Generator when needed. Both windows remain open after
import. MIDI enters the existing editable note engine and uses the selected
factory sound or loaded SoundFont. Import stops audition playback; press PLAY.
Invalid files retain the previous notes and show an error.

**KEEP ON TOP** is on by default. It keeps the separate Loop Generator visible
while using other windows, and can be turned off. File dialogs are parented to
the loop window. The setting saves in projects/scenes. A host can still close or
destroy its own plugin editor; a plugin cannot override that host policy.
FL-specific score/clipboard data that is not a MIDI file must first be exported
as `.mid`. No new direct FL Studio clipboard format is implemented.

## The same genres in both modes

Source library and Offline composer use the same genre selector with these
20 genres, plus All Styles:

Hip Hop; Detroit Hip Hop; Milwaukee Hip Hop; Atlanta Trap; Trap; West Coast Hip
Hop; Florida Hip Hop; Pop; Funk; Disco; Country; Rock; Indie Rock; City Pop; Soul;
70s Soul; Boom Bap; Ohio / Midwest Bounce; Complex Keys & Chords; Detroit / Flint
Bounce. These genres existed in 0.24.0; the current UI and integration tests
explicitly check that every one is selectable and works in Offline composer.

## Fresh Source library MIDI

**FRESH VARIATIONS** is on by default in Source library. RANDOM MELODY, selecting
a take, changing the source genre/key, or changing a variation's length develops
new MIDI from a source performance. Whole-bar scale-degree movement preserves
chord groups, with phrase responses, groove/gate changes and light velocity
variation. The original 155 selectable / 160 retained performances remain
unchanged in the bank. Turn FRESH VARIATIONS off to audition the original takes.

Source choices retain their shuffle history. New variations check the most
recent 64 pitch/timing fingerprints and retry recent collisions; they are not
limited to cycling through the original takes. This is a finite procedural
system, so uniqueness forever or perceptual distinction cannot be guaranteed.
The composer seed lock does not pin Source library variations.

Variations fill the requested 4/8/16-bar region. Sixteen bars develops a second
pass through an eight-bar source with new articulation/response. Notes stay
editable; undo/redo, project/scene persistence, MIDI drag/copy and requested WAV
export retain the exact result. Opening a window alone does not replace saved
MIDI, and changing instruments does not regenerate it.
Imported MIDI and older edited library loops without a variation reference keep
their existing notes when changing key/length; they are not replaced by a fresh
source performance.
The selected genre, including All Styles, survives scene loads and editor
reopening. Selecting a take or changing variation length retains that scope.

## Phrase-based Offline composer

GENERATE NEW now builds a harmonic sentence with tonic opening, departure,
tension and tonic resolution. Four-bar forms resolve within four bars; longer
forms develop the shared harmony. Rich styles use scale-derived seventh chords,
rock can use power voicings, and whole-chord inversions minimize voice movement.
The current planned progression appears below the controls.

A newly composed two-bar rhythmic/contour motif recurs across the phrase, with
responses and second-section development. Strong melody beats land on tones of
the actual underlying chord. Other notes follow the scale and favor shorter
movement. Phrase endings leave breathing space, and the final melodic note
resolves to the tonic. This replaces the previous independent per-note pitch
choices. It uses generic musical rules and fresh local choices, with no copied
song hooks, artist imitation, API, internet or downloaded model.

Existing genre/key/scale, parts, density, complexity, swing, 4/8/16 bars and
seed lock remain. A seed reproduces its request within this engine version;
0.24.0 saved projects/scenes retain their exact notes, while regenerating with
the revised engine can produce a different phrase. Musical quality is
subjective; structural tests do not replace listening.

## Compatibility, performance and validation

All composition and variation work stays on control/UI calls. The audio callback
only plays already prepared note data through the existing engine. There is no
automatic WAV rendering. Lower density, Melody only and optional Older PC voice
profiles remain useful for dense chords or layered SoundFonts. This feature
update does not claim a universal CPU percentage improvement.

654 factory sounds, 50 skins, 64 sound parameter IDs and 754 host program slots
are retained. Window/source preferences add optional project/scene metadata;
older state defaults to fresh variations and a pinned window. Audio files are
not embedded in scene/preset files. Windows releases remain x64 only.

The [completed native/core CI run](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/52201656610)
built runtime commit `0d2012eb8ad91f6567316e52f743ad40a5d4a3b6` with Visual Studio
2022 x64 and pinned JUCE 8.0.6. Both jobs passed:

- **14/14 Windows suites and 11/11 independent core suites.** The composer and
  source-variation sweep passed **1,385,740 assertions**: 6,480 composer control
  combinations, 449,068 generated notes, 1,000 composer seeds, all 5,760
  take/key/length variation combinations and 100 distinct source variations in
  each genre. It checks harmonic anchors, recurring motifs, tonic endings,
  limited wide leaps, bounded MIDI and unchanged original source data.
- **602 native composer/workflow checks** cover all genres in both modes,
  fresh requests, locked seeds, source/original switching, focus/window pinning,
  valid/invalid Unicode and uppercase MIDI file drops on both windows, project
  and scene persistence, old edited loops, genre/All Styles recall, editor
  reopen, source-row selection, key/length changes and synth/SoundFont exports.
  The complete JUCE integration suite passed 8,692 checks. Final normal/minimum
  Windows captures were inspected, including the corrected plain-text drop hint.
- **pluginval strictness 10 and Steinberg 47/47** passed on the actual VST3.
  Native test hosts passed 887 and 888 checks respectively, including editor
  lifecycle and concurrent audio. Those test hosts do not establish FL Studio
  compatibility.
- **846 reference audio scenes / 14,327,808 float samples remained bit-identical**
  in the Original profile. Matched callback measurements on this runner varied
  about +1.05% for synth cost and -1.69% for SF2 cost; these small runner-dependent
  changes do not establish a general speedup. The largest measured core
  composition request was 144.3 microseconds on this runner, not a timing promise.
- The installer passed a **0.19.3-to-0.25.0 upgrade**, default VST3 placement,
  same-version reinstall, installed diagnostic hashes, standalone launch and
  uninstall with user presets, SoundFont caches/preferences, appearance history,
  loop exports and loop scenes preserved. Launch testing did not test an audio
  device.

The same 1,385,740 local checks also passed AddressSanitizer and
UndefinedBehaviorSanitizer. LeakSanitizer was disabled because the container
does not support it. Actual FL Studio 20.8.3 file handoff and wrapper behavior,
human listening and device-specific CPU acceptance remain owner work. Native
macOS remains unverified. Binaries are unsigned; licensing remains deferred.

The exact tested payload SHA-256 values are:

```text
97eeb5464a73d5dcbf2950a170f9117f8f471c4b11d0ce8f22a769525073217b  G-Boy-Advance-2-Setup-x64.exe
7bd391e08186bc06a899fd240796a1fa8ef84e6cee8369030ba85b308428f888  VST3 DLL
4efdbb22a6f9f51dd44e49d68dba6bde6e3e073b91982008f3f53a4309636c87  G Boy Advance 2.exe
```

`release-verification.json` identifies the tested runtime commit and payloads.
Its source ZIP hash is the original CI build source archive. The final source
download adds these validation notes and README results only; versioned
SHA256SUMS records its hash alongside the final Windows download hashes.

## Build and install

Source branch: `feature/phrases-and-midi-0250`. Follow README.md for Visual Studio
2022 C++, Windows SDK, CMake 3.24+ and pinned JUCE 8.0.6. Build with:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/build-windows.ps1
```

Outputs are `build/GBoyAdvance2_artefacts/Release/VST3/G Boy Advance 2.vst3/` and
`build/GBoyAdvance2_artefacts/Release/Standalone/G Boy Advance 2.exe`.

Close FL Studio/standalone, extract the installer ZIP completely and run
`G-Boy-Advance-2-Setup-x64.exe`. Use FL64.exe and rescan plugins. The complete VST3
bundle installs to `C:\Program Files\Common Files\VST3\G Boy Advance 2.vst3\`.
User presets, SoundFonts and saved Loop Scenes stay under
`%APPDATA%\Treezy Audio\G Boy Advance 2\`; back up this folder with your projects.
