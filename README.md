# G BOY ADVANCE 2 — 0.28.6

0.28.6 expands **Detroit Hip Hop** with five supplied 165–170 BPM MIDI references and **Classic, Rolled Minor, Octave Replies and Pocket Stabs** in Offline composer. The original takes, source key/BPM selection, fresh variations and all previous sounds remain available. [Instructions and test results](docs/RELEASE_0_28_6.md). Passed 21 Windows suites, 30,441 JUCE checks, pluginval 10, Steinberg 47/47 and installer lifecycle checks.

0.28.4 adds **Dark Trap**: your five supplied MIDI references at 135/150/160 BPM in the source library, fresh variations, and a new Offline composer genre. **SHUFFLE NOTES** protects chords/held bass and rearranges melody locally. Fresh instances recall the last Custom Sound; saved projects take priority. [Instructions and test results](docs/RELEASE_0_28_4.md). Passed 19 Windows suites, 28,857 JUCE checks, pluginval 10, Steinberg 47/47 and installer lifecycle checks.

0.28.3 compacts **Loop Generator** to a 1040 × 640 control surface, with all composer options, keyboard and transfer controls visible together. It fits smaller displays automatically and scales down instead of scrolling the whole UI. [Layout and validation notes](docs/RELEASE_0_28_3.md). Windows UI/native-host suites, pluginval 10, Steinberg 47/47 and installer checks passed.

0.28.2 keeps the **Loop Generator open when FL Studio closes/recreates the main editor** while you select another instrument. **COPY MIDI** now publishes Standard MIDI File clipboard data as well as the persistent .mid file. In the destination Piano Roll use **File → Paste from MIDI clipboard (Ctrl+Shift+V)**. Ordinary Channel Rack Ctrl+V uses FL's separate internal note clipboard and is not implemented. [MIDI handoff instructions and validation](docs/RELEASE_0_28_2.md). Passed 18 combined Windows / 15 core suites, 9,339 JUCE checks, pluginval 10, Steinberg 47/47 and installer lifecycle.

0.28.1 adds **multi-file MSE import** (up to 512 files per background batch), with progress, per-file failure reporting and continued playback of the current sound. Select several files in **IMPORT MSE FILES** or drop them together. [Batch import instructions](docs/RELEASE_0_28_1.md). Passed 18 Windows / 15 core suites, 9,327 JUCE checks, pluginval 10, Steinberg 47/47, installer lifecycle and 308 private batch/playback checks.

0.28.0 added **Custom Sounds** for MSE instruments using your matching exported Windows x64 Maize player DLL. Open **START → Custom Sounds**, choose the player once, then import or drop `.mse` files. Custom presets, project/scene recall and loop WAV rendering use that player. The normal download contains no third-party player or bank. [Instructions and validation status](docs/RELEASE_0_28_0.md).

634 factory sounds in 19 categories, 50 skins, stable parameter IDs and existing host-program numbers are retained; Woodwinds and Percussion remain removed. The 0.28.0 runtime passed **18 Windows / 15 core suites**, **9,155 JUCE integration checks**, pluginval strictness 10, Steinberg 47/47 and installer lifecycle checks. The supplied player/bank passed 123 private integration checks and separate actual-VST3 bank/editor tests. Direct FL Studio 20.8.3 testing remains a user-side check.

0.27.1 expands **Detroit / Flint Bounce** in Offline composer with **Classic Bounce, Hammer Keys, Bell Cuts and Minor Stabs**. The FLINT FEEL selector supports direct choices or seeded Random. Try 98 BPM with a piano, bell or loaded SoundFont. Variation, octave controls and chord lock remain available. [Controls and validation](docs/RELEASE_0_27_1.md).

The 0.27.1 x64 build passed **18 Windows / 15 core suites**, 189 native composer-control assertions within **9,020 JUCE checks**, pluginval strictness 10, Steinberg 47/47 and installer lifecycle checks. The native Flint selector, project/scenes, factory synth and loaded SoundFont playback, MIDI/WAV exports and screenshot passed. External reference audio was not auditioned; human style comparison and actual FL Studio/device handoff remain owner checks.

