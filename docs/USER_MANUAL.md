> 0.28.9: Dark Trap adds five supplied 160 BPM references and Classic, Pedal Shadows, High Bell Runs and Suspended Answers in Offline composer. [Current guide](RELEASE_0_28_9.md).

> 0.28.8: West Coast Hip Hop adds five supplied 91–93 BPM references and Classic, Minor Sevenths, Held Ninths and Answer Keys in Offline composer. [Current guide](RELEASE_0_28_8.md).

> 0.28.7: Detroit / Flint Bounce adds five supplied 170 BPM references and Pedal Keys, Octave Bounce, Suspended Replies and Bell Runs in Offline composer. [Current guide](RELEASE_0_28_7.md).

> 0.28.6: Detroit Hip Hop adds five supplied 165–170 BPM references and Classic, Rolled Minor, Octave Replies and Pocket Stabs in Offline composer. [Current guide](RELEASE_0_28_6.md).

> 0.28.5: Florida Hip Hop adds five supplied 145 BPM references and Classic, Suspended Keys, Rolled Ninths and Soul Voicings in Offline composer. [Current guide](RELEASE_0_28_5.md).

> 0.28.4: Dark Trap adds the five supplied MIDI references and a new composer genre; SHUFFLE NOTES protects chords/bass; fresh instances recall the last Custom Sound. [Current instructions](RELEASE_0_28_4.md).

> 0.28.3: Loop Generator uses a compact 1040 × 640 layout. All main controls and composer options fit without scrolling; smaller windows scale to fit. Lists and the piano roll still scroll through data. [Current guide](RELEASE_0_28_3.md).

> 0.28.2: Loop Generator stays open while you select another instrument, even if FL closes the main editor. COPY MIDI supports Piano Roll File → Paste from MIDI clipboard (Ctrl+Shift+V). Ordinary Channel Rack Ctrl+V remains FL-internal. [Instructions](RELEASE_0_28_2.md).

# G BOY ADVANCE 2 user manual

## Import several MSE instruments

Use **START → Custom Sounds → IMPORT MSE FILES** and select multiple files with Ctrl, Shift or Ctrl+A, or drop up to 512 MSE files together onto the main window or Custom Sounds. They import as one background batch. Watch progress and the completion summary; select any imported sound and press LOAD. Multi-file importing keeps your current instrument playing. [Details](RELEASE_0_28_1.md).

## Custom Sounds — Maize instruments (Windows x64)

Open **START → Custom Sounds**. Configure the exported player DLL supplied with your library, then import or drop `.mse` instruments. Imported files are copied into `%APPDATA%\Treezy Audio\G Boy Advance 2\Custom Sounds`. Use LOAD, EDIT PLAYER and SAVE AS to play and keep custom variants. Project/scene recall needs this cache; back it up with your projects. The Loop Generator instrument menu and WAV export support the selected custom sound. [Full setup and limitations](RELEASE_0_28_0.md).

> 0.27.2: Woodwinds and its 20 factory presets are removed. Older projects restore their saved settings under Saved Project. All other factory sounds, user presets and SoundFonts remain available. [Release notes](RELEASE_0_27_2.md).

> 0.27.1: Offline composer adds four Flint feels in the existing Detroit / Flint Bounce genre. Select a factory sound or loaded SoundFont to play them. [Current guide](RELEASE_0_27_1.md).

> 0.27.0: Offline composer adds direct feel/range/variation controls and exact chord lock. Generate applies changes; chord lock rejects key/scale/length changes until unlocked. [Current guide](RELEASE_0_27_0.md).

> 0.26.1: Choose Offline composer → Milwaukee Hip Hop for four seeded feels. Select a piano, bell, pluck or other sound from the instrument menu. Try 176–190 BPM, unlock seed for fresh phrases, or lock/copy it for exact recall. [Current guide](RELEASE_0_26_1.md).

> 0.26.0: Drop MIDI directly onto the piano roll. Use Draw / Select / Erase, time/pitch zoom and Fit; edits retain undo/redo and exports. The larger multi-octave keyboard offers Choose loop key or Play instrument. Scroll the browser on smaller windows. [Current guide](RELEASE_0_26_0.md).

> 0.23.1: Loop Generator adds **Detroit / Flint Bounce**, ten original eight-bar phrases. Try the Detroit Brick Hammer Piano sound and 150 BPM. [Release notes](RELEASE_0_23_1.md).

