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

Windows x64 build, integration, validators and final installer checks are pending
at source preparation. Results will be recorded after the native run completes.
Native macOS and real FL Studio/device handoff remain owner acceptance work.
Binaries are unsigned; licensing remains deferred by the owner.