0.27.0 adds a direct **Milwaukee feel selector**, **melody octave range**, **Variation %** and **LOCK CHORDS**. Generate applies the controls; chord lock retains exact chord notes, timing and velocity while varying melody. Projects/scenes and Undo retain explicit note roles. [Controls and validation](docs/RELEASE_0_27_0.md).

The corrected 0.27.0 Windows x64 build passed **17 Windows / 14 core suites**, 161 new native control assertions within **8,992 JUCE checks**, pluginval strictness 10, Steinberg 47/47 and installer lifecycle checks. Normal/compact native screenshots were inspected. Whole-melody transposition includes its final tonic. Actual FL Studio/device handoff and human listening remain owner checks; prepared binaries are unsigned and licensing remains deferred.

0.26.1 expands **Milwaukee Hip Hop** in Offline composer with four seeded feels: Triplet Bounce, Clipped Keys, Bell Replies and Chord Pocket. New original phrases use repeated figures, breathing space, contrasting chord movement and syncopated stabs. Choose Milwaukee and try 176–190 BPM; the selected factory sound or SoundFont plays the notes. [Controls and validation](docs/RELEASE_0_26_1.md).

The 0.26.1 x64 build passed **16 Windows / 13 core suites**, 653 composer integration checks within **8,831 JUCE assertions**, pluginval strictness 10, Steinberg 47/47 and installer lifecycle checks. The native Milwaukee browser screenshot was inspected. The new MIDI examples passed JUCE read-back of all 1,204 notes across 12 files. Audible likeness to the reference channel and actual FL Studio/device handoff remain owner checks; external reference audio was not auditioned.

0.26.0 makes the Loop Generator piano roll directly accept MIDI drops and adds **Draw / Select / Erase**, grouped undo, time/pitch zoom, scrollbars and Fit. A larger multi-octave keyboard shares the main plugin's key rendering and offers key selection or instrument playing. Smaller windows scroll to keep every control accessible. [Controls and validation](docs/RELEASE_0_26_0.md).

The 0.26.0 x64 build passed **15 Windows / 12 core suites**, including **88 native piano-roll checks** within 8,780 JUCE integration assertions, pluginval strictness 10, Steinberg 47/47 and installer upgrade/reinstall/uninstall checks. Normal, zoomed and compact Windows screenshots were inspected. Actual FL Studio 20.8.3 drag handoff and hardware acceptance remain owner checks; binaries are unsigned and licensing remains deferred.

0.25.0 adds MIDI file drops on the main plugin and Loop Generator with a **KEEP ON TOP** option. Source library defaults to **FRESH VARIATIONS**, with original takes still available. Offline composer develops recurring motifs over planned chord movement, smoother voicings and tonic endings. Both modes offer the same 20 genres. [Controls and validation](docs/RELEASE_0_25_0.md).

The 0.25.0 x64 build passed **14 Windows / 11 core suites**, 602 native composer/workflow checks, pluginval strictness 10, Steinberg 47/47 and installer lifecycle checks. Actual FL Studio/hardware handoff and human listening remain owner checks; binaries are unsigned and licensing remains deferred.

0.24.0 adds a **local MIDI composition engine**: choose Offline composer in Loop Generator, set genre/key/scale and 4/8/16 bars, then GENERATE NEW. Melody/chords, density, complexity, swing and reproducible seeds work without an API or internet. Notes use the selected factory preset or SoundFont and remain editable/exportable. [Controls and validation](docs/RELEASE_0_24_0.md).

The 0.24.0 Windows x64 build passed all **14 Windows / 11 core suites**, 405 native composer integration checks, pluginval strictness 10, Steinberg 47/47 and installer upgrade/reinstall/uninstall checks. Actual FL Studio/hardware acceptance and human listening remain owner checks; binaries are unsigned and distribution licensing remains deferred.

