# 0.27.0 — Composer controls and chord lock

Open **Loop Generator → Offline composer**. The composition column now offers:

- **Milwaukee feel:** Random feel, Triplet Bounce, Clipped Keys, Bell Replies or
  Chord Pocket. Select Milwaukee Hip Hop to enable this menu. Random retains the
  previous seed-selected behavior.
- **Melody octaves — Low / High:** choose the lowest C and highest B, from octave
  2 through 7. Defaults are C5–B6, matching 0.26.1. Range changes apply on Generate
  and affect melody roles only; chord pitches remain independent.
- **Variation %:** 0 keeps the compatible current musical phrase, 100 generates
  fresh material. Intermediate values replace a seeded selection of whole bars,
  keeping musical fragments and their harmony together. The changed-bar count
  rounds upward, so a four-bar loop has coarser steps than a sixteen-bar loop.
- **LOCK CHORDS:** keep the exact chord pitches, onsets, lengths and velocities
  while generating a new melody.

The composition column scrolls on smaller windows. The rest of the piano-roll,
keyboard, transport and export layout remains available in the outer browser.
New controls take effect on **GENERATE NEW**, rather than changing a playing loop
as a slider is moved. Seed lock remains separate from chord lock.

## Keep chords while changing the melody

1. Select **Melody + chords**, choose a genre/key/scale and 4/8/16 bars, then
   generate a phrase.
2. Enable **LOCK CHORDS**. Unlock the seed for fresh requests, or lock a chosen
   seed for repeatable generation.
3. Adjust melody range and Variation, then press GENERATE NEW. Chords retain
   their actual notes and timing, including their original voicings.
4. Unlock chords before changing the key, scale or bar length. Such requests are
   rejected while locked and retain the existing MIDI. The scale and parts menus
   are disabled while the chord lock is active.

Chord lock is available for a current generated Melody + chords phrase. Manual
note edits/imports can make the stored roles stale; Generate then reports that
chords must be unlocked, leaving the edited MIDI intact. Undo can recover the
earlier generated phrase and its role data. Choose Source library to release
the composer chord lock; source takes and shuffles retain their previous workflow.

## Variation and recall

Variation uses the current compatible generated phrase as its starting point.
Key, resolved scale, length, genre, feel and part layout must match; otherwise
generation starts fresh. A new Milwaukee feel is therefore honored immediately
on Generate. Chord lock can carry the same harmony into a new genre/feel while
generating its melody in the locked harmony's scale.

At 0, compatible timing, durations and velocities remain intact. A newly requested
octave range can fold retained melody pitches by octaves into that range. At 100,
melody is freshly composed; unlocked chords are freshly composed too. Selecting
a feel does not force an instrument: use any factory sound or loaded SoundFont.

Repeated Generate with the same locked seed/settings is idempotent: partial
variation does not gradually drift. Different current material is part of the
variation context, so keep the project, loop scene or exported MIDI along with
the seed. A seed alone cannot reconstruct an earlier partially retained phrase.

Projects/scenes store the new options and bounded, explicit melody/chord roles.
Low melody notes can share the chord register without being misclassified by
pitch. Undo/Redo retains roles across the existing 32-step MIDI history. Older
projects/scenes load Random feel, C5–B6, Variation 100 and chord lock off, while
preserving their actual MIDI. Existing stored sound parameters are unchanged.

## Validation and limits

The new independent suite passed **5,575,685 checks**, including **75,600**
range/genre/key requests and **8,640** variation/chord-lock requests. It checks
direct feels, low-register role separation, exact chord retention, range folding,
zero/fresh variation, repeatable partial variations, 960 exact whole-octave
shifts (including final tonics) and invalid-input retention.
The same suite passed AddressSanitizer and UndefinedBehaviorSanitizer; unsupported
container LeakSanitizer was disabled.