> 0.23.0: [MIDI editor, saved scenes, requested WAV export and Older PC profile](RELEASE_0_23_0.md). SELECT → PERFORMANCE is the fifth advanced tab.

> Current version: **0.27.2**. 634 presets in 19 factory categories, plus SoundFonts navigation, and 50 skins. Percussion is removed from Factory; existing projects retain their saved sounds. [Current platform builds](PLATFORMS_0_20_0.md).



Older 0.12.0 projects restore their synthesis parameters and skin, show `SYNTH ONLY:` in the display and a removal notice in START, and discard embedded audio from newly saved state. Sample sounds no longer play. Original project, audio and preset files are left unchanged; preserve the original project if its sample content is still needed. Sample-containing presets are rejected/skipped. Schema 1 synthesis `.gba2preset` import/export continues to work.


## Playing

Load the instrument on a MIDI/instrument track with stereo output. Play a MIDI controller or click the piano keys. The standalone has an audio/MIDI settings menu for device selection. A real audio driver and an enabled MIDI input are required for controller playback.

- Preset display: click to open the browser. The arrow buttons select the adjacent patch.
- D-pad left/right: adjacent patch. Up/down: previous/next category.
- START / F1: preset browser. SELECT / F2: advanced synthesis. Press the same F1/F2 shortcut again, Escape, or BACK to return to the main panel. Hidden main controls are excluded from keyboard interaction while a panel is open; the piano and pitch/glide controls remain available.
- A: audition C4 for about 650 ms, then release through the patch envelope.
- B: release preview voices. Long effect / release tails can remain audible. Preview uses the current voice budget, so it can steal an older note if all voices are occupied.
- VOLUME: master output gain. GLIDE: note-to-note portamento time.
- A–D knobs: cutoff, resonance, attack, and reverb by default. Their names are shown in tooltips; SELECT → Effects & Macros reassigns each knob.
- PITCH: MIDI channel 1 pitch bend. Releasing the wheel returns it to center. External MIDI bend works separately on each channel.
- Piano keys: mouse/touch or the JUCE computer-keyboard layout when the keyboard has focus. The scroll controls expose other octaves. Octave labels appear while the piano is hovered or focused.

Drag a corner to resize. The wide proportions stay fixed between about 960 and 1920 pixels. Double-click a knob to return its target parameter to its default value.

## Browser

Search matches names, category labels, and tags. Select a category, optionally filter favorites / recently used patches, then click a row or move with the arrow keys to load it. Enter or double-click auditions the selected patch. Preview and Stop are also available as buttons.

FAVORITE toggles the current patch. Recently used patches are ordered newest first. Enter a name in the bottom field, then SAVE AS to save the current parameter values as a new user patch. RENAME and DELETE work only on user patches. Deleting asks for confirmation. RESTORE DREAM PAD loads the original default factory patch; it does not erase user patches.

User files live in `%APPDATA%\Treezy Audio\G Boy Advance 2\Presets`. Use IMPORT in the browser, or copy `.gba2preset` files into that directory and press REFRESH. Favorites and recent IDs are stored in the adjacent `library.json`. Write failures appear in the browser status line. Factory patches are embedded and always available offline.

## Advanced synthesis

**Oscillators:** select one of eight engines and its timbre controls. Saw / square / pulse use PolyBLEP; additive and generated wavetables limit harmonic content. FM and modal engines limit upper partials where feasible. These strategies reduce aliasing but do not certify alias-free output at every setting.

**Filter & envelopes:** low-pass, high-pass, band-pass, notch, or a vowel filter bank; resonance, cutoff, and filter-envelope amount. Both amplitude and filter ADSRs are editable. Releasing a note starts the corresponding release stage. Repeated pedal-up/controller messages do not restart an existing release. Synthesis-engine, waveform, filter-type and LFO-destination changes blend over 5 ms. Selecting a plucked or modal engine on a held note excites that physical model; leaving it fully and returning excites it again. The vocal engine and formant filter use independent resonators. A zero-sustain pluck naturally fades while the key is held.

**Modulation & voices:** two sine LFOs route independently to pitch, filter, amplitude, vowel, or pan. Vibrato and tremolo have dedicated depth controls; MIDI CC1 adds vibrato. Choose 1–32 voices, mono retriggering, or legato with held-note return. CC64 controls sustain per MIDI channel. CC120 silences that channel immediately; CC123 releases it.

