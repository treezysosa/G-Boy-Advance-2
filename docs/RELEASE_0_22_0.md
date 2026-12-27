# 0.22.0 — MIDI editing and DAW handoff

The loop window imports supplied .mid/.midi note files, supports polyphony and
meter, and saves imported/edited notes in project state. Existing pitches may be
shuffled among note positions, or existing chord blocks rearranged. Timing and
velocity are retained by pitch shuffle; chord blocks are trimmed at source end.
No native algorithmic composition engine or additional generation API is added.

The instrument dropdown selects factory/user synth patches or the currently
loaded SoundFont's instruments. WAV/MIDI exports are rendered off the audio
thread into a persistent Loop Exports folder in application data. Drag the
FL PLAYLIST button to the Playlist for WAV, or hold Alt/Option for MIDI. The
MIDI TO INSTRUMENT button always drags MIDI. COPY MIDI FILE uses Windows file
copy; direct ordinary Ctrl+V note paste into FL Studio is not claimed.

Eight original Sound-created piano takes with melody and changing chords have
been transcribed using development-only Spotify Basic Pitch 0.4.0, ICASSP 2022
ONNX model (Apache-2.0). The public provenance records source/model hashes,
transcription hashes and observed polyphony. No model or Python runtime is
distributed with the instrument. There are 150 retained source transcriptions,
145 selectable, across 19 styles; all 142 prior source records remain unchanged.

Stable host parameter/program identities, 654 factory patches and 50 skins are
retained. The audio callback borrows immutable editable sequences through a
hazard pointer. Source ownership, parsing, sorting and reclamation happen off
audio. A channel-16 note reset prevents overlapping imported pitches from
remaining held. Existing factory-note behavior is preserved.

Local C++ playback and syntax checks pass. Native Windows compilation, UI,
actual VST3 validation, loaded-SoundFont WAV rendering, clipboard and installer
checks are pending. No DAW/hardware or human-listening claim is made before
those checks. An offline renderer captures notes and preset settings, not live
keyboard/controller gestures. WAV files are at most 180 seconds and deliberately
remain on disk after plugin shutdown. Imported notes have a 4 MiB/4096-note/
1024-quarter-note limit; only format-0/1 musical PPQ MIDI is accepted.

Owner FL Studio acceptance and Mac compilation remain separate work. Output
rights for user-loaded SoundFonts depend on their licences. Existing JUCE
licensing/signing decisions remain deferred as previously requested.