0.23.1 adds ten original **Detroit / Flint Bounce** MIDI phrases: clipped minor-key piano, sparse chord accents and offbeat replies, transcribed from newly generated Sound source audio. Select the new style in Loop Generator and try 150 BPM. [Controls and validation](docs/RELEASE_0_23_1.md).

0.23.0 adds on-demand WAV rendering with independent MIDI handoff, an editable piano roll with undo/redo, searchable favorite loop scenes and optional 8/12-voice Older PC profiles. SoundFont exports reuse decoded bank data. [Controls and current validation](docs/RELEASE_0_23_0.md). Windows x64: all 13 suites, pluginval 10, Steinberg 47 and the installer lifecycle passed; Original-profile comparison audio is bit-identical. Optional 8-voice/light-effects budgets measured roughly 60–65% lower callback cost in dense 24-note test chords; results vary and these settings change the sound.

0.22.0 adds supplied MIDI import/drop, existing-note/chord-block shuffles, loop instrument selection and background WAV/MIDI handoff. Drag FL PLAYLIST into a DAW Playlist for audio; hold Alt/Option for MIDI, or drag MIDI TO INSTRUMENT onto a Piano Roll. COPY MIDI FILE copies a file on Windows. Eight new Sound-created polyphonic takes bring the bank to 145 selectable sources across 19 styles. [0.22.0 controls and validation](docs/RELEASE_0_22_0.md).


Source library mode cycles through 170 selectable source takes and retains its history in projects. Five older near-duplicates remain compatible with saved projects, giving 175 retained transcriptions. MIDI editing reshapes existing notes; Offline composer creates new note sequences on demand. Runtime remains offline. [Controls and limits](docs/LOOP_GENERATOR.md).

Windows releases now target **64-bit x64 only**. The 32-bit installer, portable download, build options and Windows CI jobs have been retired at the owner's request. All 634 factory sounds, 50 skins and parameter/program identities are preserved; 0.23.0 expands the MIDI workflow and adds optional performance budgets. [x64-only distribution record](docs/WINDOWS_X64_ONLY.md).

The x64 runtime previously passed all 13 suites, pluginval strictness 10 and Steinberg's 47 checks. Architecture and packaging changes are checked separately; named DAW and hardware acceptance remain owner work. Existing macOS source targets are 64-bit Intel/Apple Silicon; native Mac compilation remains unverified. Historical release documents retain their original platform evidence.

## Previous CPU update

CPU optimization build: faster exact phase wrapping and wavetable indexing, and paired stereo saturation FIR processing. No factory sound, voice budget, release time, oscillator partial, modulation rate or effect is reduced. [Changes and validation](docs/RELEASE_0_19_3.md). Windows builds, all suites, both plugin validators and installer lifecycle tests passed. Simple SoundFont workloads measured about 4–5% less CPU; layered banks improved less. Built-in pad/string gains on Windows were minimal, so that remains further work. The 50% target remains unmet.

## Appearance and compatibility

**50 UI skins**, including ten original themed finishes: Meadow Quest, Ember Trail, Neon Grid, Prism Circuit, Solar Surge, Ink & Ivory, Evergreen Glow, Frosted Berry, Tidal Breeze and Sunset Coast. Nature/adventure, digital fantasy, anime energy, classic cartoon, Christmas and beach directions use original palettes and vector decorations.

SELECT → SKIN selects an appearance. NEW COLOUR ON LOAD includes all 50 skins; disable it for a fixed project color. Existing skins, saved projects, user presets and SoundFont libraries are preserved. All 634 factory parameter sets are retained.