**Effects & macros:** reverb, delay, chorus, phaser, flanger, saturation, distortion, bitcrusher depth/rate, wow/flutter, two tone shelves, and stereo width. The effects are native DSP. Saturation is soft; distortion adds a harder clipping characteristic. Delay-time changes crossfade over 20 ms. Wow blends tape-like pitch movement into the signal. The instrument reports a constant 16-sample latency, automatically compensated by supporting DAWs. Tail reporting follows envelope release and feedback settings; very long delays may advertise over two minutes of tail. Your DAW's export-tail settings determine the rendered ending. Extreme settings can change perceived loudness; use the master knob. Output is softly bounded to protect host routing from extreme combinations.

Macro knobs are parameter proxies: reassigning one binds it to a different existing host parameter. Automate the destination parameter ID in the DAW. This keeps cutoff or attack automation stable when a front-panel assignment changes. Assignments are saved in presets and projects.

## Synthetic vocals and retro sounds

Vocal patches combine harmonic excitation, unvoiced noise, three interpolated vowel resonances, breath, detuned choir excitation, vibrato, and optional syllabic motion. They sing synthesized vowel-like timbres at the MIDI pitch. They do not speak words, reproduce languages, or imitate performers. Style names describe broad production textures.

Retro sounds are original oscillators and mathematical patches. These built-in retro sounds use no game ROMs, ripped sounds, recorded vocals or external banks. Optional user SoundFonts are loaded separately through ROM Hacks; runtime uses no network service.

## Projects and troubleshooting

DAW project state includes every stable parameter, macro assignment, patch metadata, and editor size. User files do not have to remain installed for the saved project sound to restore. Favorites and history are library preferences rather than per-project data.

If silent: confirm the track is an instrument track, MIDI routing is active, stereo output is routed, master volume is nonzero, and the audio device is running. Try A to audition. A long-attack patch can take time to become loud. Verify plugin scan paths and use the complete `.vst3` bundle, not just the binary inside it.

This development version passes Windows compilation, automated tests and pluginval strictness 10. Interactive DAW/device acceptance, high-DPI checks and listening review remain pending. Consult VALIDATION.md before production use.

## Factory bank revision 0.6

The bank contains 634 factory sounds in 19 categories. Vocals - Pop and Indie, Vocals - Southern and West Coast, Vocals - Cartoon and Gaming and Vocals - Soul and R&B have been removed, including their seventy-six presets. Surviving sounds, names, IDs and original host program numbers are retained. Named instruments have explicit synthesis profiles and Afterglow variants change active excitation/envelope controls. Factory levels are calibrated using a 100 ms stereo RMS metric; quieter articulations remain quieter when the master knob reaches its gain ceiling. This is not perceptual loudness normalization.

Saved projects restore their actual parameter values, even when their factory ID also exists in the revised bank. Loading the factory preset again selects its new voicing. User presets remain independent. Optional category audition WAVs are original test renders for listening review; they are never loaded by the instrument.

## Synthetic vocal controls (0.7.0)

Select a vocal preset or choose the Formant engine in SELECT. Vowel moves continuously through A/E/I/O/U; formant shift changes the resonance range independently of note pitch. Brightness opens the harmonic source's spectral tilt. Breath blends harmonic excitation into filtered noise; high settings create whisper-like tone. Choir blends two additional pitched layers; detune controls their spacing. LFO destination Vowel and syllabic motion animate the vowel. Pitch bend, modulation wheel, velocity, sustain and glide remain playable. These produce melodic synthetic vowel textures, not spoken phrases or identifiable voices.

Version 0.7.0 revises engine 5, so older projects restore the same parameters but can sound different. Audition before replacing a production installation. Offline test artifacts contain 12 vocal examples plus 17 category excerpts; the instrument never reads these audio files.

## Retro synthesis (0.8.0)

Choose the Retro Games category or select Chiptune in SELECT. Oscillator 1 and 2 waveforms, blend, coarse tuning and detune now work in this engine. Pulse width changes pulse duty. Brightness opens the source tone filter and blends long/short clocked noise when Noise is selected. Triangle and sine have 16 digital levels; saw has 32. The deliberate digital steps can alias. Use the shared filter, ADSRs, LFOs, glide, bitcrusher and effects to shape the result. The retro bank also uses FM, additive, original wavetables, plucked strings, modal keys and formants for other technical eras. No commercial game sound, ROM or audio sample is used.

