# 0.21.2 — original Ohio / Midwest Bounce melodies

Eight original instrumental source takes have been generated with Sound and
transcribed from the resulting dry monophonic piano performance. The broad
direction is bouncy, syncopated Ohio/Midwest hip-hop: short piano hooks, ringing
upper-register phrases and sparse contrasting melodic contours. No artist
recordings were downloaded or transcribed. No performer name or voice was
supplied to the generation model. This is an original broad-genre interpretation,
not a claim to reproduce a particular performer or song.

The new source uses 150 BPM, C minor, with eight sequential 12.8-second sections
(eight bars each). Every MIDI note comes from the existing generated source.
The transcription tool now accepts source tempo and section duration; existing
transcriptions are preserved rather than regenerated. The structured bank now
retains 142 sources, 137 selectable, across 18 styles. The five previous
compatibility-only sources remain available for saved-project playback.

Choose **Ohio / Midwest Bounce** in Loop Generator. Select a sound in the main
plugin and set the DAW/manual BPM; 140–160 BPM is a useful starting range for
these phrases. Key selection, 4/8/16 bars, MIDI export and persistent per-style
shuffle history work through the existing player. Sixteen bars repeats the
eight-bar source, and Random eventually cycles through its finite source bank.

Source hashes, section timing, note counts and numerical key checks are recorded
in `LOOP_SOURCES.json`. Pitch/rhythm comparison covers four- and eight-bar phrases
and ignores velocity and transposition. Such checks do not establish audible
genre authenticity; human listening and owner DAW/hardware checks remain separate.

Native binaries were compiled from `45ade0a5b6b1954c9dbaa0c597ab7d886253065b` on `feature/ohio-loop-bank-0212`. Later source changes record these results; runtime source, tests, factory data and CMake remain identical to the tested commit.

- [Windows x64 and independent DSP run](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/51627607243): all 10 independent suites and all 13 Windows suites passed. Pluginval strictness 10 and Steinberg's 47 checks passed.
- [Windows x86 run](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/51627607208): all 13 suites and the matching 32-bit Steinberg validator's 47 checks passed.
- Both architectures passed 526,021 loop playback/shuffle checks, 1,690 Loop Generator integration checks, 7,851 total JUCE checks, and actual VST3 host suites of 887/888 checks. All eight new sources produced processor audio and released correctly after Stop. The FL-named host is synthetic, not FL Studio.
- The x64 reference check matched 14,327,808 float samples in 846 scenes exactly. No DSP, effect, voice-limit or SoundFont-engine change was made. All 654 factory presets, stable parameters/program IDs and 50 skins are retained. No additional CPU-speedup claim is made.
- Installer checks passed: x64 clean install, upgrade from 0.19.3, reinstall, standalone launch and uninstall; x86 clean install, reinstall, standalone launch, uninstall and coexistence with x64. User presets, SoundFont settings/cache/library and launch-skin history were preserved. The standalone launch test measures process liveness; physical audio devices remain untested here.
- The native browser screenshot was visually checked: the new style name, all eight take names, cycle counts and 150 BPM control fit correctly. All 50 skin selections passed integration coverage. Local ASan/UBSan loop checks passed with LeakSanitizer disabled because it is unavailable in this environment.

A dry-piano listening preview contains the eight Sound source sections in order, with 10 dB audition gain. It lasts 102.4 seconds; the original is retained unchanged. The MP3 decoded without error and differs in duration only by encoder padding. Eight standard MIDI exports contain exactly the transcribed notes, velocities, durations and 150 BPM tempo, with no program changes. These exports can be dropped onto a DAW track playing the chosen plugin sound.

Human listening, comparison by ear with any reference recording, owner DAW/hardware acceptance and Mac compilation remain unverified. This is an original broad-genre interpretation based on the reference channel's Ohio/Midwest context; no claim of reproducing a performer is made. Licensing and signing decisions remain as previously documented.
