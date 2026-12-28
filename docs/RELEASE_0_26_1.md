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

Full Windows x64 compilation, the expected 16 Windows / 13 core suites,
validators, native Milwaukee controls/project/scenes/audio/export checks,
installer lifecycle and payload hashes will be recorded after CI finishes.
Generation stays on the control thread; the audio callback and DSP are unchanged.
This update makes no percentage CPU-improvement claim. Human listening, actual
FL Studio 20.8.3/device handoff, signing and the owner's licensing decision remain
pending. Prepared binaries are unsigned.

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