All 14 original requested retro names remain; 14 additional designs each have an Afterglow variation. Search style tags such as `16-bit FM`, `early 3D` or `arcade`. Existing chiptune projects restore their saved parameters but may sound different under the revised engine. Offline retro audition WAVs are test outputs, never plugin assets.

## Browser workflow (0.9.0)

START opens the library. Combine category, All sources/Factory/User, Favorites only and Recently used. Every search word must match a name, category or tag; quote a phrase such as `"early 3D"`. Recent results are ordered most recently used first. Arrows/Home/End/Page keys browse without changing the current sound. Click to load; Enter or Space loads and previews. A PREVIEW also loads the highlighted row first. B STOP releases preview. Ctrl+F focuses search; Up/Down moves from search to results. F5 or REFRESH reloads user files and library metadata. Escape or BACK/START returns to the console.

Save As saves the loaded sound and optional tags, with a unique user filename. If another row is highlighted, load it first or clear the selection to save the current loaded project sound. Duplicate user display names are rejected case-insensitively. Rename and Delete act on the selected user patch; Delete asks for confirmation. Factory patches use Save As. Filters remain selected after these actions, so a new User patch may be hidden by an active Factory/category filter. Empty results disable actions that require a selected patch.

Refresh never replaces the parameters currently playing in a project. After Refresh, externally edited user files take effect when explicitly loaded; Rename retains their latest stored parameter values. Separate plugin instances merge sequential favorites/history updates. Separate DAW processes can still race simultaneous metadata edits. Construction/refresh do not add history; loading a preset does. Invalid preset files are skipped and reported. If metadata is corrupt, back up `library.json` before repairing/removing it; the plugin retains that file and reports persistence errors. Preset files and project state remain independent. Disk work runs outside the audio callback, but slow storage can delay the browser.

## Bypass and development-build acceptance

Version 0.10.0 consumes MIDI and advances synthesis while host-bypassed, muting its stereo output. Note-offs and sustain changes during bypass therefore continue to affect the instrument. Bypass retains normal synthesis CPU use. The fixed processing latency remains 16 samples; host compensation and export-tail behavior require the DAW checks in RELEASE_CHECKLIST.md.

These unsigned development builds still require manual host, audio-device, high-DPI/accessibility and listening acceptance. The callback profiler exposes timing limits under 32-voice/rapid-engine automation loads; consult PERFORMANCE.md before release use.

## Engine changes in 0.10.1

Engine changes crossfade for 5 ms. If automation requests another engine during a fade, the current fade finishes and then the latest request begins; intermediate requests are coalesced. After the next audio block observes it, a held engine selection settles within about 10 ms (two fades rounded to sample frames). This bounds processing to two engines and avoids the accumulating CPU cost of rapidly retargeted blends. All 32 voices remain available. Existing waveform/filter/LFO fade behavior is unchanged.

Third-party notice files are included with portable and installed builds. The owner must choose applicable licensing terms before distribution. Optional code signing requires an owner certificate.


## Skins and custom instruments (0.11.0)

Press SELECT and choose SKIN in the header: Purple, Glacier Blue, Black, White, Spice Orange, Crimson Red, Emerald Green, Midnight Blue, Gold or Rose Pink. Version 0.15.0 adds Arctic Cyan, Atomic Violet, Graphite Grey, Ice Mint, Cobalt Blue, Sunset Copper, Pearl Lavender, Candy Coral, Forest Green and Lemon Yellow (twenty total). By default, each newly loaded plugin/standalone instance chooses a colour different from the last opened instance. This also applies when reopening a saved DAW project, including older projects. Reopening the same plugin window, hiding/resizing it, changing presets, and state refresh keep its current colour. To keep a specific colour, uncheck NEW COLOUR ON LOAD, choose SKIN, and save your project (or close standalone normally). The switch and fixed colour are per-instance project preferences, separate from audio and automation. The last launch colour is remembered in the adjacent `appearance.json` in application data. Read-only app data cannot prevent the UI from opening; the no-repeat history across separate application restarts requires this file to be writable.

