# Loop Generator — 0.21.1

0.21.1 expands the offline bank and adds processor-owned selection history. Native Windows build/validator/installer results are recorded in docs/RELEASE_0_21_1.md. Mac compilation and owner DAW/hardware acceptance remain pending.

The Loop Generator cartridge mirrors ROM Hacks across the volume knob. Both use the same vector component and current skin. Click the cartridge or press F4 to open a separate resizable browser. Closing that browser or the plugin editor stops loop audition.

Select a style and 4, 8 or 16 bars. RANDOM MELODY chooses another existing source take and starts playback. Click a key on the browser's one-octave piano to choose its tonic and audition another take in that key. The source's major/minor character appears beside KEY. The main piano continues to play the instrument normally.

PLAY LOOP / STOP LOOP and STOP control audition. The selected synth preset or SoundFont instrument supplies the sound; no generated audio samples are bundled or played. Preset changes, volume and the instrument's global synthesis/effect controls act on playback. Release and effect tails can remain after Stop. Loop notes use MIDI channel 16; use channels 1–15 for independent live playing during audition.

DAW TEMPO uses the host BPM when available, falling back to the manual 40–240 BPM slider. Audition is free-running, without host transport/seek synchronization. SAVE MIDI writes the selected source melody, transposition and length to a standard MIDI file on channel 1. Put that MIDI on a DAW track playing G Boy Advance 2 for arrangement-aligned playback. The file contains notes and tempo, without patch audio.

The bank contains 129 selectable original Sound-generated eight-bar piano performances, transcribed to note events, six to eight per style: Hip Hop, Detroit Hip Hop, Milwaukee Hip Hop, Atlanta Trap, Trap, West Coast Hip Hop, Florida Hip Hop, Pop, Funk, Disco, Country, Rock, Indie Rock, City Pop, Soul, 70s Soul and Boom Bap.

Five older near-duplicate takes remain playable through their original saved-project IDs, but are excluded from the browser and Random. All 34 original take IDs, indices and note transcriptions are preserved. The total source archive contains 134 transcriptions. Duplicate checks ignore velocity and pitch transposition, compare quantized rhythm/pitch sequences, and cover both four- and eight-bar phrases. These checks do not establish human perceptual uniqueness.

Random uses a separate unused-take history for each style and for All Styles. It selects every available take in that scope before starting a new cycle, avoiding an immediate repeat at cycle boundaries. Manual take selection counts as used. Changing key or length, hiding/reopening the browser and saving/reloading a project do not clear the history. The browser shows the available and unused counts. A new independent plugin instance starts its own history.

This is a finite melody bank: Random selects existing takes, rather than composing unlimited new music inside the plugin. Four bars crops the source to its first four bars; eight bars plays the complete source phrase; sixteen bars repeats the eight-bar phrase twice. Piano-key selection transposes the existing notes. Sound created the source music; runtime code selects, transposes, crops, repeats, retimes and plays its transcriptions. Runtime remains offline, without Sound credentials or a network connection.

Project state saves the stable take ID, root, bar length, manual tempo and DAW-tempo preference and used take IDs per selection scope. Reloading restores those choices with playback stopped. Existing 64 parameter IDs, 754 program slots, 654 factory presets and 50 skins remain unchanged. Loop recipes do not replace synthesis-only user presets.

`docs/LOOP_SOURCES.json` records source WAV hashes, section boundaries, transcription hashes, note counts and numerical source-key checks. Original WAV/continuation pairs are retained privately and are not runtime dependencies. The development transcription tool requires NumPy and SciPy; building and running the plugin do not.

The independent loop tests cover playback of all 134 retained sources, repeated shuffle cycles, all styles, twelve roots, three rates, multiple tempos, buffer partition invariance, note release, bounded storage and allocation-free playback. JUCE integration checks cover history persistence, browser reopening, MIDI export, synth/SF2 playback and all 50 skins. See the release record for executed checks and native CI evidence. Source clips received numerical pitch/key and duplicate checks; human listening and owner DAW/hardware acceptance remain pending.

Maintain existing take IDs and transcriptions when extending the bank; give a changed melody a new ID so saved projects retain their original source. `Source/loops/loop-bank.json` is the structured transcription source. `scripts/compile-loop-bank.py` generates the header; `scripts/check-loop-bank.py` verifies hashes and phrase diversity. The development import tool only transcribes existing authorized Sound WAVs and requires NumPy/SciPy. It never fills missing notes. Runtime builds need neither Python nor Sound.
