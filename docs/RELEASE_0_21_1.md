# 0.21.1 — loop variety and CPU work

129 selectable Sound-created performances, six to eight per style. Random uses
per-style unused-take sets, including a separate All Styles set, and avoids an
immediate repeat when a cycle starts again. Used stable IDs persist in project
state. Closing the browser and changing key/length preserve that history.

The source archive retains 134 transcriptions. All original 34 IDs, indices and
notes remain unchanged for saved projects. Five older near-duplicate sources are
compatibility-only. Two new sections failed numerical transcription checks and
were excluded. Pitch/rhythm comparison ignores velocity and transposition and
checks four- and eight-bar phrases. The highest retained sequence overlap is
84.62%; this metric does not replace human listening.

The main editor and loop browser use a lightweight current-SoundFont display
snapshot instead of copying the bank's complete instrument lists on timer ticks.
The loop browser updates its selected piano key/list row only when they change
and avoids idle piano-roll repaints. DSP inlines oscillator helpers and collects
the active voice list once per stable render segment, retaining original mix
order, envelopes, voice limits, oscillator quality, oversampling and effects.

Native binaries were compiled from `b854dc29e318246ab567f86c099d8d66a9eab698` on the `feature/loop-variety-cpu-0211` branch. Later source changes record validation results and skip recompiling documentation-only commits; runtime source, tests, factory data and CMake remain identical to the tested commit.

- [Windows x64 and independent DSP run](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/51571328277): all 10 independent suites and all 13 Windows suites passed; pluginval strictness 10 and Steinberg 47/47 passed.
- [Windows x86 run](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/51571328265): all 13 suites and the matching 32-bit Steinberg validator's 47 checks passed.
- Each Windows architecture passed 505,044 loop playback/shuffle checks, 1,654 Loop Generator integration checks, 7,815 total JUCE integration checks and actual VST3 host suites of 887/888 checks. The FL-named host is synthetic, not FL Studio.
- Native x64 reference comparison: 846 scenes, 14,327,808 bit-identical float samples, covering synthesis engines, automation and all 654 factory patches. The factory calibration source fingerprint was carried forward; every factory gain and parameter value remains unchanged.
- Two alternating matched callback benchmark runs each covered 672 pad/string/SF2 workloads: three rates, two block sizes, four voice counts, held chords and release overlap. Synthetic SF2 fixtures contain isolated mathematical test tones.
- Installer checks passed: x64 clean install, upgrade from 0.19.3, reinstall, standalone launch and uninstall; x86 clean install, reinstall, standalone launch, uninstall and coexistence with x64. User presets, SoundFont cache/library/preferences and launch-appearance history were retained. Standalone launch confirms process liveness, without testing a physical audio device.
- Native screenshots were visually checked for cartridge placement, complete labels, scrolling take list and cycle counts; all 50 skins passed integration coverage. Local ASan/UBSan loop checks also passed (LeakSanitizer unavailable).

Measured audio CPU is essentially unchanged: the Windows sum of per-scene median callback times changed by +0.46% for synth scenes and -0.64% for SF2 scenes, within the variation expected from these runner measurements. This is not evidence of a meaningful audio-CPU speedup. The UI avoids full SoundFont-list copies and unnecessary redraws, but a 50% overall performance improvement was not achieved. Another private DSP experiment increased callback cost and was excluded. No voice limits, release tails, oscillator partials, effects or oversampling were reduced to improve the numbers.

The SF2 audio engine is unchanged. Owner FL Studio/hardware acceptance and human listening remain pending. Numerical pitch and phrase checks do not establish human perceptual uniqueness or genre authenticity. Mac compilation remains unverified. Licensing/signing decisions remain as previously documented; this is a tested build, not a claim of completed commercial-release approval.

Build from the source using `scripts/build-windows.ps1` (x64 by default; pass
`-Architecture x86` for Win32). The repository workflows compile both native
Windows architectures and package VST3/standalone installers. Install matching
bitness for the DAW. User presets, SoundFont library preferences and all 50
skin IDs are retained; factory synthesis parameters and host IDs are unchanged.