To design a custom instrument, select an engine and adjust oscillators, filters, envelopes, modulation and effects in SELECT. Use START → SAVE AS to add it to the User library. Save As stores synthesis patches. For SoundFont instruments, use the ROM Hacks cartridge → LOAD SF2, choose the bank instrument, and save the DAW project. General WAV/AIFF import and sample mapping are unavailable.

START → IMPORT opens a `.gba2preset` file chooser. The plugin validates the JSON/schema, parameter types, identity and file size (1 MiB maximum), then copies the patch into the user library with a new ID. Duplicate display names gain a numerical suffix, leaving existing files intact. The imported patch becomes the current sound. Your active browser filters can hide it; select User / All categories and clear search to find it.

EXPORT SOUND saves the currently loaded sound, including unsaved edits and the name/tags fields, to another folder. It does not change the loaded patch or library. Load a highlighted browser row before exporting it. Share the exported `.gba2preset` file; no external audio bank is required. Presets store synthesis parameters only; skins are kept in project state.

Maize Sampler `.mse` instruments bundle samples and need their compatible sample player. They are not playable or converted here. ROM Hacks supports SF2 SoundFonts separately. `.chl` is not an identified synthesis format here and is unsupported. Changing an extension does not convert an instrument.


## SoundFont folder and automatic startup

ROM Hacks creates a default folder at `%APPDATA%\Treezy Audio\G Boy Advance 2\SoundFont Library`. Click OPEN FOLDER to access it, put your `.sf2` files there, and click REFRESH. Choose a bank from the upper list and an instrument from the lower list; no file picker is needed. LOAD SF2 also starts in this folder. CHOOSE FOLDER sets another directory, remembered for new plugin instances. Scanning runs on the background worker, lists regular .sf2/.SF2 files directly in that directory (not subfolders), and is bounded to 512 banks / 4096 visited entries. The footer reports unavailable folders, scan limits and persistence errors.

REMEMBER LAST BANK is on by default. After a successful bank load or instrument selection, the cached bank and selected instrument are saved for **new instances and standalone restarts**. This works for folder selections, manual loads and drag and drop, even if the original imported file is removed. Disable this switch to start fresh instances in synthesis mode. The setting and chosen folder are user-wide startup preferences stored in the adjacent `soundfont-library.json`, separate from a DAW project. Already open instances keep their current folder until changed; newly opened instances read the saved preference.

A saved DAW project always restores its own synth/SF2 mode, bank, instrument and parameters, ahead of this global startup preference. Selecting a normal synthesis preset cancels any pending startup bank recall. Loading a project does not replace the startup bank for other new instances. A missing cached startup bank reports an error and stays silent until you load a replacement or return to synthesis. Successful manual bank/instrument choices update the startup preference; loading a bank with recall disabled still works normally.

The `SoundFont Library` folder holds your browsable originals. The separate `SoundFonts` directory holds immutable UUID-named copies needed by projects and startup recall; back up both with your songs and the library preferences. The plugin does not rename/delete your original bank files. Invalid library preferences are retained and reported; back up or remove `soundfont-library.json` to reset them. Read-only or busy preferences do not prevent current playback, but unsaved changes cannot survive a restart.

## ROM Hacks SoundFonts

Drag **one `.sf2` file from Windows File Explorer onto any part of the plugin window**, including the ROM Hacks cartridge, piano, preset browser or advanced panel. A highlighted overlay appears while hovering; dropping opens ROM Hacks and loads the bank in the background. Both `.sf2` and `.SF2`, spaces and Unicode filenames are supported. Multiple files, SF3 and other formats are ignored. Alternatively, press the cartridge beside the master volume knob, above macros A and B, or F3, then LOAD SF2. Choose the bank/program instrument and play MIDI or the piano. A previews; B releases preview notes. RETURN TO SYNTH or selecting a normal preset restores synthesis. While SoundFonts are active, the main arrows/D-pad left/right change instruments; D-pad up/down changes banks.

A malformed, missing or unsupported dropped bank shows an error inside ROM Hacks and retains the current working instrument. You can drop another bank while ROM Hacks is open; this keeps the panel open and selects the new bank’s first instrument on success. Dragging without dropping does not start a load. Windows requires File Explorer and the DAW to run at the same privilege level for shell drag and drop; normally run both without “Run as administrator”. LOAD SF2 remains available if the host blocks external drops.

