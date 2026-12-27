> Windows distribution is now x64 only. The earlier x86 validation below is historical evidence, not an available current download. See [x64-only distribution](WINDOWS_X64_ONLY.md).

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

Native Windows compilation, UI, MIDI/WAV/clipboard and VST3 checks passed as
recorded below; corrected installer validation is recorded separately. Owner
DAW/hardware and human-listening checks remain unverified. An offline renderer
captures notes and preset settings, not live keyboard/controller gestures. WAV files are at most 180 seconds and deliberately
remain on disk after plugin shutdown. Imported notes have a 4 MiB/4096-note/
1024-quarter-note limit; only format-0/1 musical PPQ MIDI is accepted.

Owner FL Studio acceptance and Mac compilation remain separate work. Output
rights for user-loaded SoundFonts depend on their licences. Existing JUCE
licensing/signing decisions remain deferred as previously requested.

## Executed Windows evidence

The complete native source audit compiled
`145b3fb58280d3f96c7475483c76b7d123026e42`. The corrected installer retention
harness is `778fd89aec40ee9d63987f9063645a8753ede8f7`; a Git diff gate verifies
that its C++ runtime, C++ tests, factory patches and CMake are unchanged.

- [Full x64/core audit](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/52054142957): all 10 independent and all 13 Windows suites passed. The actual DLL passed pluginval strictness 10 and Steinberg's 47 checks.
- [Full x86 audit](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/52054142966): all 13 suites and the matching Steinberg validator's 47 checks passed.
- These two workflows subsequently failed their new installer fixture because its own cleanup deleted the test MIDI before the retention assertion. This was a harness error; those workflows are not described as wholly successful.
- [Corrected installer/package validation](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/52056512536): the x64 job reused the unchanged fully tested EXE and passed upgrade from 0.19.3, reinstall, standalone liveness, diagnostic output and uninstall. Presets, appearance, SoundFont preferences/cache/library and persistent Loop Exports were preserved. The x86 job rebuilds the identical C++ source and rechecks GUI/MIDI/WAV and actual VST3 host suites, the matching validator and install/coexistence. It passed all three rebuilt-DLL GUI/host suites, the 47-check validator and corrected clean-install/reinstall/standalone/uninstall retention and x64-coexistence checks.
- The x64 audit passed 596,719 loop checks, 1,725 loop-window integration checks, 53 MIDI transfer checks and 7,939 total JUCE checks. Its two actual VST3 host suites passed 887 and 888 checks. The FL-named host is synthetic, not FL Studio.
- The x64 reference comparison matched all 14,327,808 float samples across 846 scenes exactly. No DSP, effect, voice-budget or SoundFont-engine change is made in this update. The matched fixture measured 2.85% higher synth callback cost and 0.16% lower SoundFont cost against the older 0.21.0 reference, subject to runner variation; no CPU speedup is claimed. DSP source is unchanged from 0.21.2.
- Native x64 and x86 loop-window/main-cartridge captures were inspected. The MIDI load/shuffle/transfer controls, current-instrument selector and imported piano roll fit. All 50 skins retain native integration coverage.
- Local ASan/UBSan checks passed, with leak detection disabled because LeakSanitizer is unavailable in this environment. No allocation or ownership failure was found by those checks.

The optional eight-take MIDI ZIP preserves every observed note, velocity and
duration, includes 120 BPM/C-minor metadata and ends each file at eight bars.
The Python export decoded each result and compared all note records with the
canonical bank. It contains no audio samples or program changes.

The x64 installer EXE is unchanged from the full-audit build (SHA256
`94042c07d15453e75ed5ff4f6bc5ad3823a2005074fdc8191bf357156e7b1c58`).
The revalidated x86 installer SHA256 is
`5777fd8cf683e66af4b722a7481f38548799bb41a28f5a972abde730a907867c`.
The final x86 DLL/standalone are PE32; the x64 binaries are PE32+ x64. Versioned
installer ZIPs contain these unmodified EXEs and a Windows installation guide.
Portable ZIPs preserve the tested runtime files. The source package contains
212 files/assets, including the corrected installer fixture and validation
workflow. Later source changes record results and adjust the release-workflow
branch filter; C++ runtime/tests, factory data and CMake remain identical to the
full-audit revision.
