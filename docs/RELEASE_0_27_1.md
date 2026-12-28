# 0.27.1 — Flint composition variations

Open **Loop Generator → Offline composer → Detroit / Flint Bounce**. The existing
Flint genre now has a dedicated **FLINT FEEL** selector:

| Feel | Behavior |
| --- | --- |
| Classic Bounce | Retains the 0.27.0 Flint composition rules. |
| Hammer Keys | Short repeated piano figures, neighboring replies and phrase gaps. |
| Bell Cuts | Higher-register replies with sparse, clipped attacks. |
| Minor Stabs | Short chord punches and syncopated key figures. |

Random feel chooses among all four using the seed. The generated name identifies
the choice; select a feel directly to keep that direction across new seeds.
Milwaukee retains its own four choices in the same selector when that genre is
selected. Other genres leave the feel menu disabled. Genre identities and order
stay unchanged, including the existing Detroit / Flint Bounce source-library
category. This expands Offline composer; source takes are unchanged.

Try **98 BPM**, Natural minor and a piano, bell, pluck or other sound from the
instrument menu. This is a starting suggestion, not a tempo change: your manual
BPM and DAW-sync choice remain in control. All 4/8/16-bar lengths, explicit scales,
part modes and C2–B7 melody bounds remain available. Variation %, exact chord
lock, reproducible seeds, Undo/Redo and project/scene storage continue to work.
The selected factory sound or loaded SoundFont plays the generated MIDI.

## Reference and scope

The requested [channel](https://youtube.com/@enrgybeats) and the producer's
[official catalog](https://www.enrgybeats.com/beat/classic-20490170) identify the
broad Flint/Detroit direction and examples around 97–100 BPM. The new phrase,
rhythm and harmonic rules are original composition designed for this project.
External audio was not downloaded, transcribed or auditioned. Audible similarity
to the reference therefore needs owner listening. No artist-branded patch or
source-channel melody/recording is included.

New phrases use repeated cells, rests, contrasting responses, short chord
articulation and tonic returns. Melody follows the chosen scale and anchors
strong beats to its actual harmony. The other 19 named genres retain their
existing generation. Choose Classic Bounce for the previous Flint rules.

Saved projects/scenes retain their actual MIDI. Older Flint role metadata with
feel `-1` still loads, including chord lock. Regenerating a Flint Random seed can
select one of the new variations under this version; export MIDI or retain the
project/scene when exact cross-version musical recall matters. There are still
654 factory sounds, 50 skins, 20 genres, 155 selectable source takes, 64 stable
sound parameter IDs and 754 host program slots. No new synthesis parameters,
samples, sound banks or runtime internet service are required.

## Validation

The new suite passed **1,552,446 Flint checks** across **11,664** control
combinations and 1,024 distinct tested seeds. It checks reachable feels,
tonal/range bounds, short chord stabs, whole-octave shifts including final tonics,
locked partial variations and older role data. The same suite passed
AddressSanitizer / UndefinedBehaviorSanitizer; unsupported container
LeakSanitizer was disabled.

Independent comparison against 0.27.0 passed **6,156 requests from the other 19
genres** plus **324 Classic Flint requests**, with identical note timing, pitch,
duration and velocity. The existing Milwaukee suite passed **632,797 checks**;
general composition passed **1,372,694**, and composer-control coverage passed
**5,546,867** including exact register shifts, chord lock and repeatable variation.
Native UI/processor/scene/integration source passed the local syntax check.

The Visual Studio 2022 x64 build passed all **18 Windows / 15 core suites**.
CTest logged **189 native composer-control assertions** within **9,020 JUCE
checks**. Flint selection/menu switching, all four feels, exact chord lock,
project/scene roles, audible factory synthesis, MIDI/WAV handoff and loaded
SoundFont playback passed. The native Flint screenshot was inspected with the
selector, loop name, chord lock and 98 BPM setting visible. Existing editor,
32-step Undo/Redo and manual-edit protection tests also passed.

The actual VST3 passed **pluginval strictness 10** and **Steinberg 47/47**.
The installer passed a pinned 0.19.3 upgrade, same-version reinstall, installed
diagnostics, three-second standalone launch and uninstall with user data retained.
The automated FL64-named host is a test host; actual FL Studio 20.8.3 and audio
device acceptance still need the owner's computer.

Reference comparison covers **846 scenes / 14,327,808 finite float samples**,
all bit-identical to the pinned comparison runtime. Synthetic callback cost
reduction measured about -1.03% for synth and +0.08% for SoundFont on this runner;
these hardware-dependent measurements do not establish an improvement.
Composition remains on the control thread; audio callback and DSP are unchanged.
No CPU percentage improvement is claimed.

The optional demonstration pack contains **12 original MIDI examples**. JUCE
independently read back all **1,110 notes**, with exact timing, duration and
velocity and eight-bar endings. A **78.4-second MP3** previews the first take of
each feel using existing factory synth sounds. The pack records seeds, keys,
controls and suggested sounds; it is not a listening comparison against the
external channel.

[Native/core workflow](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/52294276190).
Tested runtime commit: `f7a2b4495a91ce2c7c22456074fe799297aae56f`.
The final source snapshot changes only README and these validation notes.

| Tested payload | SHA-256 |
| --- | --- |
| Setup executable | `f82523c62f144cb2e60921d5fc9dee24ed3056ac2138f54bc33058ed17de37de` |
| Native VST3 DLL | `47d2097ec52f911789bf231131d4b3409dd86097b9633f99e6f06eec273364ef` |
| Standalone executable | `8365bb3c3fbc178e73da43eb60067639da7f271c32f40cd93acb8dfc54e4aec5` |

Native and portable runtime bytes match the tested hashes. PE headers confirm
AMD64 and module metadata reports 0.27.1. Download ZIPs pass CRC checks. The final
versioned source ZIP contains all 248 source files, including final validation
documentation. The CI record's `sourceZipSha256` refers to the original CI source
archive; the final snapshot adds only documentation. Outer installer/portable
guides contain the final notes while the tested runtime bytes remain unchanged.

Human listening, actual FL Studio/device acceptance, signing and the owner's
licensing decision remain pending. Prepared binaries are unsigned.

## Build and installation

Source branch: `feature/flint-0271`. With Visual Studio 2022 C++, Windows SDK,
CMake 3.24+, Git and pinned JUCE 8.0.6:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/build-windows.ps1
```

VST3: `build/GBoyAdvance2_artefacts/Release/VST3/G Boy Advance 2.vst3/`.
Standalone: `build/GBoyAdvance2_artefacts/Release/Standalone/G Boy Advance 2.exe`.
README.md includes offline dependency configuration.

Close FL Studio/standalone, extract the installer ZIP and run
`G-Boy-Advance-2-Setup-x64.exe`. Open FL64.exe and rescan. The complete VST3
bundle installs to `C:\Program Files\Common Files\VST3\G Boy Advance 2.vst3\`.
User presets, SoundFonts, Loop Scenes and Loop Exports remain under
`%APPDATA%\Treezy Audio\G Boy Advance 2\`; back up that folder with projects.