Imported banks are copied to `%APPDATA%\Treezy Audio\G Boy Advance 2\SoundFonts`; back up that folder with songs. DAW state stores the cached bank path/instrument and shared settings, without embedding audio. Missing banks show an error and stay silent until you load a replacement. Save As/Export in the ordinary browser are reserved for synthesis presets.

Shared master volume, filter, minimum attack, glide, vibrato, bend/sustain and effects apply. SF2 envelopes/loops/zones come from the bank; synth oscillator controls belong to synth patches. SF2 only, 128 MiB/file; no SF3, ROM files, general audio import or Maize/CHL decoding. Advanced SF2 modulation tables are unsupported. See RELEASE_0_13.md for full limitations.


## Regional hip-hop bank (0.14.0)

Press START and select Detroit, West Coast or Florida. Detroit contains 60 built-in synthesis presets, including 30 piano-tagged sounds; West Coast and Florida each contain 40. Search combines region and instrument tags: try Detroit piano, West Coast bass, Florida bell or vox. A previews the selected sound; the piano and MIDI play it normally. The original regional designs have Afterglow alternates that change active synthesis/envelope controls; the twenty additional Detroit pianos are individual designs. No SoundFont import or external sound bank is required.

Detroit emphasizes offbeat keys, icy bells, short plucks, dark layers and vowel stabs. West Coast adds warm electric-style keys, elastic bass and whistle-like leads. Florida adds club plucks, dark chimes, sustained oscillator bass and airy formants. These are original broad production-inspired patches; vox are synthesized melodic vowels, without recorded artists or phrases.

New polyphonic patches default to eight voices with restrained effects; mono bass and leads use one. Existing patches keep their saved settings and all 32 voices remain available in SELECT. The CPU update caches exact repeated calculations and preserves each voice's full-rate clocks, filter histories and existing 16-sample latency. Actual host/driver/bank CPU use depends on the played patch, polyphony, effects and buffer size.

## Factory voicing revisions (0.15.0)

An all-pair dry/wet audit compares every factory preset at the same three notes and two velocities. Eighteen closely related patches receive stronger original excitation, filter-body or envelope distinctions; their names, IDs and positions remain unchanged. Loading one of those factory patches selects its revised sound. Existing projects and user presets restore their own actual parameter values, including the previous voicing. The audit reports numerical similarity and audibility, not a human listening certificate. See [factory audit](FACTORY_LIBRARY.md).

## Chicago Drill, Funk, Japan Inspired and 80s Pop (0.16.0)

Open START, select Factory and choose Hip-Hop - Chicago Drill (24 sounds), Funk (24), Japan Inspired (24) or 80s Pop (28). Search combines category, name and tags: try bass, piano, brass, bell, pad, lead or vox. The Japan-inspired bank focuses on city pop, anime-style textures and original retro-game timbres. Twenty new Detroit piano-style keys are also available in the existing Hip-Hop - Detroit category.

These are original synthesis patches, without recorded instruments, artist voices or commercial game audio. New polyphonic patches default to eight voices; basses and solo leads use one voice where appropriate. Increase SELECT → voice count only when a passage needs it; long releases and many layered instances add CPU work. Existing presets keep their prior voice settings and sound.

## Removed vocal categories (0.16.1)

Vocals - Pop and Indie (16 presets), Vocals - Southern and West Coast (14 presets), Vocals - Cartoon and Gaming (28 presets) and Vocals - Soul and R&B (18 presets) are removed from Factory search, category selection, favorites/recent results and D-pad browsing. All 574 previously retained factory sounds remain unchanged, including vocals and regional hip-hop banks; 24 additional brass presets bring the 0.17.0 bank to 598; the 0.18.0 expansion adds 80 sounds. Existing user presets remain available.

Saved DAW projects store their synthesis settings. Reopening a project that used a removed factory preset keeps its saved sound, name, edited settings and program number; its category display reads Saved Project. Use START → Save As to keep an independent user preset. The removed sounds cannot be freshly selected from the factory bank.

The seventy-six old program numbers are reserved in the host program list so the other sounds do not move. Selecting a Reserved N (Default) slot from another program plays Dream Pad. Repeating the current retired slot after restoring a project preserves its saved sound; switch to another program first to intentionally load the default. Reserved slots do not count toward the 678 factory presets. SoundFont banks, user files, skins and audio parameters are unchanged.

### Brass and sax sounds