The existing composer suite passed **1,379,996 checks**. Independent comparison
against 0.26.1 passed all **6,480 default-control requests** across the 20 named
genres with identical note timing, durations, pitches and velocities. Native UI,
processor, state and scene source passed the local syntax check.

The corrected Visual Studio 2022 x64 build passed all **17 Windows / 14 core
suites**. CTest logged **161 new native control assertions** within **8,992 JUCE
integration checks**. Direct feels, range limits, variation, exact chord lock,
seed recall, 32-level Undo/Redo, project/scenes, manual-edit protection, audible
factory synthesis and MIDI/WAV export passed. Normal and compact Windows
screenshots were inspected, including access to seed/chord locks through the
composition column's scroll view. An additional headless JUCE check passed 20
JSON roundtrip/legacy-default assertions.

The actual VST3 passed **pluginval strictness 10** and **Steinberg 47/47**. The
installer passed a pinned 0.19.3 upgrade, same-version reinstall, installed
diagnostics, a three-second standalone launch and uninstall with user data
retained. The automated FL64-named host is a test host; actual FL Studio 20.8.3
and audio-device handoff still need the owner's computer.

Reference comparison passed **846 scenes / 14,327,808 finite float samples**,
all bit-identical to the pinned comparison runtime. Synthetic callback cost
reduction measured -1.22% for synth and -2.54% for SoundFont on this runner;
these hardware-dependent measurements do not establish an improvement.
Preparation and role tracking run on the control thread; the audio callback/DSP
are unchanged. This update makes no CPU percentage claim.

[Successful native/core workflow](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/52279048189).
Tested runtime commit: `98b2389b4b06805c2e1ded7b963fcb8ae4cba4aa`.
The final source snapshot changes only README and these validation notes.

| Tested payload | SHA-256 |
| --- | --- |
| Setup executable | `2622efb4148cc236ba0a2e84535c7ba85410ecc5a9b30636f4237ad73f591ab0` |
| Native VST3 DLL | `16751598ab418091f9de3717a26da4ed08557b40bde31fd72b3e998c81fd7d48` |
| Standalone executable | `6e233bdad6e0ed5a3ac7100ef0985592d2872dcf76fff858e2aeaf3992b3d05f` |

Native/portable payloads match these tested hashes; PE headers confirm AMD64 and
module metadata reports 0.27.0. Archives pass CRC checks. The separate versioned
source ZIP includes all 246 source files and the final validation documentation.
The CI record's `sourceZipSha256` refers to the original CI source ZIP; the final
source adds only documentation. Outer installer/portable guides contain the final
notes while the tested runtime bytes remain unchanged.

Human listening, actual FL Studio/device handoff, code signing and the owner's
distribution licensing decision remain pending. Prepared binaries are unsigned.

The 654 factory sounds, 50 skins, 20 genres, 64 stable sound parameter IDs and
754 host program slots remain. The source library retains 155 selectable takes.
The existing editor's 4,096-note budget and MIDI export budget remain; new
compositions/role metadata have a separate 512-note bound. No API is required.

## Build and installation

Source branch: `feature/composer-controls-0270`. With Visual Studio 2022 C++,
a Windows SDK, CMake 3.24+, Git and JUCE 8.0.6:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/build-windows.ps1
```

VST3: `build/GBoyAdvance2_artefacts/Release/VST3/G Boy Advance 2.vst3/`.
Standalone: `build/GBoyAdvance2_artefacts/Release/Standalone/G Boy Advance 2.exe`.
README.md includes offline dependency configuration.

Close FL Studio and the standalone, extract the installer ZIP and run
`G-Boy-Advance-2-Setup-x64.exe`. Open FL64.exe and rescan. The complete bundle
installs to `C:\Program Files\Common Files\VST3\G Boy Advance 2.vst3\`.
User presets, SoundFonts, Loop Scenes and Loop Exports remain under
`%APPDATA%\Treezy Audio\G Boy Advance 2\`; back up that folder with projects.
