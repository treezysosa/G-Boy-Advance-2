# 0.26.1 — Milwaukee composition variations

In **Loop Generator → Offline composer → Milwaukee Hip Hop**, GENERATE NEW now
chooses among four original, seeded feels:

| Feel | Behavior | Example seed |
| --- | --- | --- |
| Triplet Bounce | Retained triplet-grid Milwaukee phrasing. | `0000000000000003` |
| Clipped Keys | Short repeated figures, neighboring replies and phrase gaps. | `0000000000000005` |
| Bell Replies | A higher melodic register, wider rhythmic spacing and answers. | `0000000000000000` |
| Chord Pocket | Short key figures against offbeat chord stabs. | `0000000000000001` |

The feel appears near the beginning of the generated loop name. It is chosen by
the seed rather than a separate menu. Unlock the seed for fresh phrases, or copy
and lock it to reproduce the same settings in this version. Generate can select
the same feel again while creating a different MIDI performance.

Choose a piano, bell, pluck, string or other factory sound, or your loaded
SoundFont, from the instrument menu. Feels describe the MIDI; they do not force
an instrument. Try **176–190 BPM**, Natural minor, Density 45–65 and Complexity
50–75 as a starting point. Set BPM manually or in your DAW. The hint does not
change your tempo, host-sync choice, current sound or voice budget.

The new variations develop a two-bar rhythmic/contour motif through planned
chord movement, tonic returns and a contrasting reply. Chord stabs include
offbeat responses. Pauses and short endings leave space around the phrase.
Strong-beat melody notes follow the emitted harmony; all notes honor the chosen
key/scale. Explicit major, pentatonic and other scale selections still work.
Density controls activity; complexity and swing retain their existing roles.
All three part modes and all 4/8/16-bar lengths remain available.

## Reference and scope

The requested [channel](https://youtube.com/@alloutw4r) and public
[production listings](https://traktrain.com/p/1673) identify the broad
Milwaukee/Detroit direction and fast tempo range. These new rules are original
procedural composition designed for this project. External audio was not
downloaded, transcribed or auditioned. An audible similarity judgment therefore
still needs owner listening. No particular track's notes or recording are
included, and there is no artist-branded preset bank.

This expands **Offline composer**. The separate Source library and its 155
selectable takes are unchanged. All 20 genre identities, 654 factory sounds,
50 skins, 64 sound parameter IDs and 754 host program slots remain.
The 0.26.0 direct piano-roll drops, Draw/Select/Erase, zoom/pan/Fit, larger
keyboard, user scenes and MIDI/WAV handoff remain available.

Saved projects and scenes retain their actual MIDI notes and sound settings.
Regenerating a Milwaukee seed from 0.26.0 may produce a new variation under
0.26.1. Keep the stored performance or export its MIDI when exact cross-version
recall matters. Generation of the other 19 named genres remains unchanged.

## Validation

Local checks passed **632,797 Milwaukee assertions** over **4,860 control
combinations**, plus 1,024 distinct tested seeds. These check bounds, scale/key,
phrase rests, chord syncopation, tonic openings/endings, repeatable motifs,
higher bell register, meaningful density response and exact seed recall.
The same suite passed AddressSanitizer and UndefinedBehaviorSanitizer;
unsupported container LeakSanitizer was disabled.

An independent comparison against 0.26.0 passed **6,156 requests across the other
19 genres** and **88 retained Milwaukee triplet requests** with identical note
timing, pitch, length and velocity. The existing composer suite passed
**1,379,996 checks**, including all 6,480 general control combinations and 5,760
source-variation combinations. Native UI source passed the local syntax check.

The Visual Studio 2022 x64 build passed all **16 Windows / 13 core suites**.
Native tests passed **653 composer integration checks** (51 added for Milwaukee)
within **8,831 JUCE assertions**, plus the existing 88 piano-roll checks.
The new controls selected Milwaukee/Clipped Keys, reproduced a locked seed,
restored exact notes through projects/scenes, played the factory synth and
exported audible four-bar WAV plus independent MIDI. Forty unlocked UI requests
produced distinct tested performances. The native Milwaukee screenshot was
inspected with the larger keyboard, edit controls, tempo and genre hint visible.

The actual VST3 passed **pluginval strictness 10** and **Steinberg 47/47**.
The installer passed a pinned 0.19.3 upgrade, same-version reinstall, installed
diagnostics, three-second standalone launch and uninstall with user data retained.
Standalone audio-device and actual FL Studio 20.8.3 file-drag/wrapper behavior
still require the owner's computer; the automated FL64-named host is a test host.

Reference comparison passed **846 scenes / 14,327,808 finite float samples**,
all bit-identical to the pinned comparison runtime. Matched synthetic callback
cost reduction measured about +1.73% for synth and -1.01% for SoundFont on this
runner. These small, hardware-dependent changes do not establish a general
performance improvement. Generation stays on the control thread; the audio
callback and DSP are unchanged.

The optional demonstration pack includes 12 new MIDI examples. JUCE independently
read back all **1,204 generated notes**, with exact timing, duration and velocity,
and eight-bar endings. A 42.7-second MP3 previews the first take of each feel
rendered locally through existing Milwaukee factory synth sounds; this is not a
listening comparison against the external channel. The pack records the seeds,
roots, controls and suggested instruments.

[Successful Windows/core workflow](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/52220025460).
Tested runtime commit: `03d8f14fc5a4c113ac330ff36432fcbb3446411d`.
The final source snapshot changes only README and these validation notes.

| Tested payload | SHA-256 |
| --- | --- |
| Setup executable | `dd97fe36bcf83e1f9404361b1f7d695039f9245c381b69a548d09b79c68ba6e6` |
| Native VST3 DLL | `b7d7d6c8a21ba307c397a412ca31ec148dda658e09af9e5be844f5e864d9785f` |
| Standalone executable | `8609b106c595ffbf47705d522944daf90d6d54c5a708d12465447fe895c3a5fa` |

Native and portable payload bytes match the tested hashes; PE headers confirm
AMD64 and module metadata reports 0.26.1. Download archives pass CRC checks. The
versioned source ZIP contains all 242 source files and the final validation
documentation. The CI record's `sourceZipSha256` refers to the earlier CI source
archive. The outer installer/portable guides are updated after CI while the
tested runtime bytes remain unchanged.

Human listening, actual FL Studio/device handoff, signing and the owner's
licensing decision remain pending. Prepared binaries are unsigned. This update
makes no percentage CPU-improvement claim.

## Build and installation

Source branch: `feature/milwaukee-0261`. With Visual Studio 2022 C++, a Windows
SDK, CMake 3.24+, Git and pinned JUCE 8.0.6, run:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/build-windows.ps1
```

Outputs: `build/GBoyAdvance2_artefacts/Release/VST3/G Boy Advance 2.vst3/` and
`build/GBoyAdvance2_artefacts/Release/Standalone/G Boy Advance 2.exe`.
README.md includes offline dependency configuration.

Close FL Studio and the standalone, extract the installer ZIP, run
`G-Boy-Advance-2-Setup-x64.exe`, reopen FL64.exe and rescan. The complete VST3
bundle installs to `C:\Program Files\Common Files\VST3\G Boy Advance 2.vst3\`.
User presets, SoundFonts, Loop Scenes and Loop Exports remain in
`%APPDATA%\Treezy Audio\G Boy Advance 2\`. Back up that folder with your projects.