Open START and select **Brass** to see all 40 sounds, including the 16 existing sax leads. The optional **All subfolders** menu narrows Brass to **Sax-Style Leads**, **Trumpets**, **Trombones**, **Horns**, **Brass Sections** or **Synth Brass**. Search, favorites, recent history and source filters still apply. Choosing another category clears the subfolder filter. Existing sax projects keep their saved sound settings; their category now displays Brass.

### Regional preset folders

The regional factory categories are **Detroit** (60 sounds), **West Coast** (40), **Florida** (40) and **Chicago** (24). These replace the previous Hip-Hop category labels. Individual preset names and their sounds are unchanged. The preset browser and D-pad use the new names; existing projects retain their saved synthesis settings.

## Milwaukee and Vox

The former Percussion and Woodwinds folders are removed from Factory. Older projects retain their stored sound settings under Saved Project; use Save As to keep those sounds as user presets.

Milwaukee contains 24 original bounce-oriented pianos, bells, plucks, basses, leads, brass stabs, vowel cuts and pads. Search a family tag to narrow the results. The 12 new Vox stabs are in Vocals → Vox Stabs, together with the 74 retained Vocals sounds under All subfolders. Vox is not a separate top-level folder. No deleted vocal category is recreated.

The new skins are Amethyst, Seafoam, Sunset, Ice Blue, Wine Red, Olive, Pearl, Bronze, Bubblegum and Smoke, in addition to the previous 20. SELECT → SKIN changes the current instance; BACK returns immediately. NEW COLOUR ON LOAD continues to choose a different color on each launch. Disable it to save a fixed skin in the project. Skins do not change your preset or DSP settings.

CPU measurements use identical native workloads against 0.17.1; a universal 50% gain is not promised. The runtime retains the same voice limits, tails and full-rate controls. On dense chords, lowering the voice count to 8–16 and using a larger device buffer can still help, especially with large external SoundFonts. See PERFORMANCE.md and the current release evidence for measured results and their limits.


## SoundFonts in the preset folders (0.18.2)

Press START, open the category/folder menu and select **SoundFonts**. Choose an `.sf2` bank from the bank selector, then choose its instrument and play the keyboard or MIDI. This is the same default/custom library used by ROM Hacks, including remembered banks and saved-project recall.

Use OPEN FOLDER to open your configured library folder, add your `.sf2` files there and click REFRESH (or F5). CHOOSE FOLDER changes the library folder; LOAD SF2 can load an individual bank. The default folder remains `%APPDATA%\Treezy Audio\G Boy Advance 2\SoundFont Library`. Personal banks are not bundled with the plugin.

While SoundFonts is selected, bank/instrument controls replace the synthesis search, favorites, recent and Save As controls. Changing back to a native folder restores your synthesis filters. Click a native preset to return to synthesis playback. Browsing folders alone does not change the sound. BACK / START closes the browser while SoundFont playback continues. Esc inside the SoundFont controls returns to the native preset folders. ROM Hacks, SF2 drag/drop, project bank/instrument restoration and the existing 678 factory sounds remain available. SoundFonts is a navigation folder; it does not add or renumber factory programs.

## Two-tone skins and lower CPU use (0.19.0)

SELECT → SKIN includes ten new two-tone finishes: Onyx & Gold, Neon Circuit, Polar Cobalt, Sakura Peach, Desert Sand, Aurora, Ruby Noir, Espresso Cream, Glacier Night and Lilac Mint. Existing colors, fixed project colors and NEW COLOUR ON LOAD remain available.

The additive engine caches its mathematically generated harmonic curve after brightness settles. Every harmonic remains present, with the original high-note Nyquist handling and exact synthesis path during automation/cache preparation. This adds about 224 KiB per instance, avoids new audio-thread allocations and retains the same voice limits and 16-frame latency. Bypassed drive filters sleep after their finite history becomes inaudible and reconstruct that history before reactivation. Modulation clocks still run at the original rate.

On older computers, use a 44.1 or 48 kHz project and an ASIO buffer of 256 or 512 samples if your playing latency permits. Very large SoundFonts and many sustained release voices can still consume substantial CPU. See the release notes for measured workload results; a percentage improvement is not guaranteed for every patch or computer.

## Pad/string and SoundFont CPU improvements (0.19.1)