[Earlier appearance update](docs/RELEASE_0_19_2.md) · [Source branch](https://github.com/treezysosa/G-Boy-Advance-2/tree/feature/mse-batch-import-0281). The 0.19.2 Windows x64 compilation, 50-skin state/render checks, pluginval strictness 10 and Steinberg validator passed. The installer passed the 0.19.1 upgrade, reinstall, launch and uninstall checks with user data preserved. Pattern artwork uses the existing static UI cache. Prepared binaries are unsigned; the owner deferred licensing.

![Ten new native Windows UI skins](docs/images/skins-0192.jpg)

Native Windows JUCE component renders of the ten added skins. All 50 main/advanced appearances and project-state roundtrips passed. The ten new themes also have browser and 150% density captures. The ROM Hacks cartridge stays beside the volume knob.

## Build on Windows

Install Visual Studio 2022 with **Desktop development with C++**, a Windows SDK, CMake 3.24+, and Git. In PowerShell:

```powershell
git clone --branch feature/mse-batch-import-0281 https://github.com/treezysosa/G-Boy-Advance-2.git
cd G-Boy-Advance-2
powershell -ExecutionPolicy Bypass -File scripts/build-windows.ps1
```

You can also use [Build and validate in GitHub Actions](https://github.com/treezysosa/G-Boy-Advance-2/actions?query=branch%3Afeature%2Fmse-batch-import-0281). Factory/vocal and retro audition files are separate test outputs and are never installed or loaded by the instrument.

The first local build downloads the pinned JUCE 8.0.6 source. For an offline build, supply an existing checkout:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DGBA_JUCE_PATH=C:/SDKs/JUCE-8.0.6
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
# Optional host validation (downloads the build-time pluginval tool):
powershell -ExecutionPolicy Bypass -File scripts/validate-windows.ps1
```

Additional Phase 10 checks (official SDK is a separate build-time tool):

```powershell
git clone --branch v3.7.12_build_20 --recurse-submodules https://github.com/steinbergmedia/vst3sdk.git Dependencies/vst3sdk
powershell -ExecutionPolicy Bypass -File scripts/validate-steinberg-windows.ps1
cmake -S . -B build -DGBA_BUILD_BENCHMARKS=ON
cmake --build build --config Release --target gba2-benchmark
./build/Release/gba2-benchmark.exe build/validation-logs/callback-profile.csv
powershell -ExecutionPolicy Bypass -File scripts/package-windows.ps1 -Iscc 'C:/Program Files (x86)/Inno Setup 6/ISCC.exe'
# Clean disposable admin VM only; refuses existing product installations:
powershell -ExecutionPolicy Bypass -File scripts/test-installer-windows.ps1
```

The installer acceptance script uses the actual common VST3 folder and removes its test installation. Review the pending manual gates in [RELEASE_CHECKLIST.md](docs/RELEASE_CHECKLIST.md).

Output:

- `build/GBoyAdvance2_artefacts/Release/VST3/G Boy Advance 2.vst3/` (copy the entire bundle)
- `build/GBoyAdvance2_artefacts/Release/Standalone/G Boy Advance 2.exe`

Close your DAW, copy the entire `.vst3` directory into `C:\Program Files\Common Files\VST3\`, reopen the DAW, and rescan plugins. The standalone requires selecting a working audio device and MIDI input in its settings. Manual tests in FL Studio, Ableton Live, REAPER, Cubase, and Studio One are pending.

## Implemented in source

- Eight engines: subtractive, FM, additive, mipmapped original wavetables, Karplus–Strong plucked strings, formant vocals, chiptune, and modal keys.
- Sine, harmonic-limited triangle, PolyBLEP saw / square / pulse, and noise; resonant low-pass, high-pass, band-pass, notch, and formant filters.
- Two ADSRs, two routable LFOs, vibrato, tremolo, velocity, 16-channel MIDI pitch bend / modulation / sustain, 1–32 voices, stealing, mono / legato, glide.
- Reverb, delay, chorus, phaser, flanger, saturation, distortion, bitcrusher, tape wow / flutter, low / high shelves, and stereo width.
- 634 factory patches across 19 categories, explicit named-instrument, vocal and retro profiles, calibrated levels and stable program identities. Vocal patches are synthesized vowel-like timbres and contain no recorded voices or speech.
- Reference-based vector UI, playable keyboard, spring-return pitch wheel, functional D-pad, preview A / stop B, START browser, SELECT advanced editor, assignable A–D controls.
- Fifty colour skins with nonrepeating launch colours or a fixed project choice; SoundFont drag and drop; host-visible parameters, project state, user preset Save As / import / export / rename / delete, favorites / recent patches, category search, tags, keyboard navigation.
- Windows CI, portable packaging and Inno Setup installer script, DSP and JUCE integration tests.

## Offline preset listening review

All 634 current sounds have complete 20-second audition renders and EBU R128 measurements. Human listening and any resulting sound changes remain pending; the installed factory bank is unchanged. The optional native renderer, offline A/B player and feedback export/import are documented in [PRESET_LISTENING.md](docs/PRESET_LISTENING.md).

## Factory and user presets

Canonical library: [`Presets/factory.json`](Presets/factory.json). The compiled plugin embeds the same parameter values in `Source/FactoryData.h`; users do not need to install an external bank. Regenerate both with `python scripts/generate_presets.py`. Recipe changes require the offline calibration workflow in the preset-format document; no authoring files or audio renders are needed at runtime.

User patches: `%APPDATA%\Treezy Audio\G Boy Advance 2\Presets\*.gba2preset`. Favorites and recents: `library.json` in the parent directory. Every .gba2preset synthesis patch contains parameters and metadata only. SoundFont banks are imported separately through ROM Hacks. Use START → IMPORT to add external `.gba2preset` patches and EXPORT SOUND to share the current edited sound. Maize `.mse` banks are unsupported; only `.sf2` banks are supported in ROM Hacks; `.chl` support needs an identified source format and is not implemented. See [preset schema](docs/PRESET_FORMAT.md).

## Tests without JUCE

```sh
cmake -S . -B build-core -DGBA_BUILD_PLUGIN=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-core --parallel 2
ctest --test-dir build-core --output-on-failure
```

Or, run all seven DSP suites with a C++20 compiler alone:

```sh
bash scripts/test-core.sh
```

To compile the original factory/effects suite separately:

```sh
mkdir -p build-core
g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror -ISource Source/dsp/SynthEngine.cpp Source/dsp/Effects.cpp Tests/EngineTests.cpp Tests/AllocationTracker.cpp -o build-core/gba2-tests
cd build-core
./gba2-tests --render
```

`--render` optionally creates six synthesized demonstration WAVs as test output. These are never used by the instrument. Every test run writes `preset-validation.csv` with factory patch RMS / peak levels.

See [performance measurements](docs/PERFORMANCE.md) for the additive-engine optimization and the optional benchmark target.

## Packaging and licensing

`python scripts/package-source.py` creates a complete source ZIP and checks that the Windows build script and GitHub workflow are included.

With Inno Setup 6 installed, run `scripts/package-windows.ps1` after a successful release build. This creates an unsigned Windows archive and installer under `dist/`. Windows builds, pluginval strictness 10, the separate Steinberg VST3 validator and automated installer lifecycle checks passed. Release signing, listening review, interactive installer/device checks and actual DAW acceptance remain owner release checks. This preparation does not decide the deferred licensing terms.

Engine 6 has a revised sound in 0.8.0, including existing chiptune patches; the Phase 7 formant revision remains. Saved parameters retain their IDs, but audio renders may differ.

Read [third-party and licensing notes](docs/LICENSING.md) before distribution. JUCE 8 is dual licensed under AGPLv3 and commercial terms; source availability by itself does not fulfill all license obligations. No Nintendo branding or artwork is bundled.

[User manual](docs/USER_MANUAL.md) · [DSP design](docs/ARCHITECTURE.md) · [Validation](docs/VALIDATION.md) · [Remaining work](docs/NEXT_STEPS.md)
