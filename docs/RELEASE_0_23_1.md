# 0.23.1 — Detroit / Flint Bounce

Loop Generator adds ten original sparse piano phrases under **Detroit / Flint
Bounce**. These use clipped minor-key notes, occasional two/three-note accents,
syncopated replies and space for vocals/drums. They are original compositions,
not transcriptions of the referenced artist's recordings. No external music was
fetched. The material was generated with Sound, then transcribed to editable
notes using the existing offline authoring workflow.

Choose Loop Generator → style → Detroit / Flint Bounce → Take A–J. Try the
unchanged **Detroit Brick Hammer Piano**, Late Shift Piano or Cold FM Piano
factory sounds, or any currently loaded SoundFont. Set 150 BPM for the original
source pacing. Source key is C minor; the on-screen key selector transposes it.
Four bars crops the source; eight plays it once; sixteen repeats it. The MIDI
editor, undo/redo, scenes and MIDI/WAV drag-out work as in 0.23.0.

The bank now has **155 selectable takes / 20 styles** and 160 retained records.
All 150 previous records retain their exact identities, indices and note data;
five older compatibility-only takes remain excluded from Random. All 654 factory
sounds, 50 skins, 64 parameter IDs and 754 host program slots remain unchanged.
The 0.23.0 on-demand export, SoundFont bank sharing and optional Older PC profiles
remain available. Adding static MIDI data introduces no new DSP or audio thread.

## Provenance and checks

The source is one 128-second original Sound performance, 48 kHz stereo, divided
into ten observed 12.8-second sections at 150 BPM. MIDI contains 272 observed
notes; same-key overlaps are trimmed to their next observed attack. Missing
notes are never composed or filled. Maximum observed source polyphony is three.
The source WAV and matching continuation remain private authoring files; runtime
ships only the note data. Source/transcription/model hashes and boundaries are
recorded in `LOOP_SOURCES.json`. Basic Pitch 0.4.0 / ICASSP 2022 ONNX is Apache-2.0,
used only for authoring and not included in the plugin.

The local audit confirms all previous 150 clips are unchanged and all 155 active
clips pass the existing pitch/rhythm comparison limit, ignoring velocity and
absolute transposition. Highest bank-wide quantized overlap remains 0.8462 for
an older Trap pair, below the 0.90 limit. Numerical similarity checks do not prove
human perceptual uniqueness. Audio-input listening was unavailable here; no
human-by-ear review or exact stylistic match is claimed.

## Verified Windows build

[Native run 52155403165](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/52155403165) passed at runtime source
`f5d4d2b86d5202247b7b8b47f82d52e9c95d2092`:

- 10/10 core suites and 13/13 Windows suites.
- 633,182 loop playback checks, 1,794 loop integration checks and 82 workflow
  checks. Each new phrase produced real processor audio through factory
  synthesis and the loaded SoundFont bank; stopping released its notes.
- Pluginval strictness 10 and official Steinberg validator: 47 passed, 0 failed.
- 14,327,808 finite comparison samples were bit-identical to the reference;
  existing synthesis/factory sounds remain unchanged. Callback measurements
  varied slightly (+0.76% synth, +0.25% SF2 cost); no new CPU speedup is claimed.
- 0.19.3 → 0.23.1 install/upgrade, reinstall, standalone process launch and
  uninstall; user presets, banks, appearance, loop exports and scenes retained.

A separate local timing sweep exercised all ten appended clips at three sample
rates, five tempos and two buffer sizes, adding to 736,367 passing checks. All
ten exported MIDI files were read back with exact note counts, balanced offs,
960 PPQ and 8-bar endpoints. A 128-second preview was rendered with the native
Detroit Brick Hammer Piano DSP, then given 12 dB listening gain and short boundary
fades. The preview is finite, audible, stereo/48 kHz, peak 0.3821 and RMS 0.0624;
its MP3 decodes to 128.04 seconds including encoder padding.

## Payloads

- VST3 DLL SHA-256: `74512110ad88780cc34d551347c177671c30f58f3033a76a8f737580454fd4fe`
- Standalone SHA-256: `d2d319f08eb44a1bb03d385e69fd8ef675c9e0a1a142a6af0196f1c9c9981e24`
- Setup SHA-256: `3d991c916e473d0fb0eee960a7314c27ce544471f6151b49da93a95695835f0b`

The installer and portable ZIPs were extracted and checked for CRC integrity,
PE x64 and byte-for-byte identity with the native-tested payloads. Source record
updates after the tested commit affect documentation only. The release ZIP
includes this completed validation record alongside the prebuild installed
snapshot.
Native macOS and real FL Studio/device handoff remain owner acceptance work.
Binaries are unsigned; licensing remains deferred by the owner.