Native voices that reset their modulation clocks on the same audio frame share modulation calculations. Individual clocks, note velocities, wheel/bend controls and release voices keep their original behavior. Flat EQ shelves with zero internal state use an exact identity path. With distortion at zero, saturation uses the original tanh/FIR processing with a simpler blend path. No approximation, reduced polyphony, shortened release or effects-quality setting is introduced.

See the current release notes for matched CPU and audio results against 0.19.0. Results on a specific older computer or user SoundFont require testing that computer and bank. The SoundFont stress bank used in development contains four layers per key and original generated waves; it is test data only.

## Original themed skins (0.19.2)

SELECT → SKIN now offers 50 appearances. Meadow Quest and Ember Trail use original nature/adventure designs; Neon Grid and Prism Circuit use digital-fantasy geometry; Solar Surge uses anime-style energy streaks; Ink & Ivory uses classic-cartoon halftones and ribbons. Evergreen Glow and Frosted Berry provide Christmas/winter colors, and Tidal Breeze and Sunset Coast provide beach colors. The decorations are original vector shapes.

Choose a fixed appearance with NEW COLOUR ON LOAD disabled, or leave it enabled for a different skin on each launch. Saved projects remember their selected skin. The 0.19.1 audio optimizations, presets and SoundFont behavior remain available. Pattern artwork uses the existing static housing cache and adds no animation timer.


## Windows 32-bit and Mac builds (0.20.0)

Windows distributions support x64 only; use the x64 installer with a 64-bit DAW such as FL64.exe. The retired 32-bit edition is not included. The existing Mac source targets Intel and Apple Silicon VST3, AU and standalone bundles, with a deployment target of macOS 11; native Mac builds remain unverified. The Mac user library is normally `~/Library/Application Support/Treezy Audio/G Boy Advance 2`; Presets, SoundFonts and SoundFont Library remain separate subfolders. Existing Windows paths to external SF2 files need importing/relinking on Mac. The Mac packaging script uses ad-hoc signing; Developer ID signing and notarization remain pending. [Installation and exact validation limits](PLATFORMS_0_20_0.md).

## Loop Generator

Choose Offline composer for new local melodies/chords, or Source library for the retained takes. Press GENERATE NEW after choosing genre, scale and settings; the composer develops full 4/8/16-bar sequences in 4/4. Lock a seed to reproduce a request. Generation and composer controls save in projects/scenes; undo/redo includes playback key and length.

Click the matching cartridge to the right of VOLUME, or press F4, for the separate Loop Generator browser. Choose a style, 4/8/16 bars and a piano key; RANDOM MELODY auditions an existing Sound-generated source take through the current preset or SoundFont. SAVE MIDI exports it for your DAW. The bank has 155 selectable existing source takes across 20 styles; four bars crops a take, and sixteen bars repeats an eight-bar take. Loop audition uses MIDI channel 16 and stops when its window closes. Project reload restores choices with playback stopped. [Full controls and limits](LOOP_GENERATOR.md).

## MIDI workflow and performance (0.23.0)

Opening the Loop Generator or changing a sound prepares MIDI only. Drag MIDI TO INSTRUMENT onto another Piano Roll, Alt-drag FL PLAYLIST for MIDI, or COPY MIDI FILE. Click PREPARE WAV to request audio; when WAV ready, drag FL PLAYLIST into the Playlist. CANCEL WAV stops the render while MIDI remains available.

Select an existing note in the piano roll. Drag to move, drag its right edge to resize, or use start, length, pitch and velocity fields. Delete removes it. UNDO MIDI / REDO MIDI retain 32 steps; Ctrl/Cmd+Z, Ctrl/Cmd+Y and Shift+Z work. Import, scene load and project load start fresh histories.

SCENES / FAVORITES saves notes, selected sound, root, bar length, tempo/follow mode and the performance profile. Search names/tags/sounds, mark favorites, rename, update or delete. Files live in `%APPDATA%\Treezy Audio\G Boy Advance 2\Loop Scenes`; they reference external SoundFonts without embedding them. Loading a scene stops playback.

SELECT → PERFORMANCE offers Original patch, maximum 12 voices/layers and maximum 8 voices/layers. Lighter effects and 0.65-second releases are separate opt-in choices that change the sound. Original patch restores untouched patch parameters. Caps affect new notes, and the profile saves in projects/scenes. Requested exports reuse loaded SoundFont bank data with independent playback state.
